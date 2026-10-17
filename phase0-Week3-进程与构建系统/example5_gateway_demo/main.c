/*
 * 示例 5：简化版智能网关 —— 对照你真实网关的 main.c 逐行拆解
 *
 * 你真实网关 main.c 的核心流程（对照着看）：
 *   第 1 步：初始化（版本打印 / 日志 / 配置加载）
 *   第 2 步：fork 出工作子进程
 *   第 3 步：子进程 exec 成真正的采集程序（collect）
 *   第 4 步：父进程 waitpid 循环 —— 子进程崩溃就重启（简易 watchdog）
 *
 * 这个 demo 把同样的骨架浓缩到 100 行以内，看懂它再回去看你真实的
 * main.c，应该能对上号：你的 fork 在哪、exec 在哪、wait 在哪。
 *
 * 两个工程细节（真实网关里同样会遇到）：
 *   1. collect 程序路径：从 argv[0] 推导子程序所在目录。
 *      真实项目一般用配置文件或安装路径，这里演示推导思路。
 *   2. fork 之前 fflush(stdout)：防止缓冲区被 fork 复制导致输出重复
 *      （原理见 example6_fork_buffer.c + 笔记 Q7）。
 *
 * 用法（由根目录 Makefile 编译）：
 *   make example5          # 正常模式 + 崩溃重启模式各跑一遍
 *
 * strace 练习（实践 1）：
 *   make practice1         # strace -f -e trace=process 跟踪
 *   日志里能看到 fork / execve / wait4 / exit_group 的完整序列
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_RESTART 3   /* 最多重启次数（简易 watchdog） */

static int restart_count = 0;

/* 启动采集子进程：fork + exec 固定套路 */
static pid_t spawn_collector(const char *collect_path, const char *mode) {
    fflush(stdout);   /* ★ fork 前刷新缓冲区：防止缓冲内容被子进程复制（Q7） */

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return -1;
    }
    if (pid == 0) {
        /* 子进程：把自己替换成 collect 程序 */
        execl(collect_path, collect_path, mode, NULL);
        /* exec 成功不会返回；走到这里 = exec 失败 */
        perror("execl");
        exit(1);   /* ★ exec 失败必须 exit，否则子进程继续跑网关的代码 */
    }
    return pid;   /* 父进程拿到子进程 PID */
}

int main(int argc, char *argv[]) {
    const char *mode = (argc > 1) ? argv[1] : "normal";

    /* 第 1 步：初始化 */
    printf("[gateway] 第 1 步：初始化完成, 我的 PID=%d\n", getpid());

    /* 定位 collect 程序：从 argv[0]（如 ./example5_gateway_demo/main）
     * 推导出同目录下的 collect（./example5_gateway_demo/collect） */
    char collect_path[256];
    snprintf(collect_path, sizeof(collect_path), "%s", argv[0]);
    char *slash = strrchr(collect_path, '/');
    if (slash)
        strcpy(slash + 1, "collect");
    else
        strcpy(collect_path, "collect");

    /* 第 2+3 步：fork 子进程 → 子进程 exec 成采集程序 */
    pid_t pid = spawn_collector(collect_path, mode);
    if (pid < 0)
        return 1;
    printf("[gateway] 第 2 步：已启动采集进程 PID=%d\n", pid);
    fflush(stdout);   /* 立即刷出：否则这句话要等父进程退出才显示（全缓冲） */

    /* 第 4 步：waitpid 管理循环 */
    while (1) {
        int status;
        pid_t ret = waitpid(pid, &status, 0);   /* 阻塞等采集进程退出 */

        if (ret < 0) {
            if (errno == EINTR)
                continue;        /* 被信号打断（Ctrl+C 等），继续等 */
            perror("waitpid");
            break;
        }

        /* 正常退出：exit code 0 = 采集完成，网关也收工 */
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            printf("[gateway] 采集进程正常退出 (exit=0)，网关退出\n");
            break;
        }

        /* 走到这里 = 异常：非 0 退出码，或被信号杀死（段错误等） */
        if (WIFEXITED(status))
            printf("[gateway] 采集进程异常退出 (exit=%d)！\n",
                   WEXITSTATUS(status));
        else
            printf("[gateway] 采集进程被信号 %d 杀死！\n", WTERMSIG(status));

        if (++restart_count >= MAX_RESTART) {
            printf("[gateway] 重启超过 %d 次，放弃（看门狗策略）\n", MAX_RESTART);
            break;
        }
        printf("[gateway] 第 %d 次重启采集进程...\n", restart_count);
        pid = spawn_collector(collect_path, mode);
        if (pid < 0)
            return 1;
    }

    printf("[gateway] 退出\n");
    return 0;
}
