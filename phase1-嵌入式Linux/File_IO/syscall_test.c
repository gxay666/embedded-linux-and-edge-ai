#include <stdio.h>
#include <stdlib.h>   /* exit atexit */
#include <unistd.h>   /* read write lseek close _exit */
#include <fcntl.h>    /* open 及各种 O_ 标志 */
#include <errno.h>    /* errno */
#include <string.h>   /* strlen strerror */

/* exit 演示用: atexit 注册的函数,进程退出时会被自动调用 */
void bye_func(void)
{
    printf("bye_func: atexit 注册的函数在退出时被调用\n");
}

int main()
{
    /*
    ============ 0. 系统调用 vs C 库函数 ============
    前面学的 fopen/fputs/fgetc 是 C 库函数(stdio):
    - 内部维护缓冲区,攒够一批才真正读写文件,效率高
    - 操作对象是 FILE * 指针
    本文件的 open/write/read/lseek/close 是系统调用:
    - 直接进入 Linux 内核,没有任何缓冲,调用一次内核就执行一次
    - 操作对象是 int 文件描述符(fd)
    - 嵌入式 Linux 驱动开发中和硬件打交道的接口(open/read/write/ioctl)
      用的就是这一套
    每个进程启动时系统默认打开 3 个 fd:
    (1) 0 = 标准输入 stdin   (2) 1 = 标准输出 stdout   (3) 2 = 标准错误 stderr
    */

    /*
    ============ 1. open 打开/创建文件 ============
    const char *__pathname: 文件路径
    int __flags: 打开方式,常用标志(可以用 | 组合):
    (1) O_RDONLY 只读        (2) O_WRONLY 只写
    (3) O_RDWR   读写        (4) O_CREAT 不存在则创建(需配合第 3 参数)
    (5) O_APPEND 追加写      (6) O_TRUNC 打开时清空文件
    第 3 个参数 mode: 新建文件时的权限,如 0644 = rw-r--r--
    return: 成功返回 fd(>=0) 失败返回 -1,并设置 errno
    int open (const char *__pathname, int __flags, mode_t __mode)
    */
    char *filename = "io_sys.txt";
    /* O_RDWR 读写 + O_CREAT 创建 + O_TRUNC 清空,新文件权限 0644 */
    int fd = open(filename, O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (fd == -1)
    {
        perror("open 失败");   /* perror 会自动带上 error 对应的错误描述 */
        return 1;
    }
    printf("open 成功,fd = %d\n", fd);   /* 0/1/2 已被占用,第一个文件 fd 一般是 3 */

    /*
    ============ 2. write 写数据 ============
    int __fd: 要写入的 fd(文件、stdout 都可以)
    const void *__buf: 数据缓冲区
    size_t __n: 要写入的字节数(注意不是字符串,长度必须给准确)
    return: 成功返回实际写入字节数 失败返回 -1
    ssize_t write (int __fd, const void *__buf, size_t __n)
    */
    char ch = 'a';
    ssize_t w1 = write(fd, &ch, 1);
    if (w1 != 1)
    {
        perror("write 字符失败");
        return 1;
    }
    printf("write 字符成功:%c\n", ch);

    char *str = " love letter\n";
    ssize_t w2 = write(fd, str, strlen(str));   /* 字节数用 strlen 精确计算 */
    if (w2 == -1)
    {
        perror("write 字符串失败");
        return 1;
    }
    printf("write 字符串成功:%s", str);

    /*
    ============ 3. lseek 移动读写位置 ============
    int __fd: 文件 fd
    __off_t __offset: 偏移量(可正可负)
    int __whence: 基准位置:
    (1) SEEK_SET 文件开头   (2) SEEK_CUR 当前位置   (3) SEEK_END 文件末尾
    return: 成功返回新的读写位置(从文件开头算的偏移) 失败返回 -1
    off_t lseek (int __fd, __off_t __offset, int __whence)
    */
    /* 技巧: 移到文件末尾,返回值就是文件大小 */
    off_t size = lseek(fd, 0, SEEK_END);
    if (size == -1)
    {
        perror("lseek 获取大小失败");
        return 1;
    }
    printf("lseek 获取文件大小: %ld 字节\n", size);

    /* 读写位置移回开头,准备读回整个文件 */
    if (lseek(fd, 0, SEEK_SET) == -1)
    {
        perror("lseek 移回开头失败");
        return 1;
    }

    /*
    ============ 4. read 读数据 ============
    int __fd: 要读取的 fd
    void *__buf: 接收数据的缓冲区
    size_t __nbytes: 最多读取的字节数
    return: 成功返回实际读取字节数,读到文件末尾返回 0,失败返回 -1
    ssize_t read (int __fd, void *__buf, size_t __nbytes)
    */
    char buf[128];
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    if (n == -1)
    {
        perror("read 失败");
        return 1;
    }
    buf[n] = '\0';        /* read 不会自动补 '\0',必须手动加 */
    printf("===== read 读回内容(%ld 字节) =====\n%s", n, buf);

    /*
    ============ 5. O_APPEND 追加写演示 ============
    用 O_APPEND 打开的文件,write 永远写到文件末尾,
    就算 lseek 把位置移到开头,写位置依然在末尾
    */
    int apFd = open(filename, O_WRONLY | O_APPEND);
    if (apFd == -1)
    {
        perror("open 追加模式失败");
        return 1;
    }
    char *appendStr = " appended";
    if (write(apFd, appendStr, strlen(appendStr)) == -1)
    {
        perror("write 追加失败");
        return 1;
    }
    printf("write 追加成功:%s\n", appendStr);
    close(apFd);

    /*
    ============ 6. close 关闭文件 ============
    int __fd: 要关闭的 fd
    return: 成功返回 0 失败返回 -1
    int close (int __fd)
    */
    if (close(fd) == -1)
    {
        perror("close 失败");
        return 1;
    }
    printf("文件已关闭\n");

    /*
    ============ 7. 标准描述符 0/1/2 ============
    不需要 open,0/1/2 进程一启动就存在,直接 read/write
    */
    char input[128];
    printf("请在键盘输入一行内容: ");
    ssize_t in = read(0, input, sizeof(input) - 1);   /* 0 = stdin */
    if (in == -1)
    {
        perror("read stdin 失败");
        return 1;
    }
    input[in] = '\0';
    write(1, "你输入的是: ", strlen("你输入的是: "));   /* 1 = stdout */
    write(1, input, in);

    char *errMsg = "这是一条写到 stderr 的错误信息\n";
    write(2, errMsg, strlen(errMsg));                  /* 2 = stderr */

    /*
    ============ 8. errno / perror / strerror ============
    系统调用失败时返回 -1,同时设置全局变量 errno 保存错误编号,
    每个编号对应一种错误原因,可以用 perror 或 strerror 转成文字
    */
    int badFd = open("/root/no_this_file.txt", O_RDONLY);   /* 无权限,必然失败 */
    if (badFd == -1)
    {
        printf("open 失败,errno = %d\n", errno);
        printf("strerror(errno) = %s\n", strerror(errno));
        perror("perror 输出");
    }
    else
    {
        close(badFd);
    }

    /*
    ============ 9. exit 退出进程 ============
    void exit (int __status): C 库函数,退出流程分三步:
    (1) 调用所有 atexit 注册过的函数(多个函数时后注册的先调用)
    (2) 刷新所有 stdio 缓冲区(没写满的数据也会输出/落盘)
    (3) 最后调用 _exit 系统调用,真正终止进程
    void _exit (int __status): 系统调用
    立即终止进程,不调用 atexit 函数、不刷新缓冲区
    status: 退出码,约定 0 正常 / 非 0 异常,shell 里用 echo $? 查看
    */
    atexit(bye_func);
    printf("程序即将退出");   /* 故意不加 \n,验证 exit 会刷新缓冲区 */
    exit(0);
    /* 把上面换成 _exit(0) 试试: bye_func 不会被调用,
       最后这句 printf 也因缓冲区没刷新而丢失,屏幕上什么都看不到 */
}
