#include <sys/socket.h>
#include <sys/types.h>
/**
* @brief 在通信域中创建一个未绑定的socket，并返回一个文件描述符，该描述符可
以在后续对socket 进行操作的函数调用中使用
*
* @param domain 指定要创建套接字的通信域。
*
AF_UNIX：本地通信，通常用于UNIX 系统间的进程间通信。
*
AF_LOCAL：AF_UNIX 的别名。
*
AF_INET：IPv4 互联网协议。
*
AF_AX25：业余无线电AX.25 协议。
*
AF_IPX：IPX - Novell 协议。
*
AF_APPLETALK：AppleTalk 协议。
*
AF_X25：ITU-T X.25 / ISO-8208 协议。
*
AF_INET6：IPv6 互联网协议。
*
AF_DECnet：DECnet 协议套接字。
*
AF_KEY：密钥管理协议，最初用于IPsec。
*
AF_NETLINK：内核用户接口设备。
*
AF_PACKET：低级报文段接口。
*
AF_RDS：可靠数据报套接字（RDS）协议。
*
AF_PPPOX：通用PPP 传输层，用于设置L2 隧道（L2TP 和PPPoE）。
*
AF_LLC：逻辑链路控制（IEEE 802.2 LLC）协议。
*
AF_IB：InfiniBand 本机寻址。
*
AF_MPLS：多协议标签交换。
*
AF_CAN：控制器区域网络汽车总线协议。
*
AF_TIPC：TIPC，“集群域套接字”协议。
*
AF_BLUETOOTH：蓝牙低级套接字协议。
*
AF_ALG：与内核加密API 接口。
*
AF_VSOCK：VSOCK（最初为“VMWare VSockets”）协议，用于虚拟机和宿主机
之间的通信。
*
AF_KCM：KCM（内核连接复用器）接口。
*
AF_XDP：XDP（快速数据通道）接口。
* @param type 指定要创建的socket 类型
*
SOCK_STREAM：提供序列化、可靠的、双向的、基于连接的字节流。可以支持带
外数据传输机制。
*
SOCK_DGRAM：支持数据报（无连接、不可靠的固定最大长度的消息）。
*
SOCK_SEQPACKET：为固定最大长度的数据报提供了一个序列化的、可靠的、双
向的基于连接的数据传输路径；消费者需要在每次输入系统调用中读取整个报文段。
*
SOCK_RAW：提供原始的网络协议访问。
*
SOCK_RDM：提供一个不保证顺序的可靠数据报层。
* 自Linux 2.6.27 以来，type 参数还具有第二个目的：除了指定套接字类型外，它
还可以包含任何以下值的按位OR，以修改socket() 的行为：
*
SOCK_NONBLOCK：在新文件描述符引用的打开文件描述符上设置O_NONBLOCK
文件状态标志（参见open(2)）。使用此标志可以节省调用fcntl(2) 来实现相同结果
的额外调用。
*
SOCK_CLOEXEC：在新文件描述符上设置关闭时执行（FD_CLOEXEC）标志。有关
为什么可能有用的原因，请参阅open(2) 中O_CLOEXEC 标志的描述。
* @param protocol 指定要与socket 一起使用的特定协议。指定协议为0 会导致
socket() 使用适用于所请求的socket 类型的未指定的默认协议
* @return int 文件描述符，如果失败返回-1
*/
int socket(int domain, int type, int protocol);

/**
* @brief 当使用socket(2) 创建套接字时，它存在于一个名称空间（地址族）中，但
没有为其分配地址。bind() 将由addr 指定的地址分配给文件描述符sockfd 所引用的
套接字。addrlen 指定了addr 指向的地址结构的大小（以字节为单位）。传统上，这
个操作被称为“给套接字分配一个名称”
*
* @param sockfd 套接字文件描述符
* @param addr 指定的地址。地址的长度和格式取决于socket 的地址族
* @param addrlen addr 指向的地址结构的大小（以字节为单位）。
* @return int 成功0
*
失败-1
*/
int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen);

/*
在名称绑定中使用的规则在地址族之间有所不同。请参阅第7 节中的手册条目以获取详
细信息。
对于AF_INET，请参阅ip(7)；
对于AF_INET6，请参阅ipv6(7)；
对于AF_UNIX，请参阅unix(7)；
对于AF_APPLETALK，请参阅ddp(7)；
对于AF_PACKET，请参阅packet(7)；
对于AF_X25，请参阅x25(7)；
对于AF_NETLINK，请参阅netlink(7)。
传递给addr 参数的实际结构取决于地址族。sockaddr 结构定义如下：*/
#if 0  /* 仅供阅读：struct sockaddr 已由 <sys/socket.h> 定义，重复定义会报错 */
struct sockaddr
{
    sa_family_t sa_family; // 地址家族，如AF_INET、AF_INET6、AF_UNIX 等
    char
        sa_data[14]; // 用于存储具体地址数据的数组，其布局取决于地址
};
#endif
/*
此结构的唯一目的是将addr 中传递的结构指针进行转换，以避免编译器警告。
*/

/*
IP 套接字地址被定义为IP 接口地址和一个16 位端口号的组合。基本的IP 协议不提
供端口号，它们由高层协议如udp(7) 和tcp(7) 实现。在原始套接字中，sin_port
被设置为IP 协议。
*/
#if 0  /* 仅供阅读：sockaddr_in / in_addr / socklen_t 同样由系统头文件定义（<netinet/in.h>、<sys/socket.h>），重复定义会报错 */
struct sockaddr_in
{
    sa_family_t sin_family; /* 地址族：AF_INET */
    in_port_t   sin_port;
    /* 端口号，网络字节顺序*/
    struct in_addr sin_addr;
    /* 互联网地址*/
};
/*
sin_family 总是设置为AF_INET。
sin_port 包含端口号，以网络字节顺序表示。低于1024 的端口号称为特权端口（或有
时称为：保留端口）。只有特权进程（在Linux 中：具有CAP_NET_BIND_SERVICE 用
户命名空间中的权限，控制其网络命名空间）可以绑定到这些套接字。注意，原始IPv4
协议本身没有端口的概念，它们仅由tcp(7) 和udp(7) 等高级协议实现。
sin_addr 是IP 主机地址。

互联网地址*/
/*struct in_addr 的s_addr 成员以网络字节顺序表示主机接口地址。应使用htonl(3)
        分配INADDR_ *值（例如，INADDR_LOOPBACK）或使用inet_aton(3)、inet_addr(3)、 inet_makeaddr(3) 库函数或直接使用名称解析器（参见gethostbyname(3)）进行设
置。*/
struct in_addr
{
    uint32_t    s_addr; /* 网络字节顺序中的地址*/
};


typedef __socklen_t socklen_t;
__STD_TYPE __U32_TYPE __socklen_t;
typedef unsigned int __socklen_t;
# define __STD_TYPE typedef
#define __U32_TYPE  unsigned int
#endif

/**
* @brief 将sockfd 指定的套接字标记为被动套接字，即将用于使用accept(2) 接
受传入的连接请求。
*
* @param sockfd 套接字文件描述符
* @param backlog 指定还未accpet 但是已经完成链接的队列长度
* @return int 成功0
*
失败-1
*/
int listen(int sockfd, int backlog);

/**
* @brief 从监听套接字sockfd 的待处理连接队列中提取第一个连接请求，创建一个
新的连接套接字，并返回指向该套接字的新文件描述符。新创建的套接字不处于监听状态。
原始套接字sockfd 不受此调用的影响。
*
* @param sockfd 一个使用socket(2) 创建、使用bind(2) 绑定到本地地址，并在
listen(2) 后监听连接的套接字。
* @param addr 要么是一个空指针，要么是一个指向sockaddr 结构的指针，用于返
回连接socket 的地址。
* @param addrlen 如果address 是空指针，则为一个空指针；如果address 不是
空指针，则为一个指向socklen_t 对象的指针，该对象在调用前指定提供的sockaddr
结构的长度，并在调用后指定存储地址的长度。
* @return int 返回一个新的套接字文件描述符，用于与客户端通信，如果失败返回-1，
并设置errno 来表示错误原因
*/
int accept(int sockfd, struct sockaddr *addr, socklen_t *addrlen);

/**
* @brief 由客户端调用，来与服务端建立连接。
*
* @param sockfd 客户端套接字的文件描述符
* @param addr 指向sockaddr 结构体的指针，包含目的地地址信息
* @param addrlen 指定addr 指向的结构体的大小
* @return int 成功0
*
失败-1，并设置errno 以指示错误原因
*/
int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen);

/**
* @brief 用于向另一个套接字传输消息。
*
* @param sockfd 发送套接字的文件描述符。
* @param buf 发送缓冲区，并非操作系统分配为服务端和客户端分配的缓冲区，而是
用户为了发送数据，自己维护的字节序列。const 修饰表名它是“只读”的，即send 函
数不会修改这块内存的内容。
* @param len 要发送的数据的字节长度。它决定了从buf 指向的缓冲区中将发送多少
数据。
* @param flags flags 参数是以下标志之一或多个的按位或。对于大多数应用，这个
参数被设置为0，表示不使用任何特殊行为。
*
MSG_CONFIRM 告知链路层发生了前进：您从另一端收到了成功的回复。如果链
路层没有收到此消息，它将定期重新探测邻居（例如，通过单播ARP）。仅对
SOCK_DGRAM 和SOCK_RAW sockets 有效，当前仅对IPv4 和IPv6 实现。有关详情，
请参阅arp(7)。
*
MSG_DONTROUTE 不要使用网关发送报文段，只发送到直接连接的网络中的主机。
通常仅由诊断或路由程序使用。仅为具有路由功能的协议族定义；报文段套接字不支持。
*
MSG_DONTWAIT 启用非阻塞操作；如果操作会阻塞，则返回EAGAIN 或
EWOULDBLOCK。这提供了类似于设置O_NONBLOCK 标志（通过fcntl(2) F_SETFL 操作）
的行为，但不同之处在于MSG_DONTWAIT 是一个每次调用的选项，而O_NONBLOCK 是对
打开文件描述符（参见open(2)）的设置，将影响调用进程中的所有线程以及持有引用相
同打开文件描述符的其他进程。
*
MSG_EOR 终止记录（当支持此概念时，例如SOCK_SEQPACKET 类型的套接
字）。
*
MSG_MORE 调用方有更多数据要发送。此标志与TCP sockets 一起使用，以获
得与TCP_CORK 套接字选项相同的效果（请参阅tcp(7)），不同之处在于此标志可以基
于每次调用设置。自Linux 2.6 起，此标志还适用于UDP sockets，并告知内核将使
用此标志设置的所有调用发送的数据打包到单个数据报中，仅在执行不指定此标志的调用
时才传输。（另请参阅udp(7) 中描述的UDP_CORK 套接字选项。）
*
MSG_NOSIGNAL 如果面向流的套接字的对等端关闭了连接，则不生成SIGPIPE
信号。仍会返回EPIPE 错误。这提供了类似于使用sigaction(2) 忽略SIGPIPE 的行
为，但MSG_NOSIGNAL 是每次调用的特性，而忽略SIGPIPE 设置了一个影响进程中的
所有线程的进程属性。
*
MSG_OOB 在支持此概念的套接字上发送带外数据（例如，类型为SOCK_STREAM
的套接字）；底层协议还必须支持带外数据。
* @return ssize_t 成功发送的字节数。如果出现错误，它将返回-1，并设置errno 以
指示错误的具体原因。
*/
ssize_t send(int sockfd, const void *buf, size_t len, int flags);

/**
* @brief 从套接字关联的连接中接收数据。
*
* @param sockfd 套接字文件描述符。
* @param buf 接收缓冲区，同样地，此处也并非内核维护的缓冲区。
* @param len 缓冲区长度，即buf 可以接收的最大字节数。
* @param flags flags 参数是以下标志之一或多个的按位或。对于大多数应用，这个
参数被设置为0，表示不使用任何特殊行为。
*
MSG_DONTWAIT 启用非阻塞操作；如果操作会阻塞，则调用失败
*
MSG_ERRQUEUE 此标志指定应该从套接字错误队列中接收排队的错误。
*
MSG_OOB 此标志请求接收在正常数据流中不会接收到的带外数据。
*
MSG_PEEK 此标志导致接收操作从接收队列的开头返回数据，而不从队列中删除
该数据。因此，后续的接收调用将返回相同的数据。
*
MSG_TRUNC 对于原始（AF_PACKET）、Internet 数据报、netlink 和UNIX
数据报套接字：返回报文段或数据报的实际长度，即使它比传递的缓冲区长。
*
MSG_WAITALL 此标志请求操作阻塞，直到满足完整的请求。
* @return ssize_t 返回接收到的字节数，如果连接已经正常关闭，返回值将是0。如
果出现错误，返回-1，并且errno 变量将被设置为指示错误的具体原因。
*/
ssize_t recv(int sockfd, void *buf, size_t len, int flags);

/**
* @brief 关闭套接字的一部分或全部连接
*
* @param sockfd 套接字文件描述符
* @param how 指定关闭的类型。其取值如下：
*
SHUT_RD：关闭读。之后，该套接字不再接收数据。任何当前阻塞在recv 调用
上的操作都将返回0，表示连接的另一端已经关闭。
*
SHUT_WR：关闭写。之后，试图通过该套接字发送数据将导致错误。如果使用此
选项，TCP 连接将发送一个FIN 包给连接的对端，表明此方向上的数据传输已经完成。此
时对端的recv 调用将接收到0。
*
SHUT_RDWR：关闭读写。同时关闭套接字的读取和写入部分，等同于分别调用
SHUT_RD 和SHUT_WR。之后，该套接字既不能接收数据也不能发送数据。
* @return int 成功0
*
失败-1，并设置errno 变量以指示具体的错误原因。
*/
int shutdown(int sockfd, int how);

#include <unistd.h>
/*
用于关闭一个之前通过open()、socket()等函数打开的文件描述符
int __fd: 这是一个整数值,表示要关闭的文件描述符return: 成功关闭文件描述符时,close()函数返回0
发送失败,例如试图关闭一个已经关闭的文件描述符或系统资源不
足,close()会返回-1
*/
int close(int __fd);