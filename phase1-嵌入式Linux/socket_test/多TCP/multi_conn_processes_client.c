/**
 * @file multi_conn_processes_client.c
 * @brief 演示多连接 TCP 客户端：连接服务端后创建两个子线程，一个负责读取
 *        服务端数据并打印到 stdout，另一个负责从 stdin 读取用户输入并发送给
 *        服务端；主线程 join 两个子线程后关闭连接。
 *          - 连接目标：127.0.0.1:6666（与 multi_conn_threads_server.c 配套）
 *          - 读线程：循环 recv，收到数据后输出，对端关闭连接时退出
 *          - 写线程：循环 fgets 读取标准输入并 send，stdin 结束（Ctrl+D）后
 *            调用 shutdown(SHUT_WR) 通知服务端不再发送
 *
 * 编译运行：
 *   make multi_conn_threads          # 编译服务端和客户端
 *   ./multi_conn_threads_server      # 先启动服务端
 *   ./multi_conn_threads_client      # 另开一个终端启动客户端
 *
 * 预期输出（交互顺序取决于双方发送时机）：
 *   reveived~                        <- 服务端对每条消息的回送
 *   收到服务端的终止信号......
 *   接收到命令行的终止信号，不再写入，关闭连接......
 *   关闭资源
 *
 * @note recv 不会自动在数据末尾补 '\0'，读线程直接 fputs(read_buf, stdout)
 *       存在越界读风险，应改用 fwrite(read_buf, 1, count, stdout) 或手动
 *       终止字符串；写线程固定按 1024 字节 send，会把字符串之后的无效数据
 *       一并发出，生产代码应按实际长度发送。
 */
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <pthread.h>
#define handle_error(cmd, result) \
    if (result < 0)               \
    {                             \
        perror(cmd);              \
        return -1;                \
    }
void *read_from_server(void *argv)
{
    int sockfd = *(int *)argv;
    char *read_buf = NULL;
    ssize_t count = 0;
    read_buf = malloc(sizeof(char) * 1024);
    if (!read_buf)
    {
        perror("malloc client read_buf");
        return NULL;
    }
    while ((count = recv(sockfd, read_buf, 1024, 0)))
    {
        if (count < 0)
        {
            perror("recv");
        }
        fputs(read_buf, stdout);
    }
    printf("收到服务端的终止信号......\n");
    free(read_buf);
    return NULL;
}
void *write_to_server(void *argv)
{
    int sockfd = *(int *)argv;
    char *write_buf = NULL;
    ssize_t send_count;
    write_buf = malloc(sizeof(char) * 1024);
    if (!write_buf)
    {
        printf("写缓存申请异常，断开连接\n");
        shutdown(sockfd, SHUT_WR);
        perror("malloc client write_buf");
        return NULL;
    }
    while (fgets(write_buf, 1024, stdin) != NULL)
    {
        send_count = send(sockfd, write_buf, 1024, 0);
        if (send_count < 0)
        {
            perror("send");
        }
    }
    printf("接收到命令行的终止信号，不再写入，关闭连接......\n");
    shutdown(sockfd, SHUT_WR);
    free(write_buf);
    return NULL;
}
int main(int argc, char const *argv[])
{
    int sockfd, temp_result;
    pthread_t pid_read, pid_write;
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    // 连接本机127.0.0.1
    server_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    // 连接端口6666
    server_addr.sin_port = htons(6666);
    // 创建socket
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    handle_error("socket", sockfd);
    // 连接server
    temp_result = connect(sockfd, (struct sockaddr *)&server_addr,
                          sizeof(server_addr));
    handle_error("connect", temp_result);
    // 启动一个子线程，用来读取服务端数据，并打印到stdout
    pthread_create(&pid_read, NULL, read_from_server, (void *)&sockfd);
    // 启动一个子线程，用来从命令行读取数据并发送到服务端
    pthread_create(&pid_write, NULL, write_to_server, (void *)&sockfd);
    // 主线程等待子线程退出
    pthread_join(pid_read, NULL);
    pthread_join(pid_write, NULL);
    printf("关闭资源\n");
    close(sockfd);
    return 0;
}