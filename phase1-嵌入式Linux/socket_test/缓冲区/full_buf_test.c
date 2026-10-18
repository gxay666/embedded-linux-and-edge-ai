/**
* @file full_buf_test.c
* @brief 演示全缓冲（_IOFBF）下未刷新缓冲区就被 execve 替换进程映像的后果：
*        setvbuf 设置全缓冲后 fprintf 写入 "hello\n"，但既没有 fflush 也没有
*        fclose，随后直接 execve 执行 ping。用户态 stdio 缓冲区随旧进程映像
*        一起被丢弃，test.txt 中不会留下任何数据。
*
* 编译运行：make full_buf_test
*
* 预期结果（本机实测）：
*   test.txt 为空文件（0 字节）
*   execve 成功，进程被 /usr/bin/ping 替换并输出 ping 的结果
*
* @note execve 只保留文件描述符等内核资源，不会刷新 stdio 缓冲区；
*       因此 fork 后、exec 前通常要先 fflush(stdout)，否则重定向到文件时
*       printf 的内容可能丢失。
*/
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <fcntl.h>
int main()
{
    FILE *file = fopen("/home/gxay/桌面/嵌入式linux+端侧AI/phase1-嵌入式Linux/socket_test/缓冲区/test.txt", "w");
    if (file == NULL)
    {
        perror("Failed to open file");
        return 1;
    }
    // 设置文件为全缓冲模式
    if (setvbuf(file, NULL, _IOFBF, 0) != 0)
    {
        perror("Failed to set buffer mode");
        return 1;
    }
    fprintf(file, "hello\n");
    char *argv[] = {"/usr/bin/ping", "-c", "1", "www.baidu.com", NULL};
    char *envp[] = {NULL};
    execve("/usr/bin/ping", argv, envp);
    perror("execve");
    return 0;
}