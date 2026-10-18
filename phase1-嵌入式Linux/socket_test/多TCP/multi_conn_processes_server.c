/**
* @file multi_conn_processes_server.c
* @brief 演示多连接 TCP 并发服务端的"多进程"模型：主进程循环 accept，每接受
*        一个客户端就 fork 出一个子进程，由子进程独立完成该连接的收发，父进程
*        关闭 client_fd 后继续 accept 下一个连接。
*          - 父进程：socket -> bind(0.0.0.0:6666) -> listen(128) -> accept 循环
*          - 子进程：close(sockfd) 后调用 read_from_client_then_write() 收发，
*            结束后 close(client_fd) 并 exit
*          - SIGCHLD：zombie_dealer() 在循环中 waitpid(-1, ..., WNOHANG) 回收
*            所有已退出的子进程，避免僵尸进程
*
* 编译运行（本目录的 makefile 暂未包含多进程目标）：
*   gcc -Wall -o multi_conn_processes_server multi_conn_processes_server.c
*   ./multi_conn_processes_server
*
* 预期输出：
*   this is father, pid is <父pid>, continue accepting...
*   与客户端from <IP> at PORT <PORT> 文件描述符<fd> 建立连接
*   新的服务端pid 为: <子pid>
*   服务端pid: <子pid>: reveive message from client_fd: <fd>: <消息>
*   服务端pid: <子pid>: 客户端client_fd: <fd> 请求关闭连接......
*   子进程: <子pid> 以<状态> 状态正常退出，已被回收
*
* @note 与 multi_conn_threads_server.c 的线程模型对比：进程模型隔离性更好，
*       单个连接崩溃不会影响其他连接，但 fork 开销更大、进程间共享数据需要
*       IPC；线程模型更轻量，但共享地址空间需要注意同步。
*       SIGCHLD 处理函数中调用 printf 并非严格异步信号安全，生产代码通常
*       只置标志位（或使用 self-pipe）后由主循环完成回收。
*       与线程版相同，recv 不会自动补 '\0'，打印前应手动终止字符串。
*/
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#define handle_error(cmd, result) \
    if (result < 0)               \
    {                             \
        perror(cmd);              \
        return -1;                \
    }
void zombie_dealer(int sig)
{
    pid_t pid;
    int status;
    // 一个SIGCHLD 可能对应多个子进程的退出
    // 使用while 循环回收所有退出的子进程，避免僵尸进程的出现
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0)
    {
        if (WIFEXITED(status))
        {
            printf("子进程: %d 以%d 状态正常退出，已被回收\n", pid,
                   WEXITSTATUS(status));
        }
        else if (WIFSIGNALED(status))
        {
            printf("子进程: %d 被%d 信号杀死，已被回收\n", pid,
                   WTERMSIG(status));
        }
        else
        {
            printf("子进程: %d 因其它原因退出，已被回收\n", pid);
        }
    }
}
void *read_from_client_then_write(void *argv)
{
    int client_fd = *(int *)argv;
    ssize_t count = 0, send_count = 0;
    char *read_buf = NULL;
    char *write_buf = NULL;
    read_buf = malloc(sizeof(char) * 1024);
    // 判断内存是否分配成功
    if (!read_buf)
    {
        printf("服务端pid: %d: 读缓存创建异常，断开连接\n", getpid());
        shutdown(client_fd, SHUT_WR);
        close(client_fd);
        perror("malloc sever read_buf");
        return NULL;
    }
    // 判断内存是否分配成功
    write_buf = malloc(sizeof(char) * 1024);
    if (!write_buf)
    {
        printf("服务端pid: %d: 写缓存创建异常，断开连接\n", getpid());
        free(read_buf);
        shutdown(client_fd, SHUT_WR);
        close(client_fd);
        perror("malloc server write_buf");
        return NULL;
    }
    while ((count = recv(client_fd, read_buf, 1024, 0)))
    {
        if (count < 0)
        {
            perror("recv");
        }
        printf("服务端pid: %d: reveive message from client_fd: %d: %s\n",
               getpid(), client_fd, read_buf);
        sprintf(write_buf, "服务端pid: %d: reveived~\n", getpid());
        send_count = send(client_fd, write_buf, 1024, 0);
        if (send_count < 0)
        {
            perror("send");
        }
    }
    printf("服务端pid: %d: 客户端client_fd: %d 请求关闭连接......\n",
           getpid(), client_fd);
    sprintf(write_buf, "服务端pid: %d: receive your shutdown signal\n",
            getpid());
    send_count = send(client_fd, write_buf, 1024, 0);
    if (send_count < 0)
    {
        perror("send");
    }
    printf("服务端pid: %d: 释放client_fd: %d 资源\n", getpid(),
           client_fd);
    shutdown(client_fd, SHUT_WR);
    close(client_fd);
    free(read_buf);
    free(write_buf);
    return NULL;
}
int main(int argc, char const *argv[])
{
    int sockfd, temp_result;
    struct sockaddr_in server_addr, client_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    memset(&client_addr, 0, sizeof(client_addr));
    // 声明IPV4 通信协议
    server_addr.sin_family = AF_INET;
    // 我们需要绑定0.0.0.0 地址，转换成网络字节序后完成设置
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    // 端口随便用一个，但是不要用特权端口
    server_addr.sin_port = htons(6666);
    // 创建server socket
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    handle_error("socket", sockfd);
    // 绑定地址
    temp_result = bind(sockfd, (struct sockaddr *)&server_addr,
                       sizeof(server_addr));
    handle_error("bind", temp_result);
    // 进入监听模式
    temp_result = listen(sockfd, 128);
    handle_error("listen", temp_result);
    socklen_t cliaddr_len = sizeof(client_addr);
    // 注册信号处理函数，处理SIGCHLD 信号，避免僵尸进程出现
    signal(SIGCHLD, zombie_dealer);
    // 接受client 连接
    while (1)
    {
        int client_fd = accept(sockfd, (struct sockaddr *)&client_addr,
                               &cliaddr_len);
        handle_error("accept", client_fd);
        pid_t pid = fork();
        if (pid > 0)
        {
            printf("this is father, pid is %d, continue accepting...\n",
                   getpid());
            // 父进程不需要处理client_fd，释放文件描述符，使其引用计数减一，以便子进程释放client_fd 后，其引用计数可以减为0, 从而释放资源
            close(client_fd);
        }
        else if (pid == 0)
        {
            // 子进程不需要处理sockfd，释放文件描述符，使其引用计数减一
            close(sockfd);
            printf("与客户端from %s at PORT %d 文件描述符%d 建立连接\n",
                   inet_ntoa(client_addr.sin_addr),
                   ntohs(client_addr.sin_port), client_fd);
            printf("新的服务端pid 为: %d\n", getpid());
            // 读取客户端数据，并打印到stdout
            read_from_client_then_write((void *)&client_fd);
            // 释放资源并终止子进程
            close(client_fd);
            exit(EXIT_SUCCESS);
        }
    }
    printf("释放资源\n");
    close(sockfd);
    return 0;
}