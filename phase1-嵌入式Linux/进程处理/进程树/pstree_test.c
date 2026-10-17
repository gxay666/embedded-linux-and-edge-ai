#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>

int main(int argc, char const *argv[])
{
    char *name = "老学员";
    printf("%s%d 在一楼精进\n", name, getpid());
    __pid_t pid = fork();
    if (pid == -1)
    {
        printf("邀请新学员失败!\n");
    }
    else if (pid == 0)
    {
        // 新学员在这里
        char *newName = "ergou";
        // erlou 由本目录 makefile 编译生成;execve 要求路径带 "/",用 "./erlou"
        char *argv[] = {"./erlou", newName, NULL};
        char *envp[] = { "PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin:/usr/games:/usr/local/games:/snap/bin", NULL };
              int re = execve(argv[0], argv, envp);
        if (re == -1)
        {
            printf("新学员上二楼失败\n");
            return 1;
        }
    }
    else
    {
        // 老学员在这里
        printf("老学员%d 邀请完%d 之后还是在一楼学习\n", getpid(), pid);
        // 等待新学员二楼结束 手动输入一个字母结束等待
        char bye = fgetc(stdin);
    }
    return 0;
}