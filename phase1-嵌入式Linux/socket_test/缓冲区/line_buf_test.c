/**
* @file line_buf_test.c
* @brief 演示行缓冲（_IOLBF）的刷新时机依赖换行符：
*        setvbuf 设置行缓冲后，fprintf 写入不带 '\n' 的 "hello"，行缓冲不会
*        触发刷新，紧接着 execve 替换进程映像，这段数据随缓冲区一起丢失。
*
* 编译运行：make line_buf_test
*
* 预期结果（本机实测）：
*   test.txt 为空文件（0 字节）
*   把文件中的 //fprintf(file, "hello\n"); 取消注释、注释掉上一行后再运行，
*   test.txt 内容将变为 "hello\n"
*
* @note 行缓冲通常用于终端输出（stdout 连接终端时默认行缓冲），但 setvbuf
*       可以对普通文件强制启用；缓冲区的刷新仍然只由换行符、缓冲区满、
*       fflush/fclose 或正常退出触发，execve 不会触发。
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
    if (setvbuf(file, NULL, _IOLBF, 0) != 0)
    {
        perror("Failed to set buffer mode");
        return 1;
    }
    fprintf(file, "hello");
    //fprintf(file, "hello\n");
    char *argv[] = {"/usr/bin/ping", "-c", "1", "www.baidu.com", NULL};
    char *envp[] = {NULL};
    execve("/usr/bin/ping", argv, envp);
    perror("execve");
    return 0;
}