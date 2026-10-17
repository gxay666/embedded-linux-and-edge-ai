#include <sys/types.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
//匿名管道是位于内核的一块缓冲区，用于进程间通信。创建匿名管道的系统调用为pipe。
/*
* 在内核空间创建管道，用于父子进程或者其他相关联的进程之间通过管道进行双向的数据传输。。
* pipefd: 用于返回指向管道两端的两个文件描述符。pipefd[0]指向管道的读端。pipefd[1]指向管道的写端。
* return: 成功0
    不成功 -1，并且 pipefd 不会改变
*/
//#define EXIT_FAILURE    0     // 退出失败
//#define EXIT_SUCCESS    1     // 退出成功

//#define STDIN_FILENO     0    //标准输入
//#define STDOUT_FILENO    1    //标准输出
//#define STDERR_FILENO0   2    //标准错误

int main(int argc, char const *argv[])
{
    int pipefd[2];
    pid_t cpid;
    char buf;
    if (argc != 2)
    {
        fprintf(stderr, "%s:请填写需要传递的信息\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    if (pipe(pipefd) == -1)
    {
        perror("创建管道失败\n");
        exit(EXIT_FAILURE);
    }
    cpid = fork();
    if (cpid == -1)
    {
        perror("邀请新学员失败!\n");
        exit(EXIT_FAILURE);
    }
    if (cpid == 0)
    {
        // 新学员读数据 关闭写端
        close(pipefd[1]);
        char str[100] = {0};
        sprintf(str, "新学员%d 收到邀请\n", getpid());
        write(STDOUT_FILENO, str, sizeof(str));
        // 一直读取读端的数据 单个字节读取方便读取结尾 直到数据结束或出错
        while (read(pipefd[0], &buf, 1) > 0)
        {
            // 将读取数据写到标准输出
            write(STDOUT_FILENO, &buf, 1);
        }
        // 输出换行
        write(STDOUT_FILENO, "\n", 1);
        close(pipefd[0]);
        _exit(EXIT_SUCCESS);
    }
    else
    {
        // 老学员写数据 关闭读端
        close(pipefd[0]);
        // 写入传入的参数到管道的写端
        printf("老学员%d 发出邀请\n", getpid());
        write(pipefd[1], argv[1], strlen(argv[1]));
        // 写完之后关闭写端
        close(pipefd[1]);
        // 等待子进程结束
        waitpid(cpid, NULL, 0);
        exit(EXIT_SUCCESS);
    }
}

//Pipe 是匿名管道，只能在有父子关系的进程间使用