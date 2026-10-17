/*
 * 示例 6：fork 与缓冲区 —— 为什么 fork 之后 printf 会打印两遍（经典面试题）
 *
 * 原理：
 *   stdout 的缓冲策略取决于输出目标：
 *     - 输出到终端   = 行缓冲（遇到 \n 就写出去）
 *     - 输出到文件/管道 = 全缓冲（攒满 4KB 才写）
 *   fork 复制整个地址空间时，会把"还没写出去的缓冲区"一起复制。
 *   父子进程退出时各自刷新自己的缓冲区 → 同一段内容写两遍。
 *
 * 验证方法（两种跑法对比）：
 *   make example6                # 经 make 管道跑：全缓冲 → 看到打印两遍
 *   gcc -g -O0 example6_fork_buffer.c -o example6 && ./example6   # 终端直跑：行缓冲 → 只打一遍
 *   ./example6 > out.txt; cat out.txt   # 重定向到文件 → 全缓冲 → 又是两遍
 *
 * 解决办法（两种都展示在下面）：
 *   1. fork 之前 fflush(stdout)   —— 把缓冲区先写出去，复制时就没什么可复制的
 *   2. 子进程用 _exit() 退出      —— _exit 不刷新缓冲区（exit 会刷新）
 *
 * 这也是 example1/example3 用 make 跑时输出有重复的原因，对照着看。
 */

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    /* ===== 实验 A：不处理 → 重定向时打印两遍 ===== */
    printf("实验 A: 这句没有换行符，还躺在缓冲区里");   /* 注意：没有 \n！ */
    pid_t pid = fork();   /* ← 缓冲区里的这句话被复制给了子进程 */
    if (pid == 0) {
        exit(0);          /* 子进程 exit → 刷新自己的缓冲区 → 打印第 1 遍 */
    }
    wait(NULL);
    exit(0);              /* 父进程 exit → 刷新自己的缓冲区 → 打印第 2 遍 */

    return 0;   /* 不会执行到这里 */
}
