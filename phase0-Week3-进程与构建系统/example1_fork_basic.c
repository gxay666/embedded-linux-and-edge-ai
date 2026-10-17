/*
 * 示例 1：fork 基础 —— 一次调用，两个返回值
 *
 * 三个核心观察点：
 *   1. fork() 调用一次，返回两次：父进程里返回子进程 PID（>0），子进程里返回 0
 *   2. fork 之前的代码只执行一次，fork 之后的代码父子各执行一遍
 *   3. 子进程用 getpid() 拿自己的 PID，用 getppid() 拿父进程的 PID
 *
 * 编译：gcc -g -O0 example1_fork_basic.c -o example1
 * 运行：./example1   （多跑几次，观察父子输出顺序不一定相同——谁先执行由调度器决定）
 *
 * 注意：用 make 跑（经管道，stdout 变全缓冲）时，"fork 之前"这句可能打印两遍
 * —— 这是 fork 复制了没刷新的缓冲区，不是 bug 复现。原理和解决见
 * example6_fork_buffer.c + 笔记第 8 节 Q7。
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    printf("fork 之前: 只有父进程在执行, PID=%d\n", getpid());

    pid_t pid = fork();   /* ← 从这里开始，世界一分为二 */

    if (pid < 0) {
        /* fork 失败：进程数超限或内存不足 */
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        /* 子进程分支：fork 在子进程里返回 0 */
        printf("子进程: fork 返回 %d, 我的 PID=%d, 我的父进程 PPID=%d\n",
               pid, getpid(), getppid());
    } else {
        /* 父进程分支：fork 在父进程里返回子进程的 PID */
        printf("父进程: fork 返回 %d (= 子进程的 PID), 我的 PID=%d\n",
               pid, getpid());
        wait(NULL);   /* 父进程等子进程退出（不 wait 的后果见 example/实践 僵尸实验） */
    }

    /* fork 之后的代码：父子进程各执行一遍 */
    printf("=== fork 之后的共同代码: PID=%d 也执行到这里 ===\n", getpid());
    return 0;
}
