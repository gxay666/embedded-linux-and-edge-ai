/*
 * ⚠ 速查笔记（不参与编译）
 * 本文件是把 pthread 接口抄下来配中文注释，用于背诵记忆。
 * 它 include 了系统 <pthread.h> 又手抄一遍 typedef/函数原型 ——
 * 系统头无防重定义 guard，任何编译标准下都会报
 * "conflicting types / unknown type name"，属预期行为，请勿 make 本文件。
 * 写可运行例程的正确姿势：include <pthread.h> 后直接调用 API，
 * 编译加 -pthread，详见同目录 *_test.c。
 */
#include <pthread.h>

typedef union
{
struct __pthread_mutex_s __data;
char __size[__SIZEOF_PTHREAD_MUTEX_T];
long int __align;
} pthread_mutex_t;

/**
* @brief 获取锁，如果此时锁被占则阻塞
*
* @param mutex 锁
* @return int 获取锁结果 0成功，失败返回错误码
*/
int pthread_mutex_lock(pthread_mutex_t *mutex);
/**
* @brief 非阻塞式获取锁，如果锁此时被占则返回 EBUSY
*
* @param mutex 锁
* @return int 获取锁结果 0成功，失败返回错误码
*/
int pthread_mutex_trylock(pthread_mutex_t *mutex);
/**
* @brief 释放锁
*
* @param mutex 锁
* @return int 释放锁结果   0成功，失败返回错误码
*/
int pthread_mutex_unlock(pthread_mutex_t *mutex);



typedef union
{
struct __pthread_rwlock_arch_t __data;
char __size[__SIZEOF_PTHREAD_RWLOCK_T];
long int __align;
} pthread_rwlock_t;

/**
* @brief 为 rwlock 指向的读写锁分配所有需要的资源，并将锁初始化为未锁定状态。
读写锁的属性由 attr 参数指定，如果 attr 为 NULL，则使用默认属性。当锁的属性为默
认时，可以通过宏 PTHREAD_RWLOCK_INITIALIZER 初始化，即
* pthread_rwlock_t rwlock = PTHREAD_RWLOCK_INITIALIZER; 效果和调用当前方
法并为 attr 传入 NULL 是一样的
*
* @param rwlock 读写锁
* @param attr 读写锁的属性
* @return int 成功则返回 0，否则返回错误码
*/
int pthread_rwlock_init(pthread_rwlock_t *restrict rwlock, const pthread_rwlockattr_t *restrict attr);

/**
* @brief 销毁 rwlock 指向的读写锁对象，并释放它使用的所有资源。当任何线程持有
锁的时候销毁锁，或尝试销毁一个未初始化的锁，结果是未定义的。
*
* @param rwlock
* @return int
*/
int pthread_rwlock_destroy(pthread_rwlock_t *rwlock);

/**
* @brief 应用一个读锁到 rwlock 指向的读写锁上，并使调用线程获得读锁。如果写线
程持有锁，调用线程无法获得读锁，它会阻塞直至获得锁。
*
* @param rwlock 读写锁
* @return int 成功返回 0，失败返回错误码
*/
int pthread_rwlock_rdlock(pthread_rwlock_t *rwlock);

/**
* @brief 应用一个写锁到 rwlock 指向的读写锁上，并使调用线程获得写锁。只要任意
线程持有读写锁，则调用线程无法获得写锁，它将阻塞直至获得写锁。
*
* @param rwlock 读写锁
* @return int 成功返回 0，失败返回错误码
*/
int pthread_rwlock_wrlock(pthread_rwlock_t *rwlock);

/**
* @brief 释放调用线程锁持有的 rwlock 指向的读写锁。
*
* @param rwlock 读写锁
* @return int 成功返回 0.失败返回错误码
*/
int pthread_rwlock_unlock(pthread_rwlock_t *rwlock);

typedef union
{
struct __pthread_cond_s __data;
char __size[__SIZEOF_PTHREAD_COND_T];
__extension__ long long int __align;
} pthread_cond_t;

/**
* @brief 调用该方法的线程必须持有 mutex 锁。调用该方法的线程会阻塞并临时释放
mutex 锁，并等待其他线程调用 pthread_cond_signal 或 pthread_cond_broadcast
唤醒。被唤醒后该线程会尝试重新获取 mutex 锁。
*
* @param cond 指向条件变量的指针。条件变量用于等待某个条件的发生。通过某一
cond 等待的线程需要通过同一 cond 的 signal 唤醒
* @param mutex 与条件变量配合使用的互斥锁的指针。在调用 pthread_cond_wait
之前，线程必须已经获得了这个互斥锁。
* @return int 成功时返回 0；失败时返回错误码，而非-1。错误码可能包括 EINVAL、
EPERM 等，具体取决于错误的性质。
*/
int pthread_cond_wait(pthread_cond_t *restrict cond, pthread_mutex_t
*restrict mutex);

/**
* @brief 同 pthread_cond_wait 相似，但是它添加了超时机制。如果在指定的
abstime 时间内条件变量没有被触发，函数将返回一个超时错误（ETIMEDOUT）。
*
* @param cond 指向条件变量的指针
* @param mutex 与条件变量配合使用的互斥锁的指针
* @param abstime 指向 timespec 结构的指针，表示等待条件变量的绝对超时时间。
timespec 结构包含秒和纳秒两部分，指定了从某一固定点（如 UNIX 纪元，1970 年 1 月
1 日）开始的时间。
* @return int 成功时返回 0；如果超时则返回 ETIMEDOUT；其他错误情况返回相应的
错误码。
*/
int pthread_cond_timedwait(pthread_cond_t *restrict cond,
pthread_mutex_t *restrict mutex, const struct timespec *restrict
abstime);

/**
* @brief 唤醒因 cond 而阻塞的线程，如果有多个线程因为 cond 阻塞，那么随机唤醒
一个。如果没有线程在等待，这个函数什么也不做。
*
* @param cond 指向条件变量的指针
* @return int 成功时返回 0；失败时返回错误码
*/
int pthread_cond_signal(pthread_cond_t *cond);

/**
* @brief 唤醒所有正在等待条件变量 cond 的线程。如果没有线程在等待，这个函数什
么也不做。
*
* @param cond 指向条件变量的指针。
* @return int 成功时返回 0；失败时返回错误码。
*/
int pthread_cond_broadcast(pthread_cond_t *cond);