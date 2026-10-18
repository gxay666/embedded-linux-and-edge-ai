/**
* @file full_buf_fflush_test.c
* @brief 演示全缓冲（_IOFBF）下用 fflush 主动刷新缓冲区：
*        与 full_buf_test.c 流程相同，但在 execve 之前调用 fflush(file)，
*        强制把用户态缓冲区里的 "hello\n" 写入 test.txt，数据得以保留。
*
* 编译运行：make full_buf_fflush_test
*
* 预期结果（本机实测）：
*   test.txt 内容为 "hello\n"（6 字节）
*   execve 成功，进程被 /usr/bin/ping 替换并输出 ping 的结果
*
* @note fflush 只把数据从用户态缓冲区交给内核（write），不保证写到磁盘；
*       需要持久化还要配合 fsync 或 fdatasync。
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
    fflush(file);
    char *argv[] = {"/usr/bin/ping", "-c", "1", "www.baidu.com", NULL};
    char *envp[] = {NULL};
    execve("/usr/bin/ping", argv, envp);
    perror("execve");
    return 0;
}