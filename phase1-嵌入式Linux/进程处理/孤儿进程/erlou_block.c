#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>
int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("参数不够,上不了二楼.\n");
        return 1; // 当没有传入参数时，应返回非零值表示错误
    }
    printf("我是%s %d,我跟海哥上二楼啦!\n", argv[1], getpid());
    // 挂起子进程
    sleep(100);
    return 0;
}


//得出结论：孤儿进程会被其祖先自动领养。
//此时的子进程因为和终端切断了联系，所以很难再进行标准输入使其停止了，
//所以写代码的时候一定要注意避免出现孤儿进程。