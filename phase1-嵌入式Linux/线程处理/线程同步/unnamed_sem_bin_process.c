#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
// 无名信号量实际上可以用于任意进程间的通信，而不仅限于父子
// 进程。在非父子进程通信时，共享资源的初始化和释放要格外注意，必须按照合理的顺序
// 进行。
int main()
{
    char *shm_sem_name = "unnamed_sem_shm";
    char *shm_value_name = "unnamed_sem_shm_value";
    // 创建内存共享对象
    int sem_fd = shm_open(shm_sem_name, O_CREAT | O_RDWR, 0666);
    int value_fd = shm_open(shm_value_name, O_CREAT | O_RDWR, 0666);
    // 调整内存共享对象的大小
    ftruncate(sem_fd, sizeof(sem_t));
    ftruncate(value_fd, sizeof(int));
    // 将内存共享对象映射到共享内存区域
    sem_t *sem = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE,
                      MAP_SHARED, sem_fd, 0);
    int *value = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
                      MAP_SHARED, value_fd, 0);
    // 初始化共享变量和信号量的值
    sem_init(sem, 1, 1);//第二个变量表示是否为进程间共享，1表示是，0表示不是
    *value = 0;
    int pid = fork();
    if (pid > 0)
    {
        sem_wait(sem);
        int tmp = *value + 1;
        sleep(1);
        *value = tmp;
        sem_post(sem);
        // 等待子进程执行完毕
        waitpid(pid, NULL, 0);
        printf("this is father, child finished\n");
        printf("the final value is %d\n", *value);
    }
    else if (pid == 0)
    {
        sem_wait(sem);
        int tmp = *value + 1;
        sleep(1);
        *value = tmp;
        sem_post(sem);
    }
    else
    {
        perror("fork");
    }

    if (pid > 0)
    {
        // 父进程释放资源
        if (sem_destroy(sem) == -1)
        {
            perror("sem_destroy");
        }
    }

    if (munmap(sem, sizeof(sem)) == -1)
    {
        perror("munmap sem");
    }
    // 无论父子进程都应该解除共享内存的映射，并关闭共享对象的文件描述符
    if (munmap(value, sizeof(int)) == -1)
    {
        perror("munmap value");
    }

    if (close(sem_fd) == -1)
    {
        perror("close sem");
    }

    if (close(value_fd) == -1)
    {
        perror("close value");
    }
    // 如果调用时别的进程仍在使用共享对象，则等待所有进程释放资源后，才会销毁相关资源。
    // shm_unlink 只能调用一次,这里在父进程中调用 shm_unlink
    if (pid > 0)
    {

        if (shm_unlink(shm_sem_name) == -1)
        {
            perror("father shm_unlink shm_sem_name");
        }

        if (shm_unlink(shm_value_name) == -1)
        {
            perror("father shm_unlink shm_value_name");
        }
    }
    return 0;
}