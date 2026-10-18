/**
* @file multi_conn_threads_server.c
* @brief 演示多连接 TCP 并发服务端：主线程循环 accept，每接受一个客户端就创建
*        一个 detached 子线程，由子线程独立完成该连接的收发，主线程继续 accept
*        下一个连接。
*          - 主线程：socket -> bind(0.0.0.0:6666) -> listen(128) -> accept 循环
*          - 子线程：循环 recv 客户端数据并打印，回送 "reveived~\n"；
*            对端关闭连接后再回送 "receive your shutdown signal\n"，
*            最后 shutdown/close 并释放缓冲区
*
* 编译运行（本目录暂无 makefile）：
*   gcc -Wall -o multi_conn_threads_server multi_conn_threads_server.c -lpthread
*   ./multi_conn_threads_server
*
* 预期输出（每建立一个连接）：
*   与客户端from <IP> at PORT <PORT> 文件描述符<fd> 建立连接
*   创建子线程并处理为detached 状态
*   reveive message from client_fd: <fd>: <客户端消息>
*   客户端client_fd: <fd> 请求关闭连接......
*   释放client_fd: <fd> 资源
*
* @note pthread_detach 让子线程结束后由系统自动回收资源，主线程无需 join；
*       但 accept 循环中的 client_fd 是栈变量，通过取址 (&client_fd) 传给
*       子线程存在竞争窗口，生产代码应传值或为每个连接动态分配一份副本。
*       另外 recv 不会自动在数据末尾补 '\0'，打印前应先手动终止字符串。
*/
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <unistd.h>
#define handle_error(cmd, result) \
    if (result < 0)               \
    {                             \
        perror(cmd);              \
        return -1;                \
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
        printf("服务端读缓存创建异常，断开连接\n");
        shutdown(client_fd, SHUT_WR);
        close(client_fd);
        perror("malloc sever read_buf");
        return NULL;
    }
    // 判断内存是否分配成功
    write_buf = malloc(sizeof(char) * 1024);
    if (!write_buf)
    {
        printf("服务端写缓存创建异常，断开连接\n");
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
        printf("reveive message from client_fd: %d: %s\n", client_fd,
               read_buf);
        strcpy(write_buf, "reveived~\n");
        send_count = send(client_fd, write_buf, 1024, 0);
        if (send_count < 0)
        {
            perror("send");
        }
    }
    printf("客户端client_fd: %d 请求关闭连接......\n", client_fd);
    strcpy(write_buf, "receive your shutdown signal\n");
    send_count = send(client_fd, write_buf, 1024, 0);
    if (send_count < 0)
    {
        perror("send");
    }
    printf("释放client_fd: %d 资源\n", client_fd);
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
    // 接受client 连接
    while (1)
    {
        int client_fd = accept(sockfd, (struct sockaddr *)&client_addr,
                               &cliaddr_len);
        handle_error("accept", client_fd);
        printf("与客户端from %s at PORT %d 文件描述符%d 建立连接\n",
               inet_ntoa(client_addr.sin_addr),
               ntohs(client_addr.sin_port), client_fd);
        pthread_t pid_read_write;
        // 启动一个子线程，用来读取客户端数据，并打印到stdout
        // 要注意，此处的pid_read_write 并不是线程ID，而是用于线程处理函数的标识符
        if (pthread_create(&pid_read_write, NULL,
                           read_from_client_then_write, (void *)&client_fd))
        {
            perror("pthread_create");
        }
        // 将子线程处理为detached 状态，使其终止时自动回收资源，同时不阻塞主线程
        pthread_detach(pid_read_write);
        printf("创建子线程并处理为detached 状态\n");
    }
    printf("释放资源\n");
    close(sockfd);
    return 0;
}