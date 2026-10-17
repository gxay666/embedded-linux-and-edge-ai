/*
 * 示例 2：fork + exec 模式 —— 为什么要有 exec？
 *
 * fork 只能克隆"自己"；exec 把当前进程"替换"成另一个程序。
 * fork + exec 合起来才是"启动一个新程序"的完整流程：
 *   fork 克隆出一个子进程做"壳" → 子进程 exec 把自己变成目标程序 → 父进程继续活着。
 *
 * 两个核心观察点：
 *   1. execl 成功 = 不返回（子进程的地址空间整个换成了 ls，下面的代码不会执行）
 *   2. execl 失败 = 返回 -1，必须 exit！否则子进程继续跑父进程的代码
 *
 * 编译：gcc -g -O0 example2_exec_demo.c -o example2
 * 运行：./example2
 */

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    pid_t pid = fork();

    if (pid == 0) {
        /* ===== 子进程：把自己替换成 /bin/ls ===== */
        printf("子进程 PID=%d: 马上 exec 成 ls\n", getpid());
        fflush(stdout);   /* exec 会丢掉缓冲区，先刷出来 */

        execl("/bin/ls", "ls", "-l", "/", NULL);
        /*   ↑ 参数依次是：程序路径、argv[0](惯例写程序名)、参数、NULL 结束 */

        /* exec 成功 = 下面的代码永远不执行（地址空间已被 ls 替换）
         * exec 失败 = 返回 -1，走到这里 */
        perror("execl 失败");
        exit(1);   /* ★ 必须 exit！否则这个"失败的子进程"会继续往下执行
                      父进程 main 的剩余代码 —— 两个 main 同时跑是灾难 */
    }

    /* ===== 父进程：等子进程干完活 ===== */
    wait(NULL);
    printf("父进程 PID=%d: 子进程的 ls 执行完了，我还在\n", getpid());
    return 0;
}
