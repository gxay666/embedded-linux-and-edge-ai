/**
* @file udp_server.c
* @brief 演示 UDP 服务端：创建 SOCK_DGRAM 套接字并 bind 到 0.0.0.0:6666，
*        循环用 recvfrom 接收客户端数据报，打印来源 IP/端口后回送 "OK\n"；
*        收到以 "EOF" 开头的数据报时回送 "EOF" 并退出。
*
* 编译运行（本目录暂无 makefile）：
*   gcc -Wall -o udp_server udp_server.c
*   ./udp_server
*
* 预期输出：
*   received msg from 127.0.0.1 at port <客户端端口>: <消息>
*   received EOF from client, existing...
*
* @note UDP 无连接，服务端不维护每个客户端的状态，通过 recvfrom 返回的源地址
*       区分请求并调用 sendto 回复；本例单线程串行处理，适合理解 sendto/
*       recvfrom 的基本用法。服务端每次固定发送 4 字节（"OK\n\0" 或 "EOF\0"）。
*/
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#define handle_error(cmd, result) \
    if (result < 0)               \
    {                             \
        perror(cmd);              \
        return -1;                \
    }
int main(int argc, char const *argv[])
{
    int sockfd, temp_result;
    struct sockaddr_in server_addr, client_addr;
    char *buf = malloc(1024);
    memset(&server_addr, 0, sizeof(server_addr));
    memset(&client_addr, 0, sizeof(client_addr));
    // 声明IPV4 通信协议
    server_addr.sin_family = AF_INET;
    // 我们需要绑定0.0.0.0 地址，转换成网络字节序后完成设置
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    // 端口随便用一个，但是不要用特权端口
    server_addr.sin_port = htons(6666);
    // 创建server socket，注意通信类型
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    handle_error("socket", sockfd);
    // 绑定地址
    temp_result = bind(sockfd, (struct sockaddr *)&server_addr,
                       sizeof(server_addr));
    handle_error("bind", temp_result);
    do
    {
        // 清空缓冲区
        memset(buf, 0, 1024);
        // 尝试接受数据
        socklen_t client_addr_len = sizeof(client_addr);
        temp_result = recvfrom(sockfd, buf, 1024, 0, (struct sockaddr *)&client_addr, &client_addr_len);
        handle_error("recvfrom", temp_result);
        // 如果客户端发来的不是EOF
        if (strncmp(buf, "EOF", 3) != 0)
        {
            printf("received msg from %s at port %d: %s",
                   inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), buf);
            strcpy(buf, "OK\n");
        }
        else
        {
            printf("received EOF from client, existing...\n");
        }
        // 收到数据后回复OK 或EOF(客户端发送的是EOF 则回复EOF，否则回复OK)
        temp_result = sendto(sockfd, buf, 4, 0, (struct sockaddr *)&client_addr, client_addr_len);
        handle_error("sendto", temp_result);
    } while (strncmp(buf, "EOF", 3) != 0);
    free(buf);
    return 0;
}