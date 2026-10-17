#include <stdio.h>
#include <semaphore.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
// /named_sem 信号量在/dev/shm 目录下，信号量名称去掉'/'后补充'sem.'前
//缀得到的字符串就是它在 tmpfs 中的对应文件名，即 /dev/shm/sem.named_sem
int main()
{
    char *sem_name = "/named_sem";
    // 初始化有名信号量
    sem_t *sem = sem_open(sem_name, O_CREAT, 0666, 0);
    pid_t pid = fork();
    if (pid > 0)
    {
        sem_wait(sem);
        printf("this is father\n");
        // 等待子进程执行完毕
        waitpid(pid, NULL, 0);
        // 释放引用
        sem_close(sem);
        // 释放有名信号量
        if (sem_unlink(sem_name) == -1)
        {
            perror("sem_unlink");
        }
    }
    else if (pid == 0)
    {
        sleep(1);
        printf("this is son\n");
        sem_post(sem);
        // 释放引用
        sem_close(sem);
    }
    else
    {
        perror("fork");
    }
    return 0;
}