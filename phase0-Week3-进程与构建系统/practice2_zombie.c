/*
 * 实践 2：故意不 wait 子进程，制造僵尸进程并用 ps 观察（STAT = Z）
 *
 * 实验流程（程序自己完成，一次运行看全过程）：
 *   1. fork 一个子进程，子进程立刻退出
 *   2. 父进程故意 3 秒不 wait —— 此时子进程是僵尸（STAT = Z, COMM 显示 defunct）
 *   3. 用 ps 观察，亲眼看到 Z
 *   4. waitpid 回收后再 ps，僵尸消失
 *
 * 观察要点：
 *   - STAT 列 = Z（或 Z+，+ 表示前台进程组）
 *   - 僵尸不占内存（地址空间已释放），但占 PID 和进程表槽位
 *   - 服务器程序（你的网关）不回收 → 僵尸堆积 → 进程表耗尽 → fork 失败
 *
 * 编译运行：make practice2
 *
 * 香橙派上手动版（原文动手实践，本程序就是它的自动化）：
 *   ./practice2_zombie &        # 后台跑
 *   ps aux | grep practice2     # 手动观察 Z 状态
 */

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

/* 用 ps 看"我这个进程的所有子进程"的状态 */
static void show_children(pid_t self) {
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "ps -o pid,ppid,stat,comm --ppid %d", (int)self);
    printf("--- 执行: %s ---\n", cmd);
    fflush(stdout);   /* system() 前后都要 fflush，保证输出顺序不乱 */
    system(cmd);
}

int main(void) {
    pid_t pid = fork();

    if (pid == 0) {
        /* 子进程：立刻退出（用 _exit 不刷缓冲区，避免和父进程输出打架） */
        _exit(0);
    }

    /* 父进程：故意 3 秒不 wait */
    printf("[父进程 PID=%d] 子进程 PID=%d 已退出，但我故意 3 秒不 wait\n",
           getpid(), pid);
    sleep(3);

    printf("\n[观察 1] 3 秒过去，看子进程的状态（应该看到 STAT = Z）：\n");
    show_children(getpid());

    /* 现在回收 */
    int status;
    waitpid(pid, &status, 0);
    printf("\n[父进程] waitpid 回收完成\n");
    printf("[观察 2] 再看一次（僵尸应该消失了，列表为空）：\n");
    show_children(getpid());

    return 0;
}
