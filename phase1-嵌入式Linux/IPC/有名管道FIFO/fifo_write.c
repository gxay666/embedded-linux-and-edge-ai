#include <fcntl.h>    // open() 系统调用及 O_WRONLY 等 O_ 标志、fcntl()
#include <unistd.h>   // read() / write() / close() 系统调用、STDIN_FILENO 标准输入常量
#include <stdio.h>    // printf() 标准输出 / perror() 错误输出
#include <sys/stat.h> // mkfifo() 创建有名管道、mode_t 类型及 0664 等权限宏
#include <stdlib.h>   // exit() 退出进程 / EXIT_FAILURE 失败退出码
#include <string.h>   // 字符串处理函数（strlen / strcpy 等，本例未直接用）
#include <errno.h>    // errno 全局变量：mkfifo 失败时区分原因（17 = EEXIST 文件已存在）

/**
* @name mkfifo
* @brief 用于创建有名管道。该函数可以创建一个路径为 pathname 的 FIFO 专用文件，
mode 指定了 FIFO 的权限，FIFO 的权限和它绑定的文件是一致的。FIFO 和 pipe 唯一的
区别在于创建方式的差异。一旦创建了 FIFO 专用文件，任何进程都可以像操作文件一样
打开 FIFO，执行读写操作。
*
* @param pathname 有名管道绑定的文件路径
* @param mode 有名管道绑定文件的权限
* @return int
*/
int main()
{
    int fd;
    char *pipe_path = "/tmp/myfifo";
    // 创建有名管道，权限设置为 0664
    if (mkfifo(pipe_path, 0664) != 0)
    {
        perror("mkfifo failed");
        if (errno != EEXIST) // errno == EEXIST 表示文件已存在
        {
            exit(EXIT_FAILURE);
        }
    }
    // 打开有名管道用于写入
    fd = open(pipe_path, O_WRONLY);
    if (fd == -1)
    {
        perror("open failed");
        exit(EXIT_FAILURE);
    }
    char write_buf[100];
    ssize_t read_num;
    while ((read_num = read(STDIN_FILENO, write_buf, 100)) > 0)
    {
        write(fd, write_buf, read_num);
    }
    if (read_num < 0)
    {
        perror("read");
        printf("命令行数据读取异常，退出");
        close(fd);
        exit(EXIT_FAILURE);
    }
    printf("发送管道退出，进程终止\n");
    close(fd);

    // 有名管道使用完成后，应该通过 unlink 调用清除相关资源。
    /**
     * @brief 从文件系统中清除一个名称及其链接的文件
     * @name unlink
     * @param pathname 文件路径
     * @return int 成功返回 0，失败返回-1，并设置 errno
     */
    if (unlink(pipe_path) == -1)
    {
        perror("fifo_write unlink");
    }
    return 0;
}