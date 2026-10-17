#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
/**
* @brief 获取当前进程的进程号(PID)
* void: 不需要填写参数
*
* @return pid_t 当前进程自己的进程号(此函数不会失败)
*  pid_t getpid(void);
*/

/**
* @brief 获取当前进程的父进程号(PPID)
* void: 不需要填写参数
*
* @return pid_t 父进程的进程号(此函数不会失败)
* 注意: 如果父进程先退出,子进程变成孤儿进程,
* 会被 1 号进程(systemd/init)收养,此时返回 1
*  pid_t getppid(void);
*/

/**
* @brief 创建一个子进程(相当于复制,包括内存空间)
* void: 不需要填写参数
*
* @return pid_t pid_t(int 值)
* (1) 在父进程中 返回子进程的 PID
* (2) 在子进程中 返回 0
* (3) 发生错误 返回-1
*  pid_t fork(void);
*/

int main()
{
    printf("海哥教老学员%d 春暖花开!\n", getpid());
    pid_t pid = fork();  //pid_t 是一个数据类型，用来存储进程号,实质是int类型
    if (pid < 0)
    {
        // 创建新进程失败
        printf("新学员加入失败\n");
        return 1;
    }
    else if (pid == 0)
    {
        // 这里往下的代码都是新的子进程的
        printf("新学员%d 加入成功,他是老学员%d 推荐的\n",getpid(),getppid());
    }
    else
    {
        // 这里往下继续运行父进程
        printf("老学员%d 继续深造,他推荐了%d\n", getpid(), pid);
    }
    return 0;
}