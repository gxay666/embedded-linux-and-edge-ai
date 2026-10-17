#include <sys/mman.h>
/**
* const char *name: 这是共享内存对象的名称，直接写一个文件名称，本身会保存在
/dev/shm 。名称必须是唯一的，以便不同进程可以定位同一个共享内存段。
* 命名规则：必须是以正斜杠/开头，以\0 结尾的字符串，中间可以包含若干字符，但
不能有正斜杠
* int oflag: 打开模式 二进制可拼接
*
(1) O_CREAT：如果不存在则创建新的共享内存对象
*
(2) O_EXCL：当与 O_CREAT 一起使用时，如果共享内存对象已经存在，则返
回错误（避免覆盖现有对象）
*
(3) O_RDONLY：以只读方式打开
*
(4) O_RDWR：以读写方式打开
*
(5) O_TRUNC 用于截断现有对象至 0 长度（只有在打开模式中包含 O_RDWR 时
才有效）。
* mode_t mode: 当创建新共享内存对象时使用的权限位，类似于文件的权限模式,一般
0644 即可
* return: 成功执行,它将返回一个新的描述符;发生错误,返回值为 -1
*/
int shm_open(const char *name, int oflag, mode_t mode);

/**
*
* 删除一个先前由 shm_open() 创建的命名共享内存对象。尽管这个函数被称为
“unlink”，但它并没有真正删除共享内存段本身，而是移除了与共享内存对象关联的名称，
使得通过该名称无法再打开共享内存。当所有已打开该共享内存段的进程关闭它们的描述
符后，系统才会真正释放共享内存资源
*
* char *name: 要删除的共享内存对象名称
* return: 成功返回 0 失败返回-1
*/
int shm_unlink(const char *name);

#include <unistd.h>
#include <sys/types.h>
/**
* 将指定文件扩展或截取到指定大小
*
* char *path: 文件名 指定存在的文件即可 不需要打开
* off_t length: 指定长度 单位字节
* return: int 成功 0
*
失败 -1
*/
int truncate(const char *path, off_t length);

/**
*
将指定文件描述符扩展或截取到指定大小
*
* int fd: 文件描述符 需要打开并且有写权限
* off_t length: 指定长度 单位字节
* return: int 成功 0
*
失败 -1
*/
int ftruncate(int fd, off_t length);

/**
* 将文件映射到内存区域,进程可以直接对内存区域进行读写操作,就像操作普通内存一
样,但实际上是对文件或设备进行读写,从而实现高效的 I/O 操作
*
* void *addr: 指向期望映射的内存起始地址的指针,通常设为 NULL,让系统选择合适
的地址
* size_t length: 要映射的内存区域的长度,以字节为单位
* int prot: 内存映射区域的保护标志,可以是以下标志的组合
*
(1) PROT_READ: 允许读取映射区域
*
(2) PROT_WRITE: 允许写入映射区域
*
(3) PROT_EXEC: 允许执行映射区域
*
(4) PROT_NONE: 页面不可访问
* int flags：映射选项标志
*
(1) MAP_SHARED: 映射区域是共享的,对映射区域的修改会影响文件和其
他映射到同一区域的进程(一般使用共享)
*
(2) MAP_PRIVATE: 映射区域是私有的,对映射区域的修改不会影响原始文
件,对文件的修改会被暂时保存在一个私有副本中
*
(3) MAP_ANONYMOUS: 创建一个匿名映射,不与任何文件关联
*
(4) MAP_FIXED: 强制映射到指定的地址,如果不允许映射,将返回错误
* int fd: 文件描述符,用于指定要映射的文件或设备,如果是匿名映射,则传入无效的
文件描述符（例如-1）
* off_t offset: 从文件开头的偏移量,映射开始的位置
* return void*: (1) 成功时,返回映射区域的起始地址,可以像操作普通内存那样使
用这个地址进行读写
*
(2) 如果出错,返回 (void *) -1,并且设置 errno 变量来表示错
误原因
*/
void *mmap(void *addr, size_t length, int prot, int flags,int fd, off_t offset);

/**
* 用于取消之前通过 mmap() 函数建立的内存映射关系
*
* void *addr: 这是指向之前通过 mmap() 映射的内存区域的起始地址的指针,这个地
址必须是有效的,并且必须是 mmap() 返回的有效映射地址
* size_t length: 这是要解除映射的内存区域的大小(以字节为单位),它必须与之前通
过 mmap() 映射的大小一致
* return: int 成功 0
*
失败 -1
*/
int munmap(void *addr, size_t length);