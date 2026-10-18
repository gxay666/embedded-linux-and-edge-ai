/**
* @file inet_endian_convert.c
* @brief 演示 IPv4 地址在"点分十进制字符串"与"32 位网络字节序整数"之间的相互转换，
*        以及网络号/主机号的拆分与重新拼接：
*          - 字符串 -> 二进制：inet_addr、inet_aton、inet_pton
*          - 二进制 -> 字符串：inet_ntoa
*          - 拆分/拼接：inet_lnaof、inet_netof、inet_makeaddr
*
* 编译运行：make inet_endian_convert
*
* 预期输出（x86 小端主机，以 192.168.6.101 为例）：
*   192.168.6.101 的16 进制表示为0xC0 0xA8 0x6 0x65
*   inet_addr convert: 0x6506A8C0        <- 网络字节序 C0 A8 06 65 按小端解释的结果
*   inet_aton convert: 0x6506A8C0
*   inet_pton 后server_addr.sin_addr 的16 进制表示为0x6506A8C0
*   通过inet_ntoa 打印inet_pton 转化后的地址: 192.168.6.101
*   local net section: 0x65              <- inet_lnaof：主机号 101
*   netword number section: 0xC0A806     <- inet_netof：网络号 192.168.6
*   inet_makeaddr: 0x6606A8C0            <- 主机号换成 102 后重新拼接
*   通过inet_ntoa 打印inet_makeaddr 拼接后的地址192.168.6.102
*
* @note inet_addr 失败时返回 -1（0xFFFFFFFF），与合法地址 255.255.255.255 冲突，
*       故不推荐使用；新代码优先用 inet_pton（能可靠区分成功/失败，且支持 IPv6）。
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
int main(int argc, char const *argv[])
{
    // 网络地址赋值
    struct sockaddr_in server_addr;
    struct in_addr server_in_addr;
    in_addr_t server_in_addr_t;
    memset(&server_addr, 0, sizeof(server_addr));
    memset(&server_in_addr, 0, sizeof(server_in_addr));
    memset(&server_in_addr_t, 0, sizeof(server_in_addr_t));
    // 打印16 进制IP 地址作为对照
    printf("192.168.6.101 的16 进制表示为0x%X 0x%X 0x%X 0x%X\n", 192,
           168, 6, 101);
    // 不推荐使用,因为输入-1 返回的地址是一个有效地址（255.255.255.255）
    server_in_addr_t = inet_addr("192.168.6.101");
    printf("inet_addr convert: 0x%X\n", server_in_addr_t);
    inet_aton("192.168.6.101", &server_in_addr);
    printf("inet_aton convert: 0x%X\n", server_in_addr.s_addr);
    // 推荐使用
    // 字符串转sockin_addr 结构体
    inet_pton(AF_INET, "192.168.6.101", &server_addr.sin_addr);
    printf("inet_pton 后server_addr.sin_addr 的16 进制表示为0x%X\n",
           server_addr.sin_addr.s_addr);
    // 结构体转化为字符串
    printf("通过inet_ntoa 打印inet_pton 转化后的地址: %s\n",
           inet_ntoa(server_addr.sin_addr));
    // 打印本地网络地址部分
    printf("local net section: 0x%X\n",
           inet_lnaof(server_addr.sin_addr));
    // 打印网络号部分
    printf("netword number section: 0x%X\n",
           inet_netof(server_addr.sin_addr));
    // 使用本地网络地址和网络号可以拼接成in_addr
    server_addr.sin_addr =
        inet_makeaddr(inet_netof(server_addr.sin_addr), 102);
    // 以网络字节序16 进制打印拼接的地址
    printf("inet_makeaddr: 0x%X\n", server_addr.sin_addr.s_addr);
    // 打印拼接的地址
    printf("通过inet_ntoa 打印inet_makeaddr 拼接后的地址%s\n",
           inet_ntoa(server_addr.sin_addr));
    return 0;
}