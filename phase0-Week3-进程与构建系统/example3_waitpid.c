/*
 * 示例 3：waitpid 进阶 —— 指定等待哪个子进程、非阻塞、解析退出状态
 *
 * 对比：
 *   wait(NULL)     等「任意一个」子进程退出，拿不到具体是谁
 *   waitpid(pid,..) 等「指定 PID」的子进程 —— 网关里多个子进程时必备
 *   WNOHANG         非阻塞：子进程没退就立刻返回 0，父进程可以先去干别的
 *
 * 退出状态解析（子进程是怎么死的，要分开处理）：
 *   WIFEXITED   → 正常退出（exit/return）→ WEXITSTATUS 取退出码
 *   WIFSIGNALED → 被信号杀死（段错误、kill）→ WTERMSIG 取信号编号
 *
 * 编译：gcc -g -O0 example3_waitpid.c -o example3
 * 运行：./example3
 *
 * 注意：用 make 跑（stdout 全缓冲）时，c3 是继承父进程缓冲区的第三个子进程，
 * 它 exit 时会把自己那份缓冲内容也刷出来 → 前面的输出看起来重复一遍。
 * 原理见 example6_fork_buffer.c + 笔记第 8 节 Q7。
 */

#include <signal.h>   /* SIGSEGV */
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    /* 第一个子进程：正常退出，退出码 42 */
    pid_t c1 = fork();
    if (c1 == 0) {
        sleep(1);
        exit(42);   /* 正常退出，带上状态码 42 */
    }

    /* 第二个子进程：空指针解引用 → 被 SIGSEGV 信号杀死 */
    pid_t c2 = fork();
    if (c2 == 0) {
        int *p = NULL;
        *p = 1;     /* 故意的段错误：被信号杀死，而不是正常退出 */
    }

    /* 父进程：用 waitpid 指定等 c1（先退出的 c1 会先回来） */
    int status;
    printf("父进程: waitpid 等待 c1 (PID=%d)...\n", c1);
    waitpid(c1, &status, 0);
    if (WIFEXITED(status))
        printf("  c1 正常退出, 退出码 = %d\n", WEXITSTATUS(status));

    printf("父进程: waitpid 等待 c2 (PID=%d)...\n", c2);
    waitpid(c2, &status, 0);
    if (WIFSIGNALED(status))
        printf("  c2 被信号 %d 杀死 (SIGSEGV=%d)\n", WTERMSIG(status), SIGSEGV);

    /* 非阻塞演示：fork 一个睡 5 秒的子进程，用 WNOHANG 轮询 */
    pid_t c3 = fork();
    if (c3 == 0) {
        sleep(5);
        exit(0);
    }
    printf("父进程: WNOHANG 轮询 c3 (睡 5 秒)...\n");
    for (int i = 1; i <= 3; i++) {
        sleep(1);
        pid_t ret = waitpid(c3, &status, WNOHANG);
        if (ret == 0)
            printf("  第 %d 秒: c3 还没退出（waitpid 立即返回 0，没阻塞我）\n", i);
        else {
            printf("  第 %d 秒: c3 退出了\n", i);
            break;
        }
    }
    /* 兜底：阻塞等 c3 彻底回收（前面轮询没等到的话） */
    if (waitpid(c3, &status, 0) > 0)
        printf("  c3 已回收\n");

    return 0;
}
