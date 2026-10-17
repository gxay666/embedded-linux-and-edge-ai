#include <semaphore.h>
/**
* @brief 在 sem 指向的地址初始化一个无名信号量。
*
* @param sem 信号量地址
* @param pshared 指明信号量是线程间共享还是进程间共享的
* 0: 信号量是线程间共享的，应该被置于所有线程均可见的地址（如，全局变量或在堆
中动态分配的变量）
* 非 0: 信号量是进程间共享的，应该被置于共享内存区域，任何进程只要能访问共享内
存区域，即可操作进程间共享的信号量
* @param value 信号量的初始值
* @return int 成功返回 0，失败返回-1，同时 errno 被设置以记录错误信息
*/
int sem_init(sem_t *sem, int pshared, unsigned int value);

/**
 * @brief 销毁 sem 指向的无名信号量
 *
 * @param sem 无名信号量
 * @return int 成功返回 0，失败返回-1，并设置 errno 指示错误原因
 */
int sem_destroy(sem_t *sem);

/**
* @brief 将 sem 指向的信号量加一，如果信号量从 0 变为 1，且其他进程或线程因信号
量而阻塞，则阻塞的进程或线程会被唤醒并获取信号量，然后继续执行。POSIX 标准并未
明确定义唤醒策略，具体唤醒的是哪个进程或线程取决于操作系统的调度策略。
*
* @param sem 信号量指针
* @return int 成功返回 0，失败则信号量的值未被修改，返回-1，并设置 errno 以指
明错误原因
*/
int sem_post(sem_t *sem);

/**
* @brief 将 sem 指向的信号量减一。如果信号量的值大于 0，函数可以执行减一操作，
然后立即返回，调用线程继续执行。如果当前信号量的值是 0，则调用阻塞直至信号量的
值大于 0，或信号处理函数打断当前调用。
*
* @param sem 信号量指针
* @return int 成功返回 0，失败则信号量的值保持不变，返回-1，并设置 errno 以指
明错误原因
*/
int sem_wait(sem_t *sem);

#include <time.h>
/**
* @brief 返回以秒为单位的 UNIX 时间戳
*
* @param tloc 记录时间的指针，如果不为 NULL，则当前的 UNIX 秒级时间戳也会存在
tloc 指向的位置，否则不会存储。
* @return time_t 成功则返回以秒为单位的 UNIX 时间戳，失败则返回(time_t)-1
*/
time_t time(time_t *tloc);

#include <stdlib.h>
/**
* @brief 返回一个 0-RAND_MAX 之间的伪随机数。当前机器环境下，RAND_MAX 为
int 类型的最大值
*
* @return int 伪随机数
*/
int rand(void);

/**
* @brief 将 seed 设置为 rand()生成随机数时使用的随机种子，如果没有设置随机种
子，rand()会自动将 1 作为随机种子
*
* @param seed 随机种子
*/
void srand(unsigned int seed);

#include <fcntl.h>
#include <sys/stat.h>
// #include <semaphore.h>

/* For O_* constants */
/* For mode constants */
/**
* @brief 创建或打开一个已存在的 POSIX 有名信号量。
*
* @param name 信号量的名称
* @param oflag 标记位，控制调用函数的行为。是一个或多个值或操作的结果。常用
的是 O_CREAT。
* O_CREAT: 如果信号量不存在则创建，指定了这个标记，必须提供 mode 和 value
* @param mode 有名信号量在临时文件系统中对应文件的权限。需要注意的是，应确保
每个需要访问当前有名信号量的进程都可以获得读写权限。
* @param value 信号量的初始值
* @return sem_t* 成功则返回创建的有名信号量的地址，失败则返回 SEM_FAILED，
同时设置 errno 以指出错误原因
*/
sem_t *sem_open(const char *name, int oflag, mode_t mode, unsigned int value);

/**
 * @brief 见四个参数的 sem_open()
 *
 * @param name 同上
 * @param oflag 同上
 * @return sem_t* 同上
 */
// sem_t *sem_open(const char *name, int oflag);

/**
* @brief 关闭对于 sem 指向的有名信号量的引用，每个打开了有名信号量的进程在结
束时都应该关闭引用
*
* @param sem 有名信号量指针
* @return int 成功返回 0，失败返回-1，并设置 errno 以指明错误原因
*/
int sem_close(sem_t *sem);

/**
* @brief 移除内存中的有名信号量对象，/dev/shm 下的有名信号量文件会被清除。当
没有任何进程引用该对象时才会执行清除操作。只应该执行一次。
*
* @param name 有名信号量的名称
* @return int 成功返回 0，失败返回-1，并设置 errno 以指明错误原因
*/
int sem_unlink(const char *name);

#include <glib.h>
/**
* @brief 创建新的线程池
*
* @param func 池中线程执行的函数
* @param user_data 传递给 func 的数据，可以为 NULL，这里的 user_data 最终会
被存储在 GThreadPool 结构体的 user_data 属性中
* @param max_threads 线程池容量，即当前线程池中可以同时运行的线程数。-1 表示
没有限制
* @param exclusive 独占标记位。决定当前的线程池独占所有的线程还是与其它线程
池共享这些线程。取值可以是 TRUE 或 FALSE
* TRUE：立即启动数量为 max_threads 的线程，且启动的线程只能被当前线程池使用
* FALSE：只有在需要时，即需要执行任务时才创建线程，且线程可以被多个非独享资
源的线程池共用
* @param error 用于报告错误信息，可以是 NULL，表示忽略错误
* @return GThreadPool* 线程池实例指针。无论是否发生错误，都会返回有效的线程
池
*/
GThreadPool *g_thread_pool_new(
    GFunc func,
    gpointer user_data,
    gint max_threads,
    gboolean exclusive,
    GError **error);

/**
* @brief 向 pool 指向的线程池实例添加数据，这一行为实际上会向任务队列添加新的
任务。当存在可用线程时任务立即执行，否则任务数据会一直待在队列中，直至腾出可用
线程执行任务
*
* @param pool 指向线程池实例的指针
* @param data 传递给每个任务的独享数据
* @param error 错误信息
* @return gboolean 成功返回 TRUE，失败返回 FALSE
*/
gboolean g_thread_pool_push(
    GThreadPool *pool,
    gpointer data,
    GError **error);

/**
* @brief 释放为 pool 指向的线程池分配的所有资源
*
* @param pool 线程池指针
* @param immediate 是否立即释放线程池
* TRUE：立即释放所有资源，未处理的数据不被处理
* FALSE：在最后一个任务执行完毕之前，线程池不会被释放
* 需要注意的是：执行任务时，线程池的任何一个线程都不会被打断。无论这个参数是
何取值，都可以保证至少线程池释放前正在运行的线程可以完成它们的任务。
* @param wait_ 当前函数是否阻塞等待所有任务完成
* TRUE：所有需要处理的任务执行完毕当前函数才会返回
* FALSE：当前函数立即返回
*/
void g_thread_pool_free(
    GThreadPool *pool,
    gboolean immediate,
    gboolean wait_);

/**
* @brief 记录已发生的错误信息
* domain: 表示错误的域（或命名空间）。GQuark 是一个无符号整数，用于唯一标识
一个字符串。它通常用来区分不同的错误类别，例如文件操作错误、网络错误等。
* code: 表示错误的代码。这是一个整型值，用于具体描述错误。每个域中的错误代码
应该是唯一的，并且通常有一组预定义的错误代码。
* gchar: 表示错误消息。gchar 是 char 的别名，用于在 GLib 中统一字符类型。
message 是一个字符串指针，包含了详细的错误描述信息。
*/
struct GError
{
    GQuark domain;
    gint code;
    gchar *message;
};

/**
* @brief 线程池对象
* func：线程池中执行的任务
* user_data：线程池中共享的用户数据指针，会在每个任务函数调用时传递给任务函
数。
* exclusive：标记当前线程池是否独占线程
*/
struct GThreadPool
{
    GFunc func;
    gpointer user_data;
    gboolean exclusive;
};