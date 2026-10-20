/**
* @brief 记录内核需要存储的epoll 实例相关数据的联合体。fd 可用来存储文件描述
符。
*
*/
typedef union epoll_data
{
    void *ptr;
    int fd;
    uint32_t u32;
    uint64_t u64;
} epoll_data_t;

/**
* @brief epoll 实例维护了一个文件描述符的集合，称为感兴趣列表，这个列表中的文
件描述符会被监听，并在就绪时被加入就绪链表。感兴趣列表存储的是文件描述符和
struct epoll_event 结构体实例组成的entry。
* events: 需要监听的就绪事件，是由以下0 或更多事件类型或操作得到的：EPOLLIN、
EPOLLOUT、EPOLLRDHUP、EPOLLPRI、EPOLLERR、EPOLLHUP、EPOLLET、EPOLLONESHOT、
EPOLLWAKEUP、EPOLLEXCLUSIVE。下面的案例中我们只会用到EPOLLIN、EPOLLET
*
EPOLLIN: epoll_event 实例相关联的文件描述符可用于读操作
*
EPOLLET: 将关联的文件描述符设置为边缘触发模式
* data: 指明内核应该存储并在文件描述符就绪时返回的数据
*/
struct epoll_event
{
    uint32_t
        events;
    /* Epoll events */
    epoll_data_t data;
    /* User data variable */
};

#include <sys/epoll.h>
/**
* @brief epoll 创建一个新的epoll 实例。
*
* @param size 从Linux 内核2.6.8 版本开始（当前Ubuntu 系统版本为6.5.0）该
参数被忽略，但是必须大于0
* @return int 成功返回指向新的epoll 实例的文件描述符，失败返回-1 并设置
errno 指明错误原因
*/
int epoll_create(int size);

#include <sys/epoll.h>
/**
* @brief 如果传入的flags 参数为0，则与epoll_create 完成的工作相同。
*
* @param flags 标记以获得不同的行为，可以是EPOLL_CLOEXEC，该标记将创建的
epoll 实例的文件描述符标记为close-on-exec。
* @return int 成功返回指向新的epoll 实例的文件描述符，失败返回-1 并设置
errno 指明错误原因
*/
int epoll_create1(int flags);

#include <sys/epoll.h>
/**
* @brief epoll_ctl 提供了对fd 和event 组成的entry 执行增、删、改操作的方式。
*
* @param epfd epoll 实例的文件描述符
* @param op 对文件描述符执行的操作
*
EPOLL_CTL_ADD: 将fd 和event 组成的entry 添加到感兴趣列表
*
EPOLL_CTL_MOD: 将感兴趣列表中与fd 关联的event 替换为此处传入的event
*
EPOLL_CTL_DEL: 从感兴趣列表删除与fd 关联的entry，此时event 被忽略
* @param fd 待处理的文件描述符
* @param event fd 关联的描述信息。
* @return int 成功返回0，失败返回-1，并设置errno 以指明错误原因
*/
int epoll_ctl(int epfd, int op, int fd, struct epoll_event *event);

#include <sys/epoll.h>
/**
 * * @brief 等待epfd 指向的epoll 实例感兴趣列表中的事件发生。
*
* @param epfd epoll 实例文件描述符
* @param events 提供给内核，用于返回已就绪的文件描述符信息
* @param maxevents 可以返回的最大文件描述符数量
* @param timeout 超时时间，指明epoll_wait()在事件触发前阻塞等待的最大毫秒
数。
*
-1 表示一直等待至有事件发生，0 表示无论是否有事件发生立即返
回。
* @return int 成功返回就绪的文件描述符数量，超时时间耗尽仍没有就绪事件返回0。
失败则返回-1，并设置errno 指明错误原因
*/
int epoll_wait(int epfd, struct epoll_event *events, int maxevents, int timeout);

#include <unistd.h>
#include <fcntl.h>
/**
* @brief 对fd 指向的文件描述符执行cmd 指明的操作。
*
* @param fd 文件描述符
* @param cmd 执行的操作，很多，此处不一一列出，常用的有F_GETFL 和F_SETFL
*
F_GETFL: 返回文件的权限模式和状态标记，不需要额外的参数
*
F_SETFL: 将文件的状态标记设置为第三个参数指定的值
* @param ... cmd 需要的参数，可以没有
* @return int 如果是F_GETFL，成功则返回文件状态标记值，如果是F_SETFL 成功
返回0。失败均返回-1，同时设置errno 指明错误原因
*/
int fcntl(int fd, int cmd, ...);