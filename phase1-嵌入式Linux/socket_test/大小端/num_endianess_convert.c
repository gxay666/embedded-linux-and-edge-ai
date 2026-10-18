/**
* @file num_endianess_convert.c
* @brief 演示 16 位整数在主机字节序与网络字节序之间的转换：
*        htons 把主机序转为网络序（host to network short），
*        ntohs 把网络序转回主机序（network to host short）。
*
* 编译运行：make num_endianess_convert
*
* 预期输出（x86 小端主机）：
*   将主机字节序的无符号整数: 0x1F 转换为网络字节序的结果为:0x1F00
*   将网络字节序的无符号整数: 0x1F00 转换为主机字节序的结果为:0x1F
*
* @note 字节序转换只改变字节排列，不改变数值语义。小端主机上 16 位值 0x001F 的
*       内存排列是 1F 00；网络序要求高字节在前（00 1F），按小端解释即 0x1F00。
*       端口号是 16 位，用 htons/ntohs；32 位 IP 地址用 htonl/ntohl。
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
    unsigned short local_num = 0x1F, network_num = 0;
    network_num = htons(local_num);
    printf("将主机字节序的无符号整数: 0x%hX 转换为网络字节序的结果为:0x%hX\n", local_num, network_num);
    local_num = ntohs(network_num);
    printf("将网络字节序的无符号整数: 0x%hX 转换为主机字节序的结果为:0x%hX\n", network_num, local_num);
    return 0;
}