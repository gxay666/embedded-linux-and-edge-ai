/*
 * 实践 3：故意杀掉父进程（父进程提前退出），观察子进程变孤儿
 *
 * 实验流程（程序自己完成）：
 *   1. fork 一个子进程，子进程睡 2 秒
 *   2. 父进程立刻退出 —— 等价于"父进程被杀了"（死法不重要，先死是关键）
 *   3. 子进程醒来后打印 getppid() —— 已经不是原来的父 PID 了
 *
 * 观察要点：
 *   - 父进程死后，子进程被 init（PID 1）收养，PPID 变成 1
 *   - 孤儿进程无害：init 会替它 wait 回收，不会变僵尸
 *   - 对比记忆：孤儿无害（有人收养），僵尸有害（没人回收）
 *
 * 编译运行：make practice3
 *
 * 香橙派上手动版（原文动手实践）：
 *   ./practice3_orphan &          # 后台跑
 *   ps aux | grep practice3       # 观察子进程的 PPID 变成 1
 */

#include <stdio.h>
#include <unistd.h>

int main(void) {
    pid_t pid = fork();

    if (pid == 0) {
        /* 子进程：先记录父进程还活着时的 PPID，再睡 2 秒 */
        pid_t orig_ppid = getppid();
        sleep(2);
        printf("[子进程] 我变孤儿了：我的 PID=%d，原父进程 PID=%d 已死，"
               "新 PPID=%d\n", getpid(), orig_ppid, getppid());
        /* 关键观察：新 PPID 不再是原来的父 PID 了。
         * Linux 上孤儿会被 init（PID 1）收养，所以新 PPID 通常是 1 */
        return 0;
    }

    /* 父进程：立刻退出（等价于"被 kill"） */
    printf("[父进程 PID=%d] 我先退出了，让子进程变孤儿\n", getpid());
    return 0;
}
