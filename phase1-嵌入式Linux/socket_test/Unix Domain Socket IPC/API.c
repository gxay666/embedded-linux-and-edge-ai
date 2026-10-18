#include <sys/socket.h> /* 提供 sa_family_t 类型 */

#ifndef _SYS_SOCKET_H
/* 头文件未被解析时的兜底定义，与 glibc 中 sa_family_t 一致 */
typedef unsigned short int sa_family_t;
#endif

/*
地址格式
UNIX 域套接字地址表示为以下结构：
*/
struct sockaddr_un
{
    sa_family_t sun_family;
    /* AF_UNIX */
    char
        sun_path[108];
    /* Pathname */
};
/*
sun_family 字段始终包含AF_UNIX。在Linux 上，sun_path 的大小为108 字节；
请参见下面的注意事项。
各种系统调用（例如，bind(2)、connect(2) 和sendto(2)）将一个sockaddr_un 参
数作为输入。一些其他系统调用（例如，getsockname(2)、getpeername(2)、
recvfrom(2) 和accept(2)）返回此类型的参数。
在sockaddr_un 结构中区分三种类型的地址：
路径名：可以使用bind(2) 将UNIX 域套接字绑定到以空字符结尾的文件系统路径名。
当返回路径名套接字的地址（由上述系统调用之一返回）时，其长度为
sizeof(sa_family_t) + strlen(sun_path) + 1
未命名：未使用bind(2) 将流套接字绑定到路径名的套接字没有名称。同样，
socketpair(2) 创建的两个套接字也没有名称。返回未命名套接字的地址时，其长度为
sizeof(sa_family_t)，并且不应检查sun_path。
抽象：通过sun_path[0] 是空字节('\0') 来区分抽象套接字地址（与路径名套接字）。
此命名空间中套接字的地址由地址结构指定长度覆盖的sun_path 中的附加字节给出。
（名称中的空字节没有特殊意义。）名称与文件系统路径名无关。当返回抽象套接字的地
址时，返回的addrlen 大于sizeof(sa_family_t)（即大于2），并且套接字的名称
包含在sun_path 的前(addrlen - sizeof(sa_family_t)) 字节中。
*/

/*
绑定套接字到路径名时，应遵循以下规则以实现最大的可移植性和编码便利性：
sun_path 中的路径名应以空字符结尾。
路径名的长度，包括终止的空字节，不应超过sun_path 的大小。
描述封装sockaddr_un 结构的addrlen 参数应指定为sizeof(struct
sockaddr_un)。
在Linux 实现中，路径名套接字遵循它们所在目录的权限。如果进程在创建套接字的目
录中没有写和搜索（执行）权限，则创建新套接字将失败。
在Linux 上，连接到流套接字对象需要对该套接字具有写权限；同样，向数据报套接字
发送数据报也需要对该套接字具有写权限。POSIX 对套接字文件的权限效果没有做出任何
声明，在某些系统上（例如，旧版BSD），套接字权限会被忽略。可移植的程序不应依赖
此功能来进行安全性保障。
路径名套接字的所有者、组和权限可以更改（使用chown(2) 和chmod(2)）。
*/