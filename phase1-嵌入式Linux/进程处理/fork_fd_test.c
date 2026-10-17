#include <sys/stat.h>   /* mode_t 类型及 0644 等文件权限宏 */
#include <stdio.h>      /* printf perror 标准输入输出 */
#include <stdlib.h>     /* exit EXIT_FAILURE 进程退出 */
#include <unistd.h>     /* fork sleep write close 等系统调用 */
#include <fcntl.h>      /* open 及各种 O_ 打开标志 */
#include <string.h>     /* strcpy strlen 字符串操作 */

/**
* 整个进程睡眠指定秒数,如果在 sleep()期间进程接收到信号,且信号有相应的处理函
数,则 sleep()可能提前结束,并返回剩余未休眠的时间
*
* int seconds: 暂停的秒数
* return: unsigned int 如果 sleep()函数正常执行且休眠时间结束,则返回 0;如果
sleep()由于接收到信号而被提前唤醒,则返回剩余的未休眠秒数

unsigned int sleep(unsigned int seconds);
*/

int main(int argc, char const *argv[])
{
    // fork 之前
    // 打开一个文件
    int fd = open("io.txt", O_CREAT | O_WRONLY | O_APPEND, 0644);
    if (fd == -1)
    {
        perror("open");
        exit(EXIT_FAILURE);
    }
    char buffer[1024]; // 缓冲区存放写出的数据
    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork");
        exit(EXIT_FAILURE);
    }
    else if (pid == 0)
    {
        // 子进程代码
        strcpy(buffer, "这是子进程写入的数据!\n");
    }
    else
    {
        // 父进程代码
        sleep(1);
        strcpy(buffer, "这是父进程写入的数据!\n");
    }
    // 父子进程都要执行的代码
    ssize_t bytes_write = write(fd, buffer, strlen(buffer));
    if (bytes_write == -1)
    {
        perror("write");
        close(fd);
        exit(EXIT_FAILURE);
    }
    printf("写入数据成功\n");
    // 使用完毕之后关闭
    close(fd);
    if (pid == 0)
    {
        printf("子进程写入完毕,并释放文件描述符\n");
    }
    else
    {
        printf("父进程写入完毕,并释放文件描述符\n");
    }
    return 0;
}