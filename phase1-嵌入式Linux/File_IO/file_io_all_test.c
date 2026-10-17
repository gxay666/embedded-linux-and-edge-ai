#include <stdio.h>

int main()
{
    /*
    ============ 1. fopen 打开文件 ============
    char *__restrict __filename: 字符串表示要打开文件的路径和名称
    char *__restrict __modes: 字符串表示访问模式
    (1)"r": 只读模式 文件必须存在,否则打开失败
    (2)"w": 只写模式 存在文件写入会清空文件,不存在文件则创建新文件
    (3)"a": 只追加写模式 不会覆盖原有内容 新内容写到末尾，如果文件不存在
    则创建
    (4)"r+": 读写模式 文件必须存在 写入是从头一个一个覆盖
    (5)"w+": 读写模式 可读取,写入同样会清空文件内容，不存在则创建新文件
    (6)"a+": 读写追加模式 可读取,写入从文件末尾开始，如果文件不存在则创建
    return: FILE * 结构体指针 表示一个文件 失败返回 NULL
    FILE *fopen (const char *__restrict __filename,
    const char *__restrict __modes)
    */
    char *filename = "io.txt";
    /* 这里用 "w+" 从干净状态开始: 每次运行先清空旧内容,不存在则创建 */
    FILE *ioFile = fopen(filename, "w+");
    if (ioFile == NULL)
    {
        printf("FAILED,无法打开文件 %s\n", filename);
        return 1;   /* 打开失败立即返回,绝不能拿 NULL 指针继续操作 */
    }
    printf("SUCCESS,文件 %s 打开成功\n", filename);

    /*
    ============ 2. fputc 写入一个字符 ============
    写入文件一个字符
    int __c: 写入的 char 按照 ASCII 值写入 可提前声明一个 char
    FILE *__stream: 要写入的文件,写在哪里取决于访问模式
    return: 成功返回 char 的值 失败返回 EOF
    int fputc (int __c, FILE *__stream)
    */
    char putcChar = 'a';                 /* 提前声明要写入的字符 */
    int putcR = fputc(putcChar, ioFile);
    if (putcR == EOF)
        printf("写入字符失败\n");
    else
        printf("写入字符成功:%c\n", putcChar);   /* 直接打印字符变量本身 */

    /*
    ============ 3. fputs 写入一个字符串 ============
    写入文件一个字符串
    char *__restrict __s: 需要写入的字符串
    FILE *__restrict __stream: 要写入的文件,写在哪里取决于访问模式
    return: 成功返回非负整数(glibc 固定为 1) 失败返回 EOF
    注意: 返回值只是成功标志,不是写入的字符串
    int fputs (const char *__restrict __s, FILE *__restrict __stream)
    */
    char *putsStr = " love letter\n";    /* 提前声明要写入的字符串 */
    int putsR = fputs(putsStr, ioFile);
    if (putsR == EOF)
        printf("写入字符串失败\n");
    else
        printf("写入字符串成功:%s", putsStr);   /* 直接打印字符串变量本身 */

    /*
    ============ 4. fclose 关闭文件 ============
    FILE *__stream: 需要关闭的文件
    return: 成功返回 0 失败返回 EOF(负数) 通常失败会造成系统崩溃
    int fclose (FILE *__stream)
    */
    int result = fclose(ioFile);
    if (result != 0)
    {
        printf("关闭文件失败");
        return 1;
    }
    printf("文件已关闭\n");

    /*
    ============ 5. fgetc 从文件读取一个字符 ============
    FILE *__stream: 需要读取的文件
    return: 读取的一个字节 到文件结尾或出错返回 EOF
    int fgetc (FILE *__stream)
    注意: 返回值必须用 int 接收! 如果用 char 接收,文件中出现 0xFF 字节
    时会被截断成 -1,和 EOF 无法区分,导致读取提前结束
    */
    FILE *readFile = fopen(filename, "r");
    if (readFile == NULL)
    {
        printf("FAILED,读模式打开失败\n");
        return 1;
    }
    printf("===== 文件内容(fgetc 逐个字符读) =====\n");
    int c = fgetc(readFile);
    while (c != EOF)
    {
        printf("%c", c);
        c = fgetc(readFile);
    }
    printf("\n===== 文件内容结束 =====\n");
    fclose(readFile);

    /*
    ============ 6. fgets 从文件读取一行字符串 ============
    char *__restrict __s: 存放读取内容的缓冲区
    int __n: 缓冲区大小,最多读 n-1 个字符,末尾自动补 '\0'
    FILE *__restrict __stream: 要读取的文件
    return: 成功返回 __s,读到文件末尾或出错返回 NULL
    char *fgets (char *__restrict __s, int __n, FILE *__restrict __stream)
    */
    FILE *lineFile = fopen(filename, "r");
    if (lineFile == NULL)
    {
        printf("FAILED,读模式打开失败\n");
        return 1;
    }
    char line[128];
    printf("===== 文件内容(fgets 逐行读) =====\n");
    while (fgets(line, sizeof(line), lineFile) != NULL)
    {
        printf("%s", line);
    }
    printf("===== 文件内容结束 =====\n");
    fclose(lineFile);

    /*
    ============ 7. 标准输入 stdin ============
    程序一启动,系统就帮我们打开了 3 个标准流,它们也是 FILE *,可以直接
    传给 fgets/fputs/fprintf 等所有文件函数:
    (1) stdin  标准输入  默认键盘
    (2) stdout 标准输出  默认终端屏幕
    (3) stderr 标准错误  默认终端屏幕
    */
    char input[128];
    printf("请在键盘输入一行内容,按回车结束: ");
    if (fgets(input, sizeof(input), stdin) == NULL)   /* 从 stdin 读一行 */
    {
        printf("读取标准输入失败\n");
        return 1;
    }
    printf("你输入的是: %s", input);        /* printf 默认写到 stdout */
    fputs("以上内容由 fputs 写到 stdout\n", stdout);

    /*
    ============ 8. getchar / putchar 单字符标准输入输出 ============
    int getchar (void): 从 stdin 读一个字符,返回其 ASCII 值,失败返回 EOF
    int putchar (int __c): 向 stdout 写一个字符
    注意: 上面的 fgets 已经读走了一行,getchar 会继续读下一行的第一个字符
    */
    printf("请再输入一个字符: ");
    int ch = getchar();
    if (ch == EOF)
    {
        printf("读取标准输入失败\n");
        return 1;
    }
    printf("你输入的字符是: ");
    putchar(ch);      /* 写到 stdout */
    putchar('\n');

    /*
    ============ 9. 标准错误 stderr ============
    stderr 和 stdout 平时都显示在屏幕上,区别在于:
    (1) stderr 无缓冲,立刻输出; stdout 是行缓冲(重定向到文件时变全缓冲)
    (2) 可以用重定向把它们分开:
        ./file_io_all_test > out.txt 2> err.txt
        正常输出进 out.txt,错误信息进 err.txt
    return: 成功返回写入的字符数 失败返回负数
    int fprintf (FILE *__restrict __stream,
    const char *__restrict __format, ...)
    */
    fprintf(stderr, "这是一条错误信息,写到了 stderr\n");
    fputs("这条 fputs 也写到了 stderr\n", stderr);

    return 0;
}
