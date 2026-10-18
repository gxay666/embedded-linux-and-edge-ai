/**
* @file without_buf_test.c
* @brief 演示无缓冲（_IONBF）模式下数据直接写入目标文件：
*        setvbuf 设置无缓冲后，fprintf 写入 "hello" 会立即经由 write 落到
*        test.txt，之后 execve 替换进程映像也不会丢失数据。
*
* 编译运行：make without_buf_test
*
* 预期结果（本机实测）：
*   test.txt 内容为 "hello"（5 字节）
*   execve 成功，进程被 /usr/bin/ping 替换并输出 ping 的结果
*
* @note 无缓冲下每次输出都要陷入内核，系统调用开销较大；它适合要求立即
*       输出的场景（stderr 默认无缓冲），普通文件一般用全缓冲更高效。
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
    // 设置文件为行缓冲模式
    if (setvbuf(file, NULL, _IONBF, 0) != 0)
    {
        perror("Failed to set buffer mode");
        return 1;
    }
    fprintf(file, "hello");
    char *argv[] = {"/usr/bin/ping", "-c", "1", "www.baidu.com", NULL};
    char *envp[] = {NULL};
    execve("/usr/bin/ping", argv, envp);
    perror("execve");
    return 0;
}