#include <stdio.h>
#include <unistd.h>
//两个进程的 val 变量是完全独立的
//同一个地址，但是内容不同，因为用的是虚拟内存
int main()
{
    int val = 123;
    // 定义变量接收子进程 PID
    __pid_t pid;
    // 创建一个子进程
    if ((pid = fork()) > 0)
    {
        sleep(1);
        printf("父进程中 val 的内容是: %d\nval 所在的地址是: %p\n", val,
               &val);
    }
    else if (pid == 0)
    {
        val = 321;
        printf("子进程中 val 的内容是: %d\nval 所在的地址是: %p\n", val,
               &val);
    }
    else
    {
        printf("子进程创建失败\n");
    }
    return 0;
}