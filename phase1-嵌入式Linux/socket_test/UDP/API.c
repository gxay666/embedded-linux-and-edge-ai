#include <sys/types.h>
#include <sys/socket.h>
/**
* @brief 将接收到的消息放入缓冲区buf 中。
*
* @param sockfd 套接字文件描述符
* @param buf 缓冲区指针
* @param len 缓冲区大小
* @param flags 通信标签，详见recv 方法说明
* @param src_addr 可以填NULL，如果src_addr 不是NULL，并且底层协议提供了
消息的源地址，则该源地址将被放置在src_addr 指向的缓冲区中。
* @param addrlen 如果src_addr 不为NULL，它应初始化为与src_addr 关联的缓
冲区的大小。返回时，addrlen 被更新为包含实际源地址的大小。如果提供的缓冲区太小，
则返回的地址将被截断；在这种情况下，addrlen 将返回一个大于调用时提供的值。
* @return ssize_t 实际收到消息的大小。如果接收失败，返回-1
*/
ssize_t recvfrom(int sockfd, void *buf, size_t len, int flags, struct
sockaddr *src_addr, socklen_t *addrlen);

/**
* @brief 向指定地址发送缓冲区中的数据（一般用于UDP 模式）
*
* @param sockfd 套接字文件描述符
* @param buf 缓冲区指针
* @param len 缓冲区大小
* @param flags 通信标签，详细减send 方法说明
* @param dest_addr 目标地址。如果用于连接模式，该参数会被忽略
* @param addrlen 目标地址长度
* @return ssize_t 发送的消息大小。发送失败返回-1
*/
ssize_t sendto(int sockfd, const void *buf, size_t len, int flags,
const struct sockaddr *dest_addr, socklen_t addrlen);