/**
* @file udp_client.c
* @brief 演示 UDP 客户端：创建 SOCK_DGRAM 套接字，循环从标准输入读取数据，
*        用 sendto 发送到 127.0.0.1:6666，再用 recvfrom 接收服务端回送；
*        收到以 "EOF" 开头的回复后退出。
*
* 编译运行（本目录暂无 makefile）：
*   gcc -Wall -o udp_client udp_client.c
*   ./udp_client                  # 先启动 udp_server
*
* 预期输出：
*   Type something you want to send: <输入内容>
*   received msg from 127.0.0.1 at port 6666: OK
*   Type something you want to send: EOF
*   （输入 EOF 或按 Ctrl+D 后客户端退出）
*
* @note UDP 是无连接、不可靠的数据报协议：sendto/recvfrom 不保证数据报的
*       到达、顺序和去重。本例每发一条就阻塞等待一条回复，属于简单的停等交互。
    *UDP 通讯也使用socket，但是接收和发送的函数与TCP 不一样。由于UDP 不存在握
    *手这一步骤，所以在绑定地址之后，服务端不需要listen，客户端也不需要connect，服务
    *端同样不需要accept。只要服务端绑定以后，就可以相互发消息了
*/
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#define handle_error(cmd, result) \
    if (result < 0)               \
    {                             \
        perror(cmd);              \
        return -1;                \
    }
int main(int argc, char const *argv[])
{
    int sockfd, temp_result;
    struct sockaddr_in server_addr;
    char *buf = malloc(1024);
    memset(&server_addr, 0, sizeof(server_addr));
    // 声明IPV4 通信协议
    server_addr.sin_family = AF_INET;
    // 我们需要绑定0.0.0.0 地址，转换成网络字节序后完成设置
    server_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    // 端口随便用一个，但是不要用特权端口
    server_addr.sin_port = htons(6666);
    // 创建server socket，注意通信类型
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    handle_error("socket", sockfd);
    do
    {
        write(STDOUT_FILENO, "Type something you want to send: ", 34);
        // 从标准输入读取数据
        int buf_len = read(STDIN_FILENO, buf, 1023);
        if (buf_len <= 0)
        {
            // 标准输入结束（Ctrl+D）或读取出错，退出循环
            break;
        }
        temp_result = sendto(sockfd, buf, buf_len, 0, (struct sockaddr *)&server_addr, sizeof(server_addr));
        handle_error("sendto", temp_result);
        // 清空缓冲区
        memset(buf, 0, 1024);
        // 尝试接受数据
        temp_result = recvfrom(sockfd, buf, 1024, 0, NULL, NULL);
        handle_error("recvfrom", temp_result);
        // 如果服务端发来的不是EOF
        if (strncmp(buf, "EOF", 3) != 0)
        {
            printf("received msg from %s at port %d: %s",
                   inet_ntoa(server_addr.sin_addr), ntohs(server_addr.sin_port), buf);
        }
    } while (strncmp(buf, "EOF", 3) != 0);
    free(buf);
    return 0;
}