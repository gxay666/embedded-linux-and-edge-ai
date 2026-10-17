#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
int main()
{
    /*exec 系列函数
    父进程跳转进入一个新进程
    推荐使用 execve
    char *__path: 需要执行程序的完整路径名
    char *const __argv[]: 指向字符串数组的指针 需要传入多个参数
    (1) 需要执行的程序命令(同*__path)
    (2) 执行程序需要传入的参数
    (3) 最后一个参数必须是 NULL
    char *const __envp[]: 指向字符串数组的指针 需要传入多个环境变量参数
    (1) 环境变量参数 固定格式 key=value
    (2) 最后一个参数必须是 NULL
    return: 成功就回不来了 下面的代码都没有意义
    失败返回-1
    int execve (const char *__path, char *const __argv[], char *const
    __envp[])
    */
    char *name = "banzhang";
    printf("我是%s %d,我现在在一楼\n", name, getpid());
    // 参数没填写够也能完成跳转,错误信息会在新程序中
    // char *args[] = {"/home/atguigu/process_test/erlou",NULL};
    // 注意:path 要填本机编译产物 erlou 的完整路径(目录移动了要同步改)
    char *args[] = {"/home/gxay/桌面/嵌入式linux+端侧AI/phase1-嵌入式Linux/进程处理/execve/erlou", name, NULL};
    // 环境变量可以不传
    // char *envs[] = {NULL};
    char *envs[] =
        {"PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin:/usr/games:/usr/local/games:/snap/bin", NULL};
    // args[0] 就是 erlou 的完整路径,直接用;成功就回不来,只有失败才会走到 if
    // exec 不会刷新 stdio 缓冲区:非终端(管道/重定向)时 printf 还在缓冲区,
    // execve 换掉进程映像会把它一起丢掉,所以跳转前先 fflush 把一楼的话说完
    fflush(stdout);
    int re = execve(args[0], args, envs);
    if (re == -1)
    {
        printf("你没机会上二楼\n");
        return -1;
    }
    return 0;
}