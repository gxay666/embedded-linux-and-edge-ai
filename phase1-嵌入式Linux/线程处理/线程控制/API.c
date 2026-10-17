#include <pthread.h>
/**
* 创建一个新线程
*
* pthread_t *thread: 指向线程标识符的指针,线程创建成功时,用于存储新创建线程
的线程标识符
* const pthread_attr_t *attr: pthead_attr_t 结构体,这个参数可以用来设置线
程的属性,如优先级、栈大小等。如果不需要定制线程属性,可以传入 NULL,此时线程将采
用默认属性。
* void *(*start_routine)(void *): 一个指向函数的指针,它定义了新线程开始执
行时的入口点。这个函数必须接受一个 void * 类型的参数,并返回 void * 类型的结果
* void *arg: start_routine 函数的参数,可以是一个指向任意类型数据的指针
* return: int 线程创建结果
*
成功 0
*
失败 非 0
*/
int pthread_create(pthread_t *thread, const pthread_attr_t *attr, void *(*start_routine)(void *), void *arg);

/**
 * 结束关闭调用该方法的线程，并返回一个内存指针用于存放结果
 * void *retval: 要返回给其它线程的数据
 */
void pthread_exit(void *retval);

/**
* 等待指定线程结束，获取目标线程的返回值，并在目标线程结束后回收它的资源
*
* pthread_t thread: 指定线程 ID
* void **retval: 这是一个可选参数，用于接收线程结束后传递的返回值。如果非空，
pthread_join 会在成功时将线程的 exit status 复制到 *retval 所指向的内存位置。
如果线程没有显式地通过 pthread_exit 提供返回值，则该参数将被设为 NULL 或忽略
* return: int 成功 0
*
失败 1
*/
int pthread_join(pthread_t thread, void **retval);

/**
* @brief 将线程标记为 detached 状态。POSIX 线程终止后，如果没有调用
pthread_detach 或 pthread_join，其资源会继续占用内存，类似于僵尸进程的未回收
状态。默认情况下创建线程后，它处于可 join 状态，此时可以调用 pthread_join 等待
线程终止并回收资源。但是如果主线程不需要等待线程终止，可以将其标记为 detached
状态，这意味着线程终止后，其资源会自动被系统回收。
*
* @param thread 线程 ID
* @return int 成功返回 0，失败返回错误码
*/
int pthread_detach(pthread_t thread);

/**
* @brief 向目标线程发送取消请求。目标线程是否和何时响应取决于它的取消状态和类
型
* 取消状态（Cancelability State）：可以是 enabled（默认）或 disabled。如果
取消状态为禁用，则取消请求会被挂起，直至线程启用取消功能。如果取消状态为启用，
则线程的取消类型决定它何时取消。
* 取消类型（Cancelability Type）：可以是 asynchronous（异步）或 deferred
（被推迟，默认值）。
*
asynchronous：意味着线程可能在任何时候被取消（通常立即被取消，但系统
并不保证这一点）
*
deferred：被推迟意味着取消请求会被挂起，直至被取消的线程执行取消点
（cancellation point）函数时才会真正执行线程的取消操作。
*
取消点函数：是在 POSIX 线程库中专门设计用于检查和处理取消请求的函数。
当被取消的线程执行这些函数时，如果线程的取消状态是 enabled 且类型是 deferred，
则它会立即响应取消请求并终止执行。man 7 pthreads 可以看到取消点函数列表。
*
* @param thread 目标线程，即被取消的线程
* @return int 成功返回 0，失败返回非零的错误码
*
需要注意的是，取消操作和 pthread_cancel 函数的调用是异步的，这个函数
的返回值只能告诉调用者取消请求是否成功发送。当线程被成功取消后，通过
pthread_join 和线程关联将会获得 PTHREAD_CANCELED 作为返回信息，这是判断取消是
否完成的唯一方式
*/
int pthread_cancel(pthread_t thread);

/**
 * @brief 设置调用线程的取消状态
 * PTHREAD_CANCEL_ENABLE：启用取消功能
 * PTHREAD_CANCEL_DISABLE：禁用取消功能
 *
 * @param state 目标状态
 * @param oldstate 指针，用于返回历史状态
 * @return int 成功返回 0，失败返回非零错误码
 */
int pthread_setcancelstate(int state, int *oldstate);

/**
 * @brief 设置调用线程的取消类型
 * PTHREAD_CANCEL_DEFERRED：设置取消类型为推迟
 * PTHREAD_CANCEL_ASYNCHRONOUS：设置取消类型为异步
 *
 * @param type 目标类型
 * @param oldtype 指针，用于接收历史类型
 * @return int 成功返回 0，失败返回非零错误码
 */
int pthread_setcanceltype(int type, int *oldtype);