#include <arpa/inet.h>
/**
 * @brief 将无符号整数hostlong 从主机字节顺序（h）转换为网络字节顺序（n）。
 */
uint32_t htonl(uint32_t hostlong);
/**
* @brief 将无符号短整数hostshort 从主机字节顺序（h）转换为网络字节顺序
（n）。
*/
uint16_t htons(uint16_t hostshort);
/**
 * @brief 将无符号整数netlong 从网络字节顺序（n）转换为主机字节顺序（h）。
 */
uint32_t ntohl(uint32_t netlong);
/**
 * @brief 将无符号短整数netshort 从网络字节顺序（n）转换为主机字节顺序（h）。
 */
uint16_t ntohs(uint16_t netshort);

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
/**
* @brief 将来自IPv4 点分十进制表示法的Internet 主机地址cp 转换为二进制形
式（以网络字节顺序）并将其存储在inp 指向的结构体中。
* @return int 成功返回1;失败返回0
*/
int inet_aton(const char *cp, struct in_addr *inp);
/**
* @brief 将来自IPv4 点分十进制表示法的Internet 主机地址cp 转换为网络字节
顺序的二进制数据。
* @return 如果输入无效，则返回INADDR_NONE（通常为-1）。使用此函数存在问题，
因为-1 是一个有效地址（255.255.255.255）。请优先使用inet_aton()、
inet_pton(3) 或getaddrinfo(3)，它们提供了更清晰的错误返回方式。
*/
in_addr_t inet_addr(const char *cp);
/**
 * * @brief 函数将字符串cp（以IPv4 点分十进制表示法表示）转换为适合用作
Internet 网络地址的主机字节顺序中的数字。
* @return in_addr_t 成功时，返回转换后的地址。如果输入无效，则返回-1。
*/
in_addr_t inet_network(const char *cp);

/* 
@brief
字符串格式转换为sockaddr_in 格式
@param int af: 通常为AF_INET 用于IPv4 地址，或AF_INET6 用于IPv6 地址
@param
char *src: 包含IP 地址字符串的字符数组，如果是IPv4 地址，格式为点
分十进制（如"192.168.1.1"）；如果是IPv6 地址，格式为冒号分隔的十六进制表示
（如"2001:0db8:85a3:0000:0000:8a2e:0370:7334"）
@param
void *dst：指向一个足够大的缓冲区（对于IPv4 是一个struct
in_addr 结构体，对于IPv6 是一个struct in6_addr 结构体），用于存储转换后的二
进制IP 地址
@return int : 成功转换返回0; 输入地址错误返回1;发生错误返回-1
*/
int inet_pton(int af, const char *src, void *dst);

/**
* @brief
*
* @param in 将以网络字节顺序给出的Internet 主机地址in 转换为IPv4 点分十
进制表示法的字符串。字符串存储在静态分配的缓冲区中，后续调用将覆盖该缓冲区。
* @return char* 缓冲区指针
*/
char *inet_ntoa(struct in_addr in);

/**
* @brief 是inet_netof() 和inet_lnaof() 的反函数。它返回一个以网络字节顺
序表示的Internet 主机地址，由主机字节顺序中的网络号net 和本地地址host 组成。
*/
struct in_addr inet_makeaddr(in_addr_t net, in_addr_t host);

/**
* @brief 返回Internet 地址in 的本地网络地址部分。返回的值以主机字节顺序表
示。
*/
in_addr_t inet_lnaof(struct in_addr in);

/**
 * @brief 返回Internet 地址in 的网络号部分。返回的值以主机字节顺序表示。
 */
in_addr_t inet_netof(struct in_addr in);