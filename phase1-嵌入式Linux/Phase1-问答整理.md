# Phase1 嵌入式Linux —— 提问与解答整理

> 记录学习过程中的提问与解答要点，配合 [File_IO/](File_IO/) 和 [进程处理/](进程处理/) 目录下的例程代码使用。

## 一、构建与 Makefile

### Q1 make 报错：没有规则可制作目标 "open_test.c"

**问题**：运行 `make -f makefile fopen_test` 报错，源文件明明存在。

**解答**：make 只在 **makefile 所在目录**查找依赖文件。当时的 `open_test.c` 放在父目录，所以找不到 —— 把源文件移到与 makefile 同级即可。

**延伸**：
- 目标名与源文件名建议一致（如 `fopen_test: fopen_test.c`），便于维护
- 配方里的 `-rm ./$@` 每次运行后删除可执行文件 → 每次 `make` 都重新编译运行，适合练习"改代码→看效果"
- makefile 命令前的 `-` 前缀表示该行失败也继续执行

## 二、标准 C 文件 IO（stdio）

### Q2 fputc 想让程序显示写入的字符，而不是返回值

**解答**：`fputc` 成功时返回的就是**被写入的字符本身**（ASCII 值 97），用 `%c` 打印出来就是 `a`，并不存在"返回 1"。但更清晰的写法是先声明 char 变量、打印变量本身：

```c
char putcChar = 'a';
int putcR = fputc(putcChar, ioFile);
if (putcR == EOF)
    printf("写入字符失败\n");
else
    printf("写入字符成功:%c\n", putcChar);   /* 打印变量本身 */
```

### Q3 fputs 的返回值为什么是 1？

**解答**：`fputs` 与 `fputc` 不同，C 标准只规定它成功返回**非负整数**，glibc 固定返回 1。返回值只当成功标志，不是写入的字符串。要显示内容就打印字符串变量本身。

| 函数 | 成功返回值 | 用法 |
|---|---|---|
| `fputc` | 写入的字符本身（如 97） | 返回值可当字符用 |
| `fputs` | 非负整数（glibc 恒为 1） | 只与 `EOF` 比较判断成败 |

### Q4 把文件操作函数整合到一个 c 文件 + 标准输入输出错误

见 [File_IO/file_io_all_test.c](File_IO/file_io_all_test.c)，9 个部分：`fopen`("w+") / `fputc` / `fputs` / `fclose` / `fgetc` / `fgets` / `stdin` / `getchar`+`putchar` / `stderr`。

**带出的两个改进**：
1. `fgetc` 返回值必须用 **int** 接收：用 char 接收时，文件中的 `0xFF` 字节会被截断成 -1，与 `EOF` 无法区分，读取提前结束（经典 bug）
2. `fopen` 失败必须 `return` 或跳过后续操作，不能拿 NULL 的 `FILE *` 继续调用

**现场观察到的缓冲现象**：输出被重定向时 stdout 变全缓冲、stderr 始终无缓冲，所以 stderr 的信息会"插队"显示在最前面。可实验：`./a.out > out.txt 2> err.txt`。

### Q15 fprintf 是什么？错误输出为什么用 stderr 而不用 printf？

见 [IPC/匿名管道pipe/unnamed_pipe_test.c](IPC/匿名管道pipe/unnamed_pipe_test.c) 第 28 行。

**解答**：`fprintf` 是**带文件流参数的格式化输出函数**——输出目标由第一个参数指定，比 `printf` 更通用。

```c
int fprintf(FILE *stream, const char *format, ...);
// 返回：成功 = 写入的字符数；失败 = 负值（EOF）
```

**与 printf / sprintf / perror 的关系**：

| 函数 | 输出到哪里 | 特点 |
|---|---|---|
| `printf` | stdout | 本质就是 `fprintf(stdout, ...)` |
| `fprintf(stderr, ...)` | stderr | 第一个参数指定任意流，最通用 |
| `sprintf` | char 缓冲区 | 只进内存不进流（管道例程第 47 行用它组字符串） |
| `perror("xxx")` | stderr | 自动加"xxx: 错误描述"前缀，配 `errno` 用 |

**错误信息用 stderr 而不是 printf 的三个原因**：
1. 语义分离：stdout 给正常结果、stderr 给错误诊断，Shell 可单独重定向 `2> err.txt`
2. 缓冲不同：stdout 重定向后变全缓冲（攒满才刷），stderr **永远无缓冲**、错误立刻可见（呼应 Q4 现场观察的"插队"现象）
3. 管道场景最要命：stdout 是正常数据流，错误混进去父进程会 `read` 到脏数据——**错误永远走 stderr**

**例程写法解读**：`fprintf(stderr, "%s:请填写需要传递的信息\n", argv[0])` —— `%s:` 先打印程序名加冒号，是 UNIX 错误信息惯例（日志里能定位是哪个程序报错）；错误路径马上 `exit`，所以不检查返回值。

### Q16 sprintf 是什么？管道例程里为什么要先用它再 write？

见 [IPC/匿名管道pipe/unnamed_pipe_test.c](IPC/匿名管道pipe/unnamed_pipe_test.c) 第 47-48 行。

**解答**：`sprintf` 是**把格式化结果写进内存缓冲区**的函数，与 `printf`/`fprintf` 同族：

```c
int sprintf(char *str, const char *format, ...);
// str：目标 char 缓冲区
// 返回：成功 = 写入的字符数（不含结尾 '\0'）；失败 = 负值
```

| 函数 | 输出到哪里 | 场景 |
|---|---|---|
| `printf` | stdout | 直接打印到终端 |
| `fprintf` | 任意流（fopen 的 FILE*） | 写到文件/其他流 |
| `sprintf` | char 缓冲区 | 先进内存，后续再处理 |

**例程里为什么两步走**：下一行是 `write(STDOUT_FILENO, str, sizeof(str))`——`write` 是系统调用，只接受"缓冲区指针 + 长度"、不会格式化。所以先用 `sprintf` 把 `"新学员%d 收到邀请\n"` 组装进缓冲区，再交给 `write` 裸传输。这是**库函数（格式化）与系统调用（裸字节传输）分工**的典型示例。

**隐藏的坑**：`write(..., str, sizeof(str))` 的 `sizeof(str)` = 100，write **不会在 `'\0'` 处停**，整个 100 字节（含约 80 个空字节）全被写出去；终端显示正常但接收方 `read` 会读到空字节。应改为 `write(STDOUT_FILENO, str, strlen(str))` 或用 `sprintf` 的返回值。例程里这只是子进程汇报输出、不是管道数据，所以功能未受影响。

**更安全写法**：`snprintf(str, sizeof(str), ...)` 带长度上限、绝不越界，返回"本应写入的字符数"，若 ≥ size 说明被截断。`sprintf` 是缓冲区溢出漏洞的经典来源（C11 已把它列进"非安全函数"）。

**常见用途**：C 没有 `itoa`，整数转字符串用 `sprintf(buf, "%d", num)`；组装带变量的字符串比多次 `strcpy`/`strcat` 直观。

## 三、系统调用

### Q5 常见系统调用的例程

见 [File_IO/syscall_test.c](File_IO/syscall_test.c)，覆盖 `open` / `write` / `lseek` / `read` / `close` + 标准描述符 0/1/2 + `errno` 错误处理。

**stdio 与系统调用核心区别**：

| | stdio（fopen/fputs…） | 系统调用（open/write…） |
|---|---|---|
| 操作对象 | `FILE *` 指针 | `int` fd |
| 缓冲 | 用户态缓冲，攒批再写 | 无缓冲，每次调用进内核 |
| 补 `'\0'` | `fgets` 自动 | `read` 必须手动 |
| 驱动开发 | 少用 | open/read/write/ioctl 就是驱动接口 |

- 第一个文件 fd 一般是 3（0/1/2 被标准流占用）
- `lseek(fd, 0, SEEK_END)` 的返回值 = 文件大小
- `O_APPEND`：write 永远写到末尾，即使 `lseek` 移了位置
- `open` 第 3 参数 `0644` = rw-r--r--（受 umask 影响）

### Q6 添上 exit

**解答**：`exit` 是 C 库函数，退出流程三步：
1. 调用所有 `atexit` 注册的函数（多个时后注册先调用）
2. 刷新所有 stdio 缓冲区（没写满的数据也会输出/落盘）
3. 调用 `_exit` 系统调用，真正终止进程

`_exit` 是系统调用：立即终止，不调用 atexit 函数、不刷新缓冲区。

**实验**：把 `exit(0)` 换成 `_exit(0)` —— atexit 函数不被调用、缓冲区里没刷的 printf 丢失；但 `write` 写入的数据不受影响（无缓冲，早就进内核了）。**经典 bug**：日志用 printf 不加 `\n`，程序崩溃或 `_exit` 退出时最后一条日志凭空消失。

**退出码**：`exit(0)` 正常 / 非 0 异常，shell 里 `echo $?` 查看。注意 make 配方最后执行的是 `rm`，`$?` 会被覆盖，要看退出码需手动编译运行。

## 四、进程

### Q7 父进程和子进程是并行的吗？

**解答**：分两层：
- **逻辑上并发**：fork 后父子是独立进程，由内核调度器统一调度，宏观同时推进，但**先后顺序不确定**（每次运行可能不同）
- **物理上**：多核可能真并行（4 核实验：三次运行三种交错模式）；单核是时间片轮转，外观同样是交错

**结论**：并发是确定的，顺序是不确定的 —— 依赖先后顺序的逻辑必须自己保证（`sleep` 只是临时手段，正规手段是 `wait()` / 信号量）。进程 fork 是"复制"（独立地址空间，靠 fd/管道通信），线程是"共享"（共享地址空间，要加锁）。

### Q8 写入数据后会自动释放文件描述符吗？

**解答**：不会。三点澄清：
1. `write` 之后 fd 仍然有效；唯一"自动释放"是**进程退出**时内核回收该进程所有 fd，与"写入"动作无关
2. fd 是**进程私有**的，进程 A 不关 fd 完全不影响进程 B `open` 同一个文件 —— 不存在"等释放才能用"（`flock` 文件锁是显式加锁，另说）
3. 用完就关的意义是防 **fd 泄漏**：嵌入式设备 fd 上限往往只有 1024，长期 open 不 close 会耗尽，之后打不开任何文件/socket，程序崩溃

**fork 的 fd 共享**：fork 后父子各持一份 fd（底层文件引用计数 +1），各自 `close` 互不影响，引用计数归零文件才真正关闭。

### Q9 execve 是怎么工作的？（"一楼→二楼"跳转）

见 [进程处理/execve/execve_test.c](进程处理/execve/execve_test.c) 与 [进程处理/execve/erlou.c](进程处理/execve/erlou.c)。

- 三个参数：`path` 要执行程序的**完整路径**；`argv[]` = 命令 + 参数 + 最后一个 `NULL`；`envp[]` = `key=value` 格式 + 最后一个 `NULL`（可传 NULL）
- **成功就回不来了**：进程映像（代码/数据/堆栈）被整体替换，`execve` 之后的代码全部作废；失败才返回 -1
- **PID 不变**：execve 不创建新进程，只是"换壳"，一楼和二楼的 `getpid()` 是同一个数字 —— 这是区分 exec 与 fork 的关键
- `argv[0]` 必须是程序路径（同 path），参数从 `argv[1]` 开始，新程序用 `argc` 判断参数够不够
- **经典坑：exec 不刷新 stdio 缓冲区**。终端运行（行缓冲）printf 带 `\n` 立即输出，看不出来；输出被重定向/管道（全缓冲）时，execve 前的 printf 还躺在缓冲区里，进程映像被换掉时缓冲区一起被丢弃 → 跳转前必须 `fflush(stdout)`

### Q9 补充：execve 里的 args 和 envs 是什么？

两者都是 `char *[]` 字符串指针数组，对应 execve 的第 2、3 个参数：

- **args = 命令行参数数组** → 新程序 `main(int argc, char *argv[])` 收到的内容：`args[0]` = 程序路径（必须和 path 一致，argv[0] 约定是程序名）、`args[1]` 起是参数、最后 `NULL`。例：erlou 里 `argc == 2`、`argv[1] == "banzhang"`
- **envs = 环境变量数组** → 固定 `key=value` 格式、最后 `NULL`。例：`"PATH=/usr/local/sbin:..."`

**三个参数的分工**：path 给内核找文件用；args 给新程序的 `main` 用；envs 给新程序的环境表用。

**两个易混点**：
1. **环境变量是整体替换不是追加**：传了 envs，新程序环境里只有 envs 里的条目，原 shell 导出的变量全丢；传 `NULL` 则原样继承父进程环境，更常用
2. path 写错 → execve 返回 -1（"你没机会上二楼"）；args 参数写少 → 程序照样能跑，由新程序自己用 `argc` 判断拒绝

### Q10 fork 后的 pid 是判断了两次吗？

见 [进程处理/fork_fd_test.c](进程处理/fork_fd_test.c)。

**是，两次独立的 if-else**，不是同一条判断的两个分支：

| 次数 | 位置 | 作用 |
|---|---|---|
| 第一次 | `if (pid < 0) / else if (pid == 0) / else` | 分工：子进程写子进程的数据，父进程 `sleep(1)` 让子先写再写父的数据 |
| 第二次 | `if (pid == 0) / else` | 汇报：分别打印"子/父进程写入完毕" |

拆成两次的教学目的：`write` / `close` 在两次判断之后是**公共代码**（父子都要执行），如果一条 if-else 里把写入+汇报都做完，公共代码就得复制两份，"fork 后父子共享执行流"就演示不出来了。`pid` 变量从未被修改，判断结果不同是因为父子各持一份副本（写时拷贝 COW）。

### Q11 fork 的返回值到底等于多少？

**fork 一次调用返回两次**，数值取决于站在哪个进程：

| 进程 | 手里的 pid | 含义 |
|---|---|---|
| 父进程 | 具体正数（如 8888） | 内核给子进程分配的 PID |
| 子进程 | 0 | "我是子进程"的标志 |

- 具体数字由内核每次现分配，所以代码只能判断 `pid == 0`（子）/ `pid > 0`（父），`pid < 0` 是 fork 失败（只有父进程存在）
- 父进程手里的数字 == 子进程的 `getpid()`：进程身份只有一个，只是"谁知道它"不同（呼应 Q9 execve 的 PID 不变）
- 想看真实值：fork 后 `printf("pid = %d, getpid = %d\n", pid, getpid())`，父子各打一行

### Q11 补充：一个变量怎么能有两个值？

**不是"一个变量两个值"，而是 fork 后内存里出现了两个 pid 变量，各有一个值**。代码只写了一行 `pid = fork()`，但这一行执行时 fork **中途分身**了：先创建子进程（复制父进程内存），然后两个进程**各自从 fork 返回**（不是各执行一次 fork！）。

```
        父进程栈                    子进程栈(复制来的)
        ┌───────────┐              ┌───────────┐
        │ pid = 12345│              │ pid = 0   │
        └───────────┘              └───────────┘
        (fork 返回值)               (fork 返回值)
```

从**每个进程的视角**看，pid 都只有一个值，只是两份副本的内容不同；之后各自独立，改自己那份不影响对方（写时拷贝 COW 只是实现细节）。

**类比**：复印机复印"成绩单"，复印过程中把原件和复印件分别改成"我是父亲，儿子学号 12345" / "我是儿子，学号 12345"——复印完成后是两份独立文档，各自只有一个内容。

**必须记住的两条**：
1. fork **一次调用，返回两次**——与普通函数（返回一次）的本质区别
2. 父进程拿子进程 PID / 子进程拿 0（同 Q11 表格）

### Q12 fflush 是干吗的？

见 [进程处理/execve/execve_test.c](进程处理/execve/execve_test.c) 第 35 行。

- **作用**：把 stdio 缓冲区里攒着的数据强制写出去（flush 冲刷）
- **背景**：stdio 带缓冲，终端 = 行缓冲（碰到 `\n` 就刷）；管道/重定向到文件 = 全缓冲（攒满 4KB/8KB 才刷），所以重定向运行"看不到输出"就是数据还在缓冲区
- **在 execve 前的意义**：exec **不刷新** stdio 缓冲区，全缓冲时 execve 前的 printf 还在缓冲区里，execve 换掉进程映像时内容一起被丢弃 → 跳转前必须 `fflush(stdout)`
- **时间线记忆**：`printf`(进缓冲区) → `fflush`(强制写) → `exit`(会刷新缓冲区) → `_exit`(不刷，丢) → `execve`(不刷，丢) → `fork`(复制！缓冲区也复制一份，父子各刷一次 = 打印两遍)

### Q13 execve 最终传入 erlou 的参数是什么？

见 [进程处理/execve/fork_execve_test.c](进程处理/execve/fork_execve_test.c)。

- **设计意图**：`args[] = {erlou路径, "ergou", NULL}` → erlou 的 `argc == 2`、`argv[0]` = 程序路径（不算参数）、`argv[1]` = `"ergou"`（唯一真参数）→ 打印"我是ergou"
- **参数个数记忆锚点** = args 数组 NULL 前元素数 - 1（去掉 argv[0]）
- **当前代码实际**：`execve(argv[0], ...)` 的 argv[0] 是 fork_execve_test 自己 → 子进程 exec 的是**自己**，erlou 根本没被执行，`"ergou"` 到不了 erlou（老师代码遗留 bug，应改为 `execve(args[0], args, envs)`）

### Q14 envs 起什么作用？

- **作用**：给被 exec 的新程序准备一份**全新的环境变量表**——整体替换，新程序 `getenv("PATH")` 拿到 envs 里的值，`getenv("HOME")` 是 NULL
- **用不用取决于程序自己**：erlou 只碰 `argc/argv`、不碰环境 → envs 表面"没作用"；程序调 `getenv()`/访问 `environ` 才会看到（三者分工：args 给 main 显式接收，envs 等程序自己来取）
- **传参方式对比**：传 NULL = 原样继承父进程环境（常用）；传空表 `{NULL}` = 新程序什么都查不到；传表 = 只保留给定的条目（详见 Q9 补充）
- **验证方法**：erlou.c 加一行 `printf("%s\n", getenv("PATH"))` —— 上二楼的子进程打印 envs 里的 PATH，留在一楼的父进程打印 shell 给的完整 PATH
- **真实用途**：环境隔离——嵌入式/服务程序 exec 子进程前只给 `LD_LIBRARY_PATH`、不给 `LD_PRELOAD` 等危险变量，防恶意库注入

## 五、任务中带出的其他知识点

### fork + stdio 缓冲的坑
fork 之前 printf 的数据还在缓冲区里，父子各复制一份 → 退出时各刷一次，打印两遍。在终端直接运行（行缓冲，`\n` 先刷新）不会出现；输出被重定向（全缓冲）时必现。

### 孤儿进程与 subreaper
父进程先退出，子进程变成孤儿，通常被 1 号进程（systemd/init）收养，`getppid()` 返回 1；但若环境中存在 subreaper（如容器/监管进程），会被最近的 subreaper 收养，PPID 是它的 PID。父进程用 `wait()` 等子进程结束可避免孤儿。

### 常用头文件用途（进程编程）

| 头文件 | 用途 |
|---|---|
| `sys/stat.h` | `mode_t` 类型及 `0644` 等权限宏 |
| `sys/types.h` | `pid_t` 等类型 |
| `stdio.h` | `printf` / `perror` |
| `stdlib.h` | `exit` / `EXIT_FAILURE` |
| `unistd.h` | `fork` / `sleep` / `write` / `close` 等系统调用 |
| `fcntl.h` | `open` 及各种 `O_` 标志 |
| `string.h` | `strcpy` / `strlen` |

## 六、IPC（匿名管道）

### Q17 匿名管道例程的整体逻辑是什么？

见 [IPC/匿名管道pipe/unnamed_pipe_test.c](IPC/匿名管道pipe/unnamed_pipe_test.c)。"老学员（父进程）通过管道给新学员（子进程）发邀请"，核心流程：**pipe 建管道 → fork 分工 → 一端写一端读 → 关写端触发 EOF**。

**流程图**：

```
pipe(pipefd)  内核创建管道缓冲区
┌────────────────────────────────┐
│  pipefd[0]=读端 ◄─数据单向─ 写端=pipefd[1] │
└────────────────────────────────┘
fork() 一次调用返回两次
  ┌─────────┴─────────┐
 父(老学员)           子(新学员)
 close(pipefd[0])    close(pipefd[1])    ← 各关掉自己不用的端
 write(写端, argv[1]) read(读端, 逐字节)
 close(pipefd[1])    write 转发到 stdout ← 关写端后 read 返回 0
 waitpid(cpid)       _exit               → 子进程退出
```

**分步拆解**：

| 步骤 | 代码 | 作用 |
|---|---|---|
| 参数检查 | 26-30 行 | 必须传一个参数，否则 `fprintf(stderr,...)` 报用法退出 |
| 建管道 | 31 行 `pipe(pipefd)` | 内核创建管道（缓冲区 + 两个 fd），数据**单向**从写端流向读端 |
| 分叉 | 36 行 `fork()` | 父子各持一份 pipefd 副本，指向同一个管道 |
| 子进程 | 42-58 行 | 关写端 → 汇报 → `while(read > 0)` 逐字节读并转发 stdout → 读到 0 退出 → `_exit` |
| 父进程 | 60-71 行 | 关读端 → 打印 → `write` 参数进管道（用 `strlen`，对照 Q16）→ 立刻关写端 → `waitpid` |

**三个关键机制**：
1. **close 的对称性（代码的灵魂）**：父子各关掉自己不需要的那端。一是防数据回流，二是**制造 EOF**——`read` 返回 0 的唯一条件是"所有写端都关闭"。子进程若不关自己那份写端副本，父进程关写端后子进程的 `read` 永远阻塞
2. **逐字节读 + EOF 收尾**：数据长度未知，逐字节读转发，直到 `read` 返回 0。管道是**字节流没有消息边界**，EOF 就是结束信号
3. **阻塞语义（没写出来的行为）**：缓冲空、写端还开 → `read` 阻塞；缓冲满、读端不读 → `write` 阻塞（管道缓冲通常 4KB~64KB）；读端已关还去写 → 内核发 `SIGPIPE` 直接杀死进程

**顺带知识点**：
- `_exit` vs `exit`（58 行）：子进程用 `_exit` 直接退出不做 stdio 清理；子进程全程用 `write` 系统调用（无缓冲），`exit` 反而多余
- `waitpid(cpid, NULL, 0)`：父进程回收子进程，否则子进程变僵尸
- 瑕疵：子进程 `write(..., sizeof(str))` 写出 100 字节含尾部空字节（详见 Q16）

### Q18 管道的端什么时候开关？（close 时机与引用计数）

**解答**：两端只在 `pipe()` 时"开"，之后四步"关"。`fork()` 复制 fd 表，所以管道每端在父子进程里**各有一份引用**，`close` 只减自己那份的引用数，**引用数归零该端才真正关闭**：

| 时刻 | 动作 | 写端引用 | 读端引用 | 意义 |
|---|---|---|---|---|
| `pipe(pipefd)` | 两端都开 | 1 | 1 | 管道诞生 |
| `fork()` 后 | fd 表复制 | 2 | 2 | 父子各有一份两端副本 |
| 子进程第一件事 | 子关 `pipefd[1]` | 2→1 | 2 | 子只读，**必须**关掉自己那份写端 |
| 父进程第一件事 | 父关 `pipefd[0]` | 1 | 2→1 | 父只写，读端留着没用 |
| 父写完参数后 | 父关 `pipefd[1]` | **1→0** | 1 | ⭐ 关键：子进程 `read` 此刻返回 0 |
| 子读完循环后 | 子关 `pipefd[0]` | 0 | 1→0 | 引用归零，内核销毁管道 |

**为什么"子关写端"是关键中的关键**：`read` 返回 0（EOF）的唯一条件是**写端引用数归零**。子进程若留着 fork 复制来的写端副本，父关掉自己的写端后写端引用仍为 1 → 子进程 `read` 永远阻塞 → 父子死锁。所以子关写端不是"礼貌"而是"必须"。

**父关写端**是触发子进程收工的"发令枪"；**父关读端**在本程序里不关也不出错（父不读），但违背"每个进程只留自己用的那端"惯例——若子进程想写回数据，父留着读端不读，缓冲区满会让子 `write` 阻塞。

**补充**：
- 进程退出时内核自动关闭其所有 fd，忘关不会泄漏，但**语义会错**（不关写端 → 死锁）
- 父**先**关写端**再** `waitpid`，子读到 EOF 时父还活着；反方向注意：子先退出（读端全关）父再写管道会收 `SIGPIPE` 被杀

### Q19 为什么管道例程里子进程用 _exit、父进程用 exit？

见 [IPC/匿名管道pipe/unnamed_pipe_test.c](IPC/匿名管道pipe/unnamed_pipe_test.c) 第 58 行（子 `_exit`）和第 71 行（父 `exit`）。

**一句话**：`exit` 是"打扫完房间再走"，`_exit` 是"扭头就走"。

| | `exit()`（stdlib.h） | `_exit()`（unistd.h，系统调用） |
|---|---|---|
| 执行 `atexit()` 注册函数 | ✅ | ❌ |
| 刷新 stdio 缓冲区 | ✅ | ❌ |
| 关闭 stdio 流 | ✅ | ❌ |
| 终止进程 | ✅（内部调 `_exit`） | ✅（`exit_group(2)`） |

**本代码为什么这样分配**：
- 子进程用 `_exit`：全程 `write` 系统调用输出（无缓冲）、`sprintf` 写栈数组——**没有任何 stdio 缓冲区要刷新**，直接走更干净
- 父进程必须 `exit`：用了 `printf`，stdio 有缓冲；若 `_exit`，输出重定向（全缓冲）时这条打印可能**直接被丢弃**，`exit` 先刷新再退出才不丢

**更深一层（fork 缓冲区分叉，呼应 Q12）**：fork 会把父进程 stdio 缓冲区复制一份给子进程，子进程若用 `exit()` 刷新，fork 前的 printf 会父子各刷一次 → **打印两遍**。`_exit` 从根上避开。

**规范**：子进程退出一律 `_exit`；父进程退出用 `exit`。两者对 `waitpid` 结果一样，都能取到退出码。C99 还有等价的 `_Exit()`（冷门，知道即可）。

### Q20 write(pipefd[1], argv[1], strlen(argv[1])) 干了什么？

见 [IPC/匿名管道pipe/unnamed_pipe_test.c](IPC/匿名管道pipe/unnamed_pipe_test.c) 第 66 行——父进程把消息真正"发出去"：把用户输入的字符串从进程内存搬进内核管道缓冲区。

```c
ssize_t write(int fd, const void *buf, size_t count);
// 从 buf 拷贝 count 字节，写入 fd 指向的管道写端
```

| 参数 | 实参 | 含义 |
|---|---|---|
| `fd` | `pipefd[1]` | 管道写端 |
| `buf` | `argv[1]` | 用户命令行传的字符串（数据源） |
| `count` | `strlen(argv[1])` | 写入的字节数 |

**数据流**：`argv[1]`（用户态内存）→ write → 内核管道缓冲区 →（子进程 read）→ 子进程 buf → stdout。

**为什么是 strlen 不是 sizeof**：
- `argv[1]` 是 `char *` 指针，`sizeof(argv[1])` = 8（指针大小），当长度用错得离谱
- `strlen(argv[1])` 才是字符串真实长度（**不含结尾 `'\0'`**）
- 对照子进程 48 行的 `sizeof(str)`：`str` 是**数组**（100），`argv[1]` 是**指针**（8）——同一运算符对数组/指针语义不同，C 经典坑

**为什么不能连 `'\0'` 一起写**：write 是裸字节拷贝，写什么对端收到什么；`'\0'` 只是 C 字符串的终止标记、不是数据。管道是字节流无消息边界，本程序靠"写端全关 → read 返回 0"（EOF）判断结束（Q17/Q18）。

**小瑕疵**：没检查返回值。成功返回实际写入字节数，失败返回 -1 置 errno（读端已关时 `EPIPE` + `SIGPIPE`）；严格写法应判断 `<= 0`。

### Q21 fork 也"传递"了文件描述符？（fd 表复制与三层结构）

**解答**：准确说是 fork **复制了整张 fd 表**，且背后是三层结构：

```
fork 后：
┌─────────────┐      ┌─────────────┐
│ 父进程 fd 表  │      │ 子进程 fd 表  │ ← 这一层被复制（pipefd[0]/[1] 号码一样）
└──────┬──────┘      └──────┬──────┘
       └─────────┬──────────┘
                 ▼
      ┌────────────────────────────┐
      │ open file description ×2    │ ← 不复制！父子共享同一份，引用计数 2
      │（读端 OFD、写端 OFD 各一份）  │
      └─────────────┬──────────────┘
                    ▼
          ┌──────────────────┐
          │ 管道缓冲区（inode） │ ← 共享，引用归零才销毁（Q18 的底层机制）
          └──────────────────┘
```

**三层结构**：
1. **fd 表**（每进程一份）——fork **复制**这层，子进程同样有 `pipefd[0]`/`pipefd[1]`
2. **open file description**（文件状态：偏移量、读写端身份）——fork **不复制**，父子共享同一份，引用计数 +1
3. **管道缓冲区**（数据本体）——共享，引用计数归零才销毁

**推论：为什么匿名管道只能用于亲缘进程**——通信双方的 fd 必须共享，而 fd 表只有 fork 才复制；不相关进程无名无姓找不到这个管道。要不相关进程通信得用**有名管道 FIFO**（路径名在文件系统里建立连接）或 UNIX socket。

**顺带：exec 不清空 fd 表**（默认无 `FD_CLOEXEC` 时），所以"管道 + fork + exec"组合才成立：shell 的 `ls | grep` 底层 = 父建管道 → fork → 子 `dup2` 写端到 stdout → exec ls，ls 的输出流进管道。

### Q22 怎么知道读端是 pipefd[0]、写端是 pipefd[1]？

**解答**：不是"看出来的"，是 **`pipe()` 系统调用的固定契约**，写死在 API 定义里：

```c
pipefd[0] = 读端（只读模式 O_RDONLY）
pipefd[1] = 写端（只写模式 O_WRONLY）
```

`man 2 pipe`："pipefd[0] refers to the read end of the pipe. pipefd[1] refers to the write end."——定义即答案。

**为什么内核固定死**：管道单向（半双工），内核创建时就给两端做了不同访问模式。和 `open()` 不同（open 模式由你指定），pipe 是"工厂直接生产好一读一写两个现成 fd"。

**记忆**："0 读 1 写"——下标 0 在前、读在前（呼应例程：子 `read(pipefd[0])`、父 `write(pipefd[1])`）。

**运行时验证（动手实验）**：

```c
// 方法一：fcntl 查访问模式
fcntl(pipefd[0], F_GETFL);   // O_RDONLY
fcntl(pipefd[1], F_GETFL);   // O_WRONLY

// 方法二：反向操作必然失败
write(pipefd[0], "x", 1);   // -1，errno = EBADF
read(pipefd[1], &buf, 1);   // -1，errno = EBADF
```

**操作失败 = 用错了端**，这就是管道单向性的强制约束。

**对比：什么时候身份不固定**？
- FIFO（有名管道）：两端身份由 open 模式决定——`open("fifo", O_RDONLY)` 拿到读端、`O_WRONLY` 拿到写端
- `socketpair()`：同样返回两个 fd（0、1），但**双向**都能读写，没有固定身份

### Q23 FIFO 收发两个例程的逻辑是什么？

见 [IPC/有名管道FIFO/fifo_write.c](IPC/有名管道FIFO/fifo_write.c)（发送方）和 [IPC/有名管道FIFO/fifo_read.c](IPC/有名管道FIFO/fifo_read.c)（接收方）。"两个终端各跑一个程序"，**不相关进程**通过文件系统路径 `/tmp/myfifo` 建立连接。

**数据流**：键盘 → `read(STDIN)` → write 端内存 → `write(fd)` → [FIFO，数据在内核缓冲区] → `read(fd)` → read 端内存 → `write(STDOUT)` → 终端。FIFO 文件本身**不存数据**，只是文件系统里的"入口/门牌"。

**fifo_write.c 逐步**：

| 步骤 | 代码 | 作用 |
|---|---|---|
| 建管道 | `mkfifo("/tmp/myfifo", 0664)` | 创建 FIFO 特殊文件；**已存在不算错**（errno==17 即 `EEXIST`） |
| 打开 | `open(path, O_WRONLY)` | 以写端身份打开。⭐ **阻塞直到读端也打开** |
| 搬运 | `while(read(STDIN, buf, 100) > 0) write(fd, buf, n)` | 键盘 → 管道；Ctrl+D 触发 EOF 结束循环 |
| 收尾 | `close(fd)` | 关写端 → 读端收到 EOF |

**fifo_read.c 逐步**：`open(path, O_RDONLY)`（**不需要 mkfifo**，管道由 write 端建，read 端只管找到并打开；同样阻塞等写端）→ `while(read(fd, buf, 100) > 0) write(STDOUT, buf, n)`（**所有写端关闭 → read 返回 0**，循环结束）→ `close(fd)`。

**两个关键机制**：
1. **open 阻塞配对**：FIFO 的 open 只开一端时会一直阻塞到对端出现，内核保证 open 成功时对端已在路上——所以两个终端都要运行，先跑哪个都会等另一个
2. **EOF 语义与匿名管道一致**：写端全关 → 读端 read 返回 0（Q17/Q18 机制照搬），write 端 Ctrl+D → close → read 端自动结束

**与匿名管道对比**（呼应 Q21/Q22）：

| | 匿名管道 pipe | 有名管道 FIFO |
|---|---|---|
| 创建 | `pipe()` 内核 fd 对 | `mkfifo(path)` 文件系统特殊文件 |
| 通信范围 | 只有亲缘进程（fd 靠 fork 复制） | **任意进程**（靠路径名） |
| 端身份 | 固定 0 读 1 写 | 看 open 模式：O_RDONLY=读端 / O_WRONLY=写端 |
| 打开配对 | fork 后天然成对 | open 阻塞等对端 |
| 生命周期 | 随进程销毁 | FIFO 文件留在文件系统，`rm` 删除 |

**小瑕疵**：`errno != 17` 魔法数字（应写 `EEXIST` 宏）；`printf` 缺 `\n` 且与 `perror` 同用时顺序可能异常（stdout 缓冲 vs stderr 无缓冲，Q4 现象）。

### Q24 fifo_write 里 if (errno != 17) exit 是什么意思？

见 [IPC/有名管道FIFO/fifo_write.c](IPC/有名管道FIFO/fifo_write.c) 第 28-31 行——**"mkfifo 已存在不算错"的容错逻辑**。

**前置知识**：
- `errno`：全局错误码变量，**系统调用/库函数失败时**被设置。规则：**先判断返回值，再查 errno**——函数成功时不会清 errno，可能残留旧值
- `17` = `EEXIST`（Linux，"File exists"，文件已存在），mkfifo 在管道已存在时返回 -1 并置此值

**逻辑拆解**：

```c
if (mkfifo(pipe_path, 0664) != 0)   // mkfifo 失败？
{
    perror("mkfifo failed");        // 打印 "mkfifo failed: File exists"
    if (errno != 17)                // 不是因为"已存在"？
        exit(EXIT_FAILURE);         // → 真出错（权限/路径等），退出
    // errno == 17：已存在 → 忽略，继续 open 复用
}
```

- 第一次运行：mkfifo 成功，跳过整段
- 第二次运行：已存在 → 故意忽略，继续用
- 其他失败（EACCES 权限、ENOENT 目录不存在）→ 退出

**为什么"已存在"可以忽略**：FIFO 只是文件系统"入口"，数据不落盘（Q23），已存在的管道直接复用完全安全——mkfifo/mkdir 场景的标准容错写法（mkdir 有同样的 EEXIST 坑）。

**两个瑕疵**：
1. 魔法数字：应写 `EEXIST` 宏（可读性 + **数字不跨平台**）
2. `perror` 在判断前执行——"已存在"这种正常情况也打印 `mkfifo failed: File exists` 误导用户。干净写法：

```c
if (mkfifo(pipe_path, 0664) != 0 && errno != EEXIST)
{
    perror("mkfifo failed");
    exit(EXIT_FAILURE);
}
```

### Q25 /tmp/myfifo 是哪个路径？

**解答**：绝对路径——根目录 `/` → 临时目录 `tmp` → 名为 `myfifo` 的 FIFO 特殊文件（管道"门牌"）。

**/tmp 的特点**：
- Linux 标准临时目录（FHS 规定），**所有用户可写**（两个不同用户跑收发程序都能建/开管道）
- 目录带 **sticky bit**（`drwxrwxrwt`）：任何人能写，但只能删自己的文件
- 多数发行版**重启后清空**，管道文件不会残留

**myfifo 不是普通文件**：`mkfifo` 创建的**特殊文件**（类型 `p`），`ls -l` 首字符是 `p`（普通文件 `-`、目录 `d`），如 `prw-r--r--`。

**两个注意点**：
1. **不会自动消失**：程序退出后 FIFO 文件留在文件系统（只是不再有数据），下次运行靠 `errno == EEXIST` 复用（Q24），手动 `rm` 才删
2. **公共命名空间易撞名**：/tmp 全系统共享，正式项目用进程号/随机数区分（`/tmp/myfifo_<pid>`）或 mkstemp 风格唯一命名

### Q26 fifo_write 里 read(STDIN_FILENO, write_buf, 100) 是什么意思？

见 [IPC/有名管道FIFO/fifo_write.c](IPC/有名管道FIFO/fifo_write.c) 第 42 行——fifo_write 的"取货"动作：从键盘读输入到内存缓冲区，交给下一行 write 送进管道。

```c
ssize_t read(int fd, void *buf, size_t count);
// 从 fd 读最多 count 字节放进 buf
```

| 参数 | 实参 | 含义 |
|---|---|---|
| `fd` | `STDIN_FILENO` | 标准输入 = 常量 0（unistd.h），本程序即终端键盘 |
| `buf` | `write_buf` | 接收缓冲区（char[100]） |
| `count` | `100` | 最多读 100 字节 |

**重点：返回值 read_num 才是真正的"收货量"**（read 不保证填满缓冲区）：

| read_num | 含义 | 处理 |
|---|---|---|
| `> 0` | 实际读到的字节数（**可能小于 100**） | 进循环，`write(fd, write_buf, read_num)` |
| `== 0` | EOF（终端按 Ctrl+D） | 循环结束，正常收尾 |
| `< 0` | 出错，查 errno（如 EINTR） | 走 `if (read_num < 0)` 报错分支 |

**为什么下一行写 read_num 而不是 100**：用户只敲 5 个字时缓冲区后 94 字节是**残留垃圾**，写 100 会把垃圾也送进管道——"传输量以实际数据为准"，与 Q20（write 用 strlen 不用 sizeof）同一道理。

**终端输入两个细节**：
1. 终端默认行缓冲（canonical 模式）：回车整行才交给程序，且**回车符 `\n` 被一起读进来**（敲 `hello`+回车 → read 返回 6 = `"hello\n"`，`\n` 也被转发进管道）
2. 超过 100 字节不丢：多余的留在终端驱动层内核缓冲区，下次循环继续读，长输入分多次搬运

**顺带**：read 是系统调用（裸字节、无缓冲、不解析），与 stdio 的 scanf/fgets（带缓冲、格式化解析）是两套体系；这里用 read 与 write 对称、原样搬运字节。

## 七、IPC（共享内存 / mmap）

### Q27 ftruncate(fd, 100) 扩充的是 fd 所指向的文件吗？

见 [IPC/共享内存/shared_memory.c](IPC/共享内存/shared_memory.c) 第 27 行。**是——但严格说，扩充的是 fd 指向的"文件对象"，本例里它不是磁盘文件**：

```c
int ftruncate(int fd, off_t length);   // 统一操作 fd 背后的文件对象
```

**fd 从哪来**：第 20 行 `shm_open()`（不是 `open()`）创建的是 **POSIX 共享内存对象**——挂在 tmpfs（内存文件系统）上，实际路径 `/dev/shm/letter<pid>`。API 层面与普通文件完全一样（open/close/ftruncate/mmap 通用），但**数据不落盘**，是内核临时内存区。这个"文件"删除（shm_unlink）或系统重启后就没了。

**名字有误导性——既能扩也能缩**：

| length 与当前大小 | 行为 |
|---|---|
| `length` > 当前大小 | 扩充，新区域逻辑上按 0 填充（不实际写数据） |
| `length` < 当前大小 | 截断，超出部分丢弃 |

**为什么这里必须调它**：`shm_open` + `O_CREAT` 新建的共享内存对象**初始大小为 0**。mmap 能映射成功，但一访问超出文件末尾的页就触发 **SIGBUS**（总线错误）崩溃：

- 不调 ftruncate：映射 100 字节而对象只有 0 字节 → 访问第 1 页即 SIGBUS
- 调 `ftruncate(fd, 100)` 后：对象大小 100 字节，映射区全部可用

**与磁盘文件的区别**：普通文件 ftruncate 会真往磁盘写零（稀疏文件）；共享内存对象只是改 tmpfs 里的大小元数据，内存页靠按需零填充（demand-zero）——这也是共享内存快的根源之一。

### Q28 close(fd) 关闭的是谁和谁的连接？

见 [IPC/共享内存/shared_memory.c](IPC/共享内存/shared_memory.c) 第 37 行。**关闭的是"进程文件描述符表"与"内核打开文件描述"之间的访问通道**（fd 句柄），不删对象、不解除映射。

**三层结构**：

```
进程(文件描述符表 fd=3)  --①--  内核"打开文件描述"  --②--  shm 对象(/dev/shm/letter<pid>)
```

| 环节 | 是谁 | close(fd) 动它吗 |
|---|---|---|
| ① 进程 fd 表项 → 内核打开文件描述 | 进程持有的"门票"（fd 句柄） | ✅ **关闭的就是它** |
| ② 内核打开文件描述 → 对象 | 内核层面的引用 | ❌ 不动，对象和数据还在 |

**为什么可以关**：mmap 成功那一刻，内核已把映射**挂进进程地址空间**，映射自己持有对象引用，fd 只是"搭建阶段的门票"：

```
shm_open() → ftruncate(fd,100) → mmap(..., fd, 0) → close(fd)   // 门票用完即扔
                                                  → fork()
```

顺序注意：ftruncate 也要用 fd，close 必须在它之后；close 后**不能再对 fd 做任何操作**。

**本例的妙处**：close 先于 fork 执行——子进程**只继承映射、没有 fd**，照样读写共享内存，恰好证明"映射一旦建立，完全独立于 fd 存在"。

**"关闭读取连接"注释措辞不准确**：close 关闭的不是读写能力（映射还在，读写照常），而是 fd 句柄；关键提醒是后半句"不是删除"：

| 函数 | 作用 | 数据影响 |
|---|---|---|
| `close(fd)` | 扔门票（fd 句柄） | 无 |
| `munmap(share, 100)` | 解除地址空间映射 | 无（对象还在） |
| `shm_unlink(name)` | **删除对象的名字** | 对象没了，彻底清理 |

不 close 只是 fd 泄漏（进程退出时内核回收），非硬性要求；close 是好习惯。

### Q29 wait(NULL) 和 waitpid 有什么区别？

见 [IPC/共享内存/shared_memory.c](IPC/共享内存/shared_memory.c) 第 52 行。**一句话：`wait(status)` 就是 `waitpid(-1, status, 0)` 的特例封装**——wait 是简化版，waitpid 是完整版。

| | `wait(status)` | `waitpid(pid, status, options)` |
|---|---|---|
| **等谁** | 任意**一个**子进程（谁先结束等谁） | 指定 PID / 任意 / 指定进程组 |
| **阻塞性** | 只能阻塞 | `options=WNOHANG` 可非阻塞 |
| **等价关系** | ≈ `waitpid(-1, status, 0)` | 完整版 |

**waitpid 的 pid 参数**（wait 没有的能力）：

| pid 值 | 等谁 |
|---|---|
| `> 0` | 只等这个具体 PID 的子进程 |
| `-1` | 任意子进程（= wait，但还能加 options） |
| `0` | 同进程组的任意子进程 |
| `< -1` | 进程组 ID = \|pid\| 的任意子进程 |

**options 关键用途**：
- `0`：阻塞等待（默认）
- `WNOHANG`：**非阻塞**——没有子进程退出时立即返回 0，经典"收割"写法：
  ```c
  while (waitpid(-1, &status, WNOHANG) > 0)   // 回收所有已结束的子进程
      ;
  ```
- `WUNTRACED`：子进程被信号**暂停**（stop）也返回

**`wait(NULL)` 的 NULL** = 不关心退出状态。要拿"死因"就传 `int *status`，用宏解析：

| 宏 | 判断 |
|---|---|
| `WIFEXITED(status)` | 正常退出？ |
| `WEXITSTATUS(status)` | 退出码（0~255） |
| `WIFSIGNALED` / `WTERMSIG` | 被信号杀死？哪个信号 |
| `WIFSTOPPED` / `WSTOPSIG` | 被暂停？哪个信号 |

**本例 wait 的职责**：**收尸**——fork 的子进程结束不 wait 就变**僵尸**（占内核进程表条目），wait 把它回收。前面的 `sleep(1)` 才是读共享内存前的粗糙同步；wait 不管数据同步，只管"等结束 + 防僵尸"。严格说父子同步用 sleep 不严谨，理想是子进程写完显式通知（信号量/条件变量）。

## 八、IPC（消息队列）

### Q30 clock_gettime 是什么？为什么在 mq_timedsend/timedreceive 前要取当前时间？

见 [IPC/消息队列/father_son_mq_test.c](IPC/消息队列/father_son_mq_test.c) 第 43、64 行。**clock_gettime = 读"时钟"的当前时刻**，本例用它构造 mq_* 系列的超时**截止时刻**（绝对时间）。

```c
int clock_gettime(clockid_t clockid, struct timespec *tp);   // 成功 0，失败 -1
struct timespec { time_t tv_sec; long tv_nsec; };            // 秒 + 纳秒
```

**clockid 选哪个时钟，结果不同**：

| clockid | 值 | 特点 |
|---|---|---|
| `CLOCK_REALTIME` | 0 | 墙上时钟，能被 date/NTP 调整，可能前后跳变 |
| `CLOCK_MONOTONIC` | 1 | 单调时钟，只增不减，不受系统时间调整影响——**测时长/性能**首选 |

代码里 `clock_gettime(0, ...)` 的 `0` 就是 `CLOCK_REALTIME` 宏的值（魔法数字写法瑕疵，应写宏，同 Q24 的 `17`/`EEXIST`）。

**为什么"取当前时间 + 偏移"**（以子进程为例）：

```c
clock_gettime(0, &time_info);   // ① 取当前时刻
time_info.tv_sec += 15;         // ② 加等待上限 → 得到"截止时刻"
mq_timedreceive(mqdes, read_buf, 100, NULL, &time_info);  // ③ 等到截止时刻还没消息 → 超时返回
```

关键：**mq_timedreceive/mq_timedsend 要的是绝对时刻（deadline），不是相对时长**——内部自己比较"现在 ≥ deadline 了吗"，所以必须先取当前时间再构造截止时刻：

| | 语义 | 实现方式 |
|---|---|---|
| `sleep(5)` | 相对时长 | 内核直接计 5 秒 |
| `mq_timedreceive(..., &t)` | 绝对时刻 | 先 clock_gettime 取当前 + 加偏移 |

**用错时钟的坑**：mq_* 的带超时函数按 POSIX 规定用 **CLOCK_REALTIME**（本例用 0 是对的）；`pthread_cond_timedwait` 默认用 CLOCK_MONOTONIC——系统时间被调整时行为会不同。

**同族 API 对比**：

| 函数 | 精度 | 状态 |
|---|---|---|
| `time(NULL)` | 秒 | 够用但粗 |
| `gettimeofday()` | 微秒 | 已过时（POSIX obsolete） |
| `clock_gettime()` | 纳秒 + 可选时钟 | ✅ 现代标准，首选 |

**本例可顺手改**：`clock_gettime(0,...)` → `CLOCK_REALTIME` 宏；父进程每条消息重取时间 +5s 略冗余；子进程每条等 15s 而父进程 10 条共约 10s 发完 → 消息积压后子进程一次性读完（侧面说明消息队列有缓冲区、收发不互相阻塞）。

### Q31 time_info.tv_sec 在当前代码中起了什么作用？

见 [IPC/消息队列/father_son_mq_test.c](IPC/消息队列/father_son_mq_test.c) 第 44 行。**tv_sec 是 struct timespec 的"秒"字段**，本代码里承载两个角色：① 装当前时刻的秒数，② 加偏移变成"截止时刻"的秒数。

```c
struct timespec {
    time_t   tv_sec;   // 秒（自 1970-01-01 起的整秒数，同 time(NULL) 的返回值）
    long     tv_nsec;  // 纳秒（0~999999999，秒的小数部分）
};
```

两个字段合起来才是一个完整时刻：如 `12:34:56.789123456` → `tv_sec = 1786854896`、`tv_nsec = 789123456`。

**完整链路**（子进程为例）：

```c
clock_gettime(0, &time_info);   // ① tv_sec = 当前整秒数（time(NULL) 那个值）
time_info.tv_sec += 15;         // ② tv_sec = 当前秒 + 15 → "截止时刻"的秒数
mq_timedreceive(mqdes, read_buf, 100, NULL, &time_info);  // ③ 传给内核当超时参数
```

| 步骤 | tv_sec 数值（举例） | 作用 |
|---|---|---|
| ① clock_gettime 后 | `1786854896` | 装"现在"的秒数 |
| ② `+= 15` 后 | `1786854911` | 变成"现在 + 15 秒"的秒数 |
| ③ 传进 mq_timedreceive | `1786854911` | 内核连同 tv_nsec 当**绝对截止时刻**：现在 ≥ 它 → 返回 -1，errno = `ETIMEDOUT` |

**为什么加 tv_sec 而不是 tv_nsec**：加秒是整数秒偏移，只能加在 tv_sec 上；往 tv_nsec 加 15 是加 15 **纳秒**，还会溢出 0~999999999 范围。父进程第 64-65 行 `tv_sec += 5` 同理（构造 mq_timedsend 的发送截止时刻）。

**注意点**：tv_sec 本质就是 `time(NULL)` 的值，clock_gettime 比 time() 多给纳秒精度 + 可选时钟（Q30）。超时表现为 mq_timedreceive 返回 -1 → `perror` 打印错误；本例父进程 10s 内发完 10 条、子进程每条等 15s，实际不会超时。

### Q32 mq_timedsend 的 +5s 和 mq_timedreceive 的 +15s 是为了干什么？

见 [IPC/消息队列/father_son_mq_test.c](IPC/消息队列/father_son_mq_test.c) 第 44、65 行。**两者都是"超时上限"（deadline）——给阻塞调用一个"最多等多久"的交代，防止无限期卡死**。但两个方向的依据不同：

| | 父进程 `mq_timedsend` +5s | 子进程 `mq_timedreceive` +15s |
|---|---|---|
| **什么时候会阻塞等待** | 队列**满**时 | 队列**空**时 |
| **本例中会不会触发等待** | 几乎不会——队列容量 `mq_maxmsg=10`，父进程总共就发 10 条，永远不会满 | 经常等——消息是父进程一条条产的（每 1 秒一条） |
| **偏移量依据** | 5s 够了：满说明对端没在消费，等 5 秒还不空就放弃，总比死等强 | 必须覆盖最坏等待：父进程发完全部 10 条要约 **10 秒**（10×sleep(1)），15s > 10s，保证等到消息 |
| **超时后果** | 返回 -1，errno=`ETIMEDOUT`，走 perror | 同左 |

**时间线看 15s 为什么够**：fork 后 t=0s 发第 1 条、t=9s 发第 10 条（最后一条）；子进程每条消息的截止时刻 = "该次循环开始时 + 15s"，最坏情况等待窗口也足够 → 实际不会超时。

**本质理解**：
1. **带超时 = 有保险丝**：mq_timedsend/receive 在队列满/空时阻塞，`+N s` 就是"最多等 N 秒，到点没戏就带 `ETIMEDOUT` 返回"，调用方决定重试还是放弃——避免对端死了本端永远等（死锁式卡死）
2. **数值是策略不是精确计算**：5 和 15 都是"覆盖最坏情况的保险上限"
3. **代码小瑕疵**：子进程超时后 perror 打印错误，但**紧接着仍 printf 输出缓冲区**——超时时 read_buf 是 memset 过的空数据，会打印一行空内容误导；规范写法是检查返回值，ETIMEDOUT 时跳过输出或 break

## 九、资源释放函数汇总

### Q33 除了 close / mq_unlink，还有哪些释放资源的函数？

**总规律："谁打开谁释放"对称原则**——每个 xxx_open / xxx_create / malloc / mmap 都有配套释放，命名有迹可循：

| 获取 | 释放 | 对象 |
|---|---|---|
| `open` / `fopen` / `opendir` / `mq_open` / `sem_open` / `dlopen` | `close` / `fclose` / `closedir` / `mq_close` / `sem_close` / `dlclose` | 描述符 / 句柄类 |
| `malloc` / `calloc` / `realloc` / `strdup` / `asprintf` | `free` | 堆内存 |
| `mmap` | `munmap` | 内存映射 |
| `shm_open` / `mq_open` / `sem_open`（O_CREAT） | `shm_unlink` / `mq_unlink` / `sem_unlink` | **IPC 对象本身** |
| `mkfifo` | `unlink(path)` | FIFO 特殊文件 |
| `shmget` / `msgget` / `semget`（System V） | `shmctl` / `msgctl` / `semctl` + `IPC_RMID` | System V 对象 |
| `pthread_create` | `pthread_join` / `pthread_detach` | 线程 |

**完整总表（按资源类型）**：

| 资源 | 获取函数 | 释放函数 | 备注 |
|---|---|---|---|
| 文件描述符 | `open` / `creat` | `close(fd)` | socket 的 fd 也用它 |
| 标准 IO 流 | `fopen` | `fclose(fp)` | 顺带 flush |
| 目录流 | `opendir` | `closedir(dp)` | |
| 堆内存 | `malloc` / `calloc` / `realloc` | `free(ptr)` | strdup/asprintf 也要 free |
| 内存映射 | `mmap` | `munmap(addr, len)` | |
| 管道（进程间） | `popen` | `pclose(pipe)` | |
| 有名管道 FIFO | `mkfifo` | `unlink(path)` | FIFO 是文件系统里的特殊文件 |
| POSIX 共享内存 | `shm_open` | `close` + `munmap` + `shm_unlink` | 三步（Q28） |
| POSIX 消息队列 | `mq_open` | `mq_close` + `mq_unlink` | 两步 |
| POSIX 信号量 | `sem_open` | `sem_close` + `sem_unlink` | 两步 |
| System V 共享内存 | `shmget` + `shmat` | `shmdt` + `shmctl(shmid, IPC_RMID, NULL)` | 老接口 |
| System V 消息队列 | `msgget` | `msgctl(msqid, IPC_RMID, NULL)` | |
| System V 信号量 | `semget` | `semctl(semid, 0, IPC_RMID, ...)` | |
| 线程 | `pthread_create` | `pthread_join` / `pthread_detach` | 不回收会泄漏 |
| 互斥锁/条件变量 | `pthread_mutex_init` / `pthread_cond_init` | `pthread_mutex_destroy` / `pthread_cond_destroy` | attr 有 `xxx_attr_destroy` |
| 动态库 | `dlopen` | `dlclose(handle)` | |
| socket | `socket` / `accept` | `close(fd)`（或 `shutdown` 半关） | shutdown 不释放 fd |
| DNS 解析结果 | `getaddrinfo` | `freeaddrinfo(res)` | |
| POSIX 定时器 | `timer_create` | `timer_delete(timerid)` | |
| 子进程 | `fork` | `wait` / `waitpid` | 防僵尸（Q29） |

**两种释放的本质区别**：

| | 关"引用" | 删"对象" |
|---|---|---|
| 例子 | `close(fd)`、`mq_close`、`sem_close`、`munmap` | `shm_unlink`、`mq_unlink`、`sem_unlink`、`IPC_RMID` |
| 影响范围 | **只影响自己**，别人照常用 | **影响所有使用者**，名字没了对象销毁 |
| 执行次数 | 每个持有者各执行一次 | **全局只需一次** |

这正是 [father_son_mq_test.c:76-81](IPC/消息队列/father_son_mq_test.c#L76-L81) 的写法依据：父子进程各 `close(mqdes)` 一次（关自己的引用），`mq_unlink` 包在 `if (pid > 0)` 里**只执行一次**（删对象）。

**踩坑提醒**：删对象步（unlink / IPC_RMID）漏掉，对象就**残留**在系统里——共享内存残留可见 `/dev/shm/`，消息队列残留一直占内核内存直到重启。

## 十、时间与时钟

### Q34 CLOCK_REALTIME 是什么？

见 [IPC/消息队列/非父子/producer.c](IPC/消息队列/非父子/producer.c) 第 38 行。**CLOCK_REALTIME 就是墙上时钟（wall clock）**——`date` 命令显示的那个时间，也是 `time(NULL)` 读的那个钟。

| 属性 | 说明 |
|---|---|
| 起点 | 1970-01-01 00:00:00 UTC（Unix 纪元） |
| 读数 | `time(NULL)` 返回的就是它的秒数部分 |
| 精度 | 纳秒（tv_nsec），比 time() 的秒级精细 |
| **可被调整** | `date -s` 改时间、NTP 校时都会让它**前后跳变** |
| 适用 | 绝对时间戳、"现在几点"、deadline 计算 |
| 不适用 | **测时长/性能**（会被时间调整干扰） |

**为什么 mq_timedsend / mq_timedreceive 偏偏要它**：**POSIX 标准规定 mq_* 带超时函数的绝对超时参数用的就是 CLOCK_REALTIME**，所以必须先取它的当前读数再加偏移构造截止时刻：

```c
clock_gettime(CLOCK_REALTIME, &time_info);  // 取"墙上钟"当前读数（秒+纳秒）
time_info.tv_sec += 5;                      // 截止时刻 = 现在 + 5s
mq_timedsend(mqdes, writeBuf, strlen(writeBuf), 0, &time_info);  // 队列满时最多等 5s
```

（对比：`pthread_cond_timedwait` 默认用 **CLOCK_MONOTONIC**——不同接口绑定不同钟，用错时钟族在系统时间被调整时行为诡异。）

**选型表**：

| 时钟 | 特点 | 用途 |
|---|---|---|
| `CLOCK_REALTIME` | 墙上时间，**会被调整、会跳变** | 给用户看的时间、mq_* 超时、文件时间戳 |
| `CLOCK_MONOTONIC` | 单调递增，**不受时间调整影响** | 测时长、性能统计、秒表 |
| `CLOCK_BOOTTIME` | 同 MONOTONIC，**包含休眠(suspend)时间** | 嵌入式低功耗设备跨休眠计时 |
| `CLOCK_PROCESS_CPUTIME_ID` | 进程消耗的 CPU 时间 | 性能分析 |

**选型口诀**：要"真实时刻"用 REALTIME，要"经过了多少时间"用 MONOTONIC。

**REALTIME 的坑**：时间被 NTP 往回拨 1 分钟，截止时刻也跟着回退——"最多等 5 秒"可能变"等 65 秒"；往前拨则提前超时。消息队列场景无所谓，但**绝不能用它给性能测试计时**。

**顺带**：本例写 `CLOCK_REALTIME` 宏而不是魔法数字 `0`（Q30 中 father_son_mq_test.c 的写法瑕疵），这里反而规范。

## 十一、编译错误与特性宏

### Q35 编译报错 "CLOCK_REALTIME 未定义" 是怎么回事？

**现象**（用 `-std=c99` / `-std=c11` 严格 C 模式编译时）：

```
error: 'CLOCK_REALTIME' undeclared (first use in this function)
warning: implicit declaration of function 'clock_gettime' / 'mq_timedsend'
```

**原因：特性测试宏（Feature Test Macro）机制**。glibc 头文件默认只暴露 C 标准要求的接口；`clock_gettime`、`mq_*`、`CLOCK_REALTIME` 是 POSIX 接口，在头文件里被包在 `#ifdef _POSIX_C_SOURCE` 后面——不定义该宏，glibc 就"假装"它们不存在：

```c
// <time.h> 内部大致结构
#ifdef _POSIX_C_SOURCE          // 没定义 → 整块声明被跳过
int clock_gettime(clockid_t, struct timespec *);
#endif
```

- 不带 `-std=` 编译（默认 gnu17 模式）：gcc 自动定义 `_DEFAULT_SOURCE` → 一切正常
- 带 `-std=c99`（严格模式）：宏被藏起来 → CLOCK_REALTIME 未定义

**修复：源文件第一行声明宏**（必须在任何 #include 之前）：

```c
#define _POSIX_C_SOURCE 200809L   // POSIX.1-2008，一步到位
#include <time.h>
#include <mqueue.h>
```

版本对照：`199309L` 有 clock_gettime；`200112L`（POSIX.1-2001）有 mq_timedsend/mq_timedreceive；`200809L` 最新。或编译时 `-D_POSIX_C_SOURCE=200809L`。

**区分两种"未定义"**：
- 编译期 "undeclared / implicit declaration" → **特性宏问题**（如上）
- 链接期 "undefined reference to `mq_timedsend`" → **缺库问题**：旧 glibc（< 2.34，如很多嵌入式交叉工具链）mq_* 在 librt，Makefile 加 `-lrt`；glibc ≥ 2.34（Ubuntu 22.04+）已并入 libc 主库，不需要

### Q36 非父子进程的消息队列例程（producer/consumer）整体分析

见 [IPC/消息队列/非父子/](IPC/消息队列/非父子/)（producer.c + consumer.c + makefile）。

**架构：生产者-消费者 + POSIX 有名消息队列**。核心：两个独立进程（非父子）靠**同一个队列名字**连接——`mq_open("/p_c_mq", ...)` 按名字打开全局命名空间里同一个队列对象（同 shm_open 思路，Q28），不需要 fork：

```
终端A: ./producer      终端B: ./consumer
 键盘 read(0)           队列 /p_c_mq (容量10条×100字节)      mq_timedreceive
    │ mq_timedsend                                        │
    └──────────→ ○ (producer 持写端 O_WRONLY) ──────────→──┘
                       (consumer 持读端 O_RDONLY)
```

**流程与终止协议（亮点）**：
1. producer 读键盘发消息，consumer 阻塞接收打印
2. **Ctrl+D 终止协议**：producer 的 read(0) 返回 0（EOF）→ 发送 1 字节"哨兵消息"（`char eof = EOF` → 0xFF）→ consumer 收到后 `readBuf[0] == EOF` 识别 → break 退出
3. consumer 负责 `mq_unlink`（注释："只应调用一次"）——符合 Q33：close 关引用各做各的，删对象全局一次
4. `+86400`（1 天）：**故意把超时设成极大实现"近乎无限等待"**——队列空时 receive 必须阻塞等一个截止时刻（Q30），给 1 天等效"一直等"

**问题清单**：

| # | 位置 | 问题 |
|---|---|---|
| 1 | producer/consumer | mq_open 失败后**没有 exit**：fd=-1 还继续跑，后续 EBADF 死循环（father_son_mq_test.c 是对的） |
| 2 | consumer | `readBuf[0] == EOF` **依赖 char 符号性**：0xFF 在 char 有符号（x86 默认）时==-1；换 char 默认无符号的 ABI 永远不等 → 永远不退出。稳写法：显式比 `0xFF` |
| 3 | consumer | 没检查 mq_timedreceive 返回值，失败时打印 memset 后的空数据（Q32 同类瑕疵） |
| 4 | producer | 用户输入 0xFF 会误触发终止（键盘碰不到，文件/网络数据源可能） |
| 5 | producer | `else if (read_count == 0) {}` 空分支冗余 |
| 6 | makefile | **`cosumer` 拼写错误**（少 n）：p_c_mq 依赖 consumer 找不到显式规则 → 靠 make 内置隐式规则 `%: %.c` 兜底编译；`make cosumer` 生成错拼可执行文件，与 pc_mq_clean 删的 ./consumer 对不上 |
| 7 | makefile | 缺 `-Wall`；clean 命名不规范（习惯叫 clean）；建议 `$(CC) -std=c99 -Wall`（验证 Q35 特性宏） |

**验证结果**：`printf "你好\n第二条\n" | ./producer` + 后台 consumer → 消息正确送达、EOF 哨兵触发双方正常退出、/dev/mqueue/ 无残留。

## 十二、信号（signal / sigaction）

### Q37 sighandler_t signal(int signum, sighandler_t handler); 怎么理解？

见 [IPC/信号/API.c](IPC/信号/API.c) 第 12 行。**signal() 是给"信号"安装处理函数的注册接口**——告诉内核："以后收到 signum 信号，别执行默认动作，执行 handler 函数"。

**签名逐字拆解**：

| 部分 | 含义 |
|---|---|
| `signum` | 要"接管"哪个信号，**必须传宏**（SIGINT=2 Ctrl+C、SIGTERM=15 kill 默认、SIGSEGV=11 段错误） |
| `handler` | 收到该信号时要调用的自定义函数 |
| `sighandler_t` | `typedef void (*sighandler_t)(int);`——接收 int（信号编号）、返回 void 的函数指针 |
| 返回值 | **注册前的旧处理函数**（用于恢复），失败返回 `SIG_ERR`（=`(sighandler_t)-1`） |

⚠️ API.c 注释写 "SEG_ERR" 是笔误——标准宏是 **SIG_ERR**（signal_test.c 用对了）。

**工作原理（软中断）**：

```
正常执行 ──(收到 SIGINT)──→ 内核暂停当前代码 → 跳 handler（用户态）→ 返回继续执行
```

**handler 位置的特殊常量**：自定义函数 / `SIG_IGN`（忽略）/ `SIG_DFL`（恢复默认动作，大多默认=终止）/ `SIG_ERR`（signal 失败返回值，判错用）。

**对照例程** [signal_test.c](IPC/信号/signal_test.c)：`signal(SIGINT, sigint_handler)` 注册后按 Ctrl+C 不再终止进程，而是打印"收到 2 信号"再 exit(2)。细节：**sleep() 会被信号打断**——正睡在 sleep(1) 里按 Ctrl+C，内核立刻转去执行 handler。信号处理是异步的，随时可能打断任意一行代码。

**三个必知限制**：
1. **SIGKILL(9)/SIGSTOP(19) 捕获不了**——内核保留（否则有"杀不死"的进程）
2. **signal() 是历史包袱，现代推荐 sigaction()**：不同 UNIX 语义不统一（System V 版处理完自动重置回默认、BSD 版不重置），无法屏蔽处理期间的同类信号；sigaction 有 sa_flags/sa_mask 精确控制——嵌入式面试高频考点
3. 判错写法：`if (signal(SIGINT, handler) == SIG_ERR) perror(...)`（例程 14 行标准写法）

### Q38 signal 返回"之前的信号处理函数"是什么意思？SEG_ERR 是什么？

见 [IPC/信号/API.c](IPC/信号/API.c) 第 10 行注释。**返回的不是新注册的函数，而是改动之前安装的旧处理函数**——设计意图是"改完能还原"：

```c
sighandler_t old = signal(SIGINT, my_handler);  // ① 注册新函数，同时记住旧的
// ... 这段 Ctrl+C 走 my_handler ...
signal(SIGINT, old);                            // ② 用完还原
```

| 旧状态 | 返回值 | 含义 |
|---|---|---|
| 之前注册过自定义函数 | 那个函数指针 | 可还原 |
| 之前是默认动作 | `SIG_DFL` | 还原成默认 |
| 之前是忽略 | `SIG_IGN` | 还原成忽略 |

**为什么这样设计**：信号行为全局共享，改了影响整个进程。典型场景：库函数内部临时改信号（如 system() 动 SIGINT/SIGCHLD），**事后必须恢复调用者原设置**，否则污染调用方环境。API 遵循"先取旧值 → 改 → 还原"模式（sigaction 的 oldact 参数同一哲学）。

**SEG_ERR 是笔误，标准宏是 SIG_ERR**（作者可能把 SIGSEGV"段错误"记混了）：

```c
#define SIG_ERR ((sighandler_t) -1)   // signal.h 真实定义
```

- SIG_ERR **不是信号编号**，是 signal 函数的错误返回码（名字误导）
- 触发：signum 非法（如 SIGKILL）、handler 无效
- 判错写法：`if (signal(SIGINT, handler) == SIG_ERR) { perror(...); }`（失败时 errno 被设置）

**三个特殊值**：SIG_DFL=0 恢复默认 / SIG_IGN=1 忽略（两者传给 handler 位）；SIG_ERR=-1 是 signal **失败返回值**（判错用，不是给 handler 的）。

### Q39 "最初的信号处理函数"是什么？

**不是函数，是内核预设的默认动作 `SIG_DFL`**（宏值 0）——每个信号出厂自带一个默认动作：

| 类别 | 行为 | 典型信号 |
|---|---|---|
| **Term** | 直接终止进程 | SIGINT(2) Ctrl+C、SIGTERM(15) kill 默认、SIGHUP、SIGPIPE |
| **Core** | 终止 + core dump | SIGSEGV(11)、SIGABRT(6)、SIGFPE(8)、SIGQUIT(3) Ctrl+\ |
| **Ign** | 忽略 | SIGCHLD(17)、SIGURG |
| **Stop** | 暂停进程 | SIGSTOP(19)、SIGTSTP(20) Ctrl+Z |
| **Cont** | 继续 | SIGCONT(18) |

SIGINT 出厂默认是 Term → **signal_test.c 注册前**按 Ctrl+C 直接杀死进程；注册后才变成"打印 + exit(2)"——这就是例程注释"不执行默认的函数"的含义。

**实验验证"最初 = SIG_DFL"**：用"第一次改动 signal 设置、拿旧值"的技巧打印旧值 = `(nil)` = 0 = SIG_DFL，实证成立。

**两个隐藏知识点**：
1. **sighandler_t 是 glibc 的 GNU 扩展（非 POSIX 类型）**——严格模式编译不认识它，只在 `_GNU_SOURCE` 下暴露。所以 [API.c](IPC/信号/API.c) 第 5 行自己 `typedef void (*sighandler_t)(int);` 不是废话，是保证示例在严格模式也能编译（对照 Q35 特性宏）
2. **信号设置继承规则**：
   - **fork**：子进程原样继承（handler/SIG_IGN/SIG_DFL 全照抄，因为复制了整个进程内存）
   - **exec**：已注册 handler **重置为 SIG_DFL**（代码段被替换、旧函数地址失效）；但 **SIG_IGN 保持忽略**——shell 借此把后台作业设为忽略 SIGINT/SIGQUIT（fork 后 exec 前设置），前台 Ctrl+C 不会误杀后台任务

## 十三、进程与线程总对比

### Q40 进程和线程有什么区别？

**一句话本质**：进程 = **资源分配**基本单位（独立地址空间）；线程 = **调度执行**基本单位（进程内的执行流）。比喻：进程是"车间"（独占地皮水电围墙），线程是车间里的"工人"，一个车间多个工人搬同一批货。

```
进程 A（独立车间）      单进程多线程（一个车间多个工人）
┌───────────────┐      ┌────────────────────────┐
│ 独立地址空间    │      │ 一个地址空间            │
│ 代码/堆/栈/fd │      │ 线程1 ─┐                │
│ ┌───────────┐ │      │ 线程2 ─┼─共享全局/堆/fd │
│ │ 线程(主)   │ │      │ 线程3 ─┘ 代码           │
│ └───────────┘ │      │ 栈各自独立              │
└───────────────┘      └────────────────────────┘
 互不相通靠 IPC           天然共享，靠锁同步
```

**核心对比**：

| 维度 | 进程 | 线程 |
|---|---|---|
| 本质 | 资源分配单位 | 调度执行单位 |
| 地址空间 | 各自独立（页表隔离） | 共享（代码/全局/堆/fd），只私有**栈、寄存器、errno、TLS** |
| 通信 | 必须 IPC（管道/mq/共享内存/信号量…Q17-36） | 直接读写共享变量，无需内核介入，但要加锁 |
| 崩溃影响 | 一个崩只死自己（强隔离） | **一个崩全组死**（段错误是进程级） |
| 切换开销 | 大（切页表 + TLB 失效） | 小（不切页表，只换栈和寄存器） |
| 创建开销 | fork 大（复制页表） | pthread_create 小 |
| 同步手段 | 进程间信号量/文件锁 | 互斥锁/条件变量/读写锁 |
| 健壮性/调试 | 高，可单独重启 / 较易 | 低，竞态死锁难调 |

**Linux 真相（加分点）**：内核没有真正"线程"，进程和线程都是同一 `task_struct`，区别只是 clone() 时共享什么：`pthread_create` → `clone(CLONE_VM\|CLONE_FILES\|CLONE_SIGHAND\|...)`（共享地址空间等）；`fork` → `clone(SIGCHLD)`（什么都不共享）。多线程准确叫"线程组"：`getpid()` = 组长 TGID，`gettid()` = 调度实体。多线程天然能上多核。

**选型经验**：监控/守护、业务模块隔离 → **进程**（崩溃重启不影响整机，Linux 服务基本多进程架构）；高频共享数据流水线（采集→处理→发送）→ **线程**（零拷贝）；FreeRTOS"任务"思维迁移 → 线程（RTOS 任务本质就是线程）。真实系统多混用：多进程做隔离 + 进程内线程池做并行。

## 十四、字符串输入与缓冲区大小

### Q41 terminate_test.c 里为什么是 malloc(101)？

**一句话本质**：`fgets` 的 size 参数**包含结尾的 '\0'**（最多读入 size-1 个字符），所以 `fgets(ans, 100, stdin)` 最少需要 100 字节缓冲——`malloc(101)` 是"想要 100 个字符再 +1 放 '\0'"的习惯性多算 1 个字节，无害但不精确。例程见 [线程处理/线程创建/terminate_test.c](线程处理/线程创建/terminate_test.c)（red_thread / white_thread 内）。

**匹配关系**：

| 写法 | 实际可输入字符 | 评价 |
|---|---|---|
| `malloc(100)` + `fgets(ans, 100)` | 99 个（99 字符 + '\0'） | ✅ 精确 |
| `malloc(101)` + `fgets(ans, 100)` | 99 个 | 多分配 1 字节，无害 |
| `malloc(101)` + `fgets(ans, 101)` | 100 个 | ✅ 这组才配套 |

**踩坑与建议**：

1. **小固定缓冲别 malloc**：本例只有 100 字节，线程栈上 `char ans[100];` 即可，还省掉 `free(ans)` 分支。动态分配留给大块/共享/变长内存。
2. **用 strdup 让库算大小**：同函数里 `strdup("...")` 内部自动 `strlen+1` 分配拷贝，和手写 `malloc(101)` 形成对比——"需要多大"尽量交给库，别自己 +1。
3. **超长输入会拆行**：输入超过 99 字符时 fgets 只取前 99 个，剩余留在 stdin 缓冲，下一轮 fgets 接着读，可能永远匹配不上 `ans[0] == code`。整行输入用 `getline()`（自动扩容）。
4. **多线程别抢 stdin**：两个线程同时 `fgets(stdin)` 会共享同一 fd、顺序无保证，真实项目输入要收口到单线程。

### Q42 strdup 是干什么的？为什么 terminate_test.c 里要用它？

**一句话本质**：`strdup(s)` = "自动算大小的 malloc + 拷贝"——在堆上分配 `strlen(s)+1` 字节并完整复制字符串（含 '\0'），返回新指针，**调用者必须 free()**。原型 `char *strdup(const char *s);`（`<string.h>`，POSIX 扩展，Linux glibc 默认可用）。例程见 [线程处理/线程创建/terminate_test.c](线程处理/线程创建/terminate_test.c) 第 33/65 行。

**实现等价于**（对比 Q41 的 `malloc(101)`——大小让库算，不用手动 +1）：

```c
char *my_strdup(const char *s) {
    size_t n = strlen(s) + 1;   // 字符数 + 1 个 '\0'
    char *p = malloc(n);
    if (p) memcpy(p, s, n);     // 一次拷贝全部
    return p;                   // 失败返回 NULL（内存不足）
}
```

**为什么这里必须 strdup**：

- `result->p` 要作为线程返回值传给 main，由 main 统一 `free(result->p)` + `free(result)`。
- 若直接赋**字符串字面量** `"红玫瑰独自去了纽约.\n"`：字面量存在只读数据段，指针传回 main 本身安全，但 main 里 `free(red_result->p)` 会**段错误**——free 非 malloc 返回的指针是 UB。
- 所以必须 strdup 拷一份到堆上，"谁 malloc 谁 free" 归属才清晰（另一方案：main 约定字面量不 free，约定脆弱）。

**拷贝方式对比**：

| 方式 | 大小 | 特点 |
|---|---|---|
| `malloc(strlen+1)` + `strcpy` | 手动算 | 容易忘 +1 / 算错 |
| `strdup` | 自动 | 记得 free；失败返 NULL |
| `strndup(s, n)` | 手动上限 | 截断拷贝场景用 |
| 直接返回字面量 | 0 | 只读不能 free，靠约定 |

**两个坑**：`strdup(NULL)` 内部调 strlen(NULL) 直接段错误；strdup 是 POSIX 函数而非 ISO C 标准函数，纯 C 跨平台移植注意，Linux 下无影响。

## 十五、pthread_join 返回值（void ** 出参）

### Q43 pthread_join 第二参数为什么要写 (void **)&red_result？

**一句话本质**：`void **retval` 是**出参槽位的地址**——库要把线程退出值（一个 `void *`）写进我们准备的变量，所以传变量的地址；我们的变量是 `Result *`，取地址得到 `Result **`，而 C 不允许 `Result **` 隐式转 `void **`，所以要显式 cast。例程见 [线程处理/线程创建/terminate_test.c](线程处理/线程创建/terminate_test.c) 第 90/96 行。

```c
// 线程侧：退出时交出一个 void* 值
pthread_exit((void *)result);

// 库内部做的事（概念示意）：把值写进 retval 指向的变量
*retval = 线程退出值;             // *retval 类型是 void*

// 我们提供的"槽位"：
Result *red_result;                              // 接收变量（类型 Result *）
pthread_join(pid_red, (void **)&red_result);     // 取地址→Result **，强转 void **
// join 内部展开 ≈ *((void **)&red_result) = (void *)result;
//                 ≈ red_result = (Result *)result;   ← 主线程拿到了值
```

**类比**：`scanf("%d", &x)`——函数想改调用者的变量，只能传它的地址。这里"接收变量"是 `Result *`，库写的是 `void *`，所以槽位地址类型是 `void **`。

**为什么必须强转**：C 只保证 `T *` → `void *` 隐式转换，**不保证 `T **` → `void **`**，直接传 `&red_result` 会报 `incompatible pointer types`。`&red_result` 指向的内存单元本质就是"存指针的地方"（与 `void *` 同大小），cast 只是让类型对得上。

**更规范的类型安全写法**（void * 中转，cast 落在转回处）：

```c
void *tmp = NULL;
pthread_join(pid_red, &tmp);        // 天然匹配 void **，无强转
Result *red_result = (Result *)tmp; // 显式转回自己的类型
```

**延伸**：`red_result` 初始化为 NULL 是有意义的——join 失败返回错误码时不赋值，NULL 保证不会变野指针（本例没查返回值，假设成功）；`pthread_create` 的第一个参数 `&pid_red` 同样是出参（成功时写出线程 ID，类型 `pthread_t *`）。

## 十六、线程取消（deferred 取消点）

### Q44 pthread_cancel_deferred_test.c：线程为什么死在 sleep(1)？"After Cancelled" 为什么不打印？

**一句话本质**：`pthread_cancel` 只**发送取消请求**，默认 **deferred（推迟）** 类型下请求先挂起，直到目标线程执行到**取消点函数**才真正终止——本例取消请求在 `sleep(1)`（取消点）处生效，后面的 printf 永远执行不到。例程见 [线程处理/线程控制/pthread_cancel_deferred_test.c](线程处理/线程控制/pthread_cancel_deferred_test.c)。

**时间线**：

```text
main:  pthread_create → pthread_cancel(请求已发出) ────────→ pthread_join
task:  printf → printf → sleep(1)【取消点，请求在此生效，线程终止✝】
        "After Cancelled" 不会打印（除非从未收到请求）
```

**取消点速查**：

| 代码 | 是否取消点 | 说明 |
|---|---|---|
| `printf` | ❌ | 纯 stdio 输出，挂起请求不会生效 |
| `sleep`/`nanosleep`/`read`/`write`/`open`/`poll`/`wait` 等阻塞系统调用 | ✅ | 大多天生是取消点（全表 `man 7 pthreads`）|
| `pthread_testcancel()` | ✅ 无条件 | 无挂起请求→立即返回；有→当场终止。给"纯计算无系统调用"的线程用的兜底取消点 |

**要点**：
1. `pthread_cancel` 返回值只代表"请求发送成功"，不代表线程已死（呼应 API.c 注释）。
2. 纯计算/printf 循环的线程在 deferred 模式下永远等不到取消点，必须手动 `pthread_testcancel()`。
3. main 用 `res == PTHREAD_CANCELED` 判断线程是否被取消——`PTHREAD_CANCELED` 是特殊哨兵值 `((void *)-1)`，是判断取消完成的唯一可靠方式；本例 `void *res` + `&res` 就是 Q43 的"更规范写法"。
4. 若取消请求来得太晚（线程已过 sleep/testcancel 正常返回），join 拿到 NULL，走 else 分支——理论上存在这个竞态，本例子 main 立即 cancel，sleep(1) 足够长，结果基本确定。

### Q45 PTHREAD_CANCEL_DEFERRED 和 PTHREAD_CANCEL_ASYNCHRONOUS 有什么区别？

**一句话本质**：两者决定**取消请求挂起后何时真正生效**——DEFERRED（默认）等到线程执行**取消点函数**才死；ASYNCHRONOUS 请求尽快生效，理论上任意指令处都可能被终止。分别对应 API.c 里 `pthread_setcanceltype` 的两个取值。

**对比**：

| | PTHREAD_CANCEL_DEFERRED（默认） | PTHREAD_CANCEL_ASYNCHRONOUS |
|---|---|---|
| 生效时机 | 挂起，到取消点才终止 | 尽快生效，任意指令都可能死 |
| 可预测性 | 高：只死在可控的干净位置 | 低：任何时刻都可能 |
| 安全性 | 安全，主流用法 | 危险：可能死在持锁 / malloc 中途 |
| 场景 | 绝大多数应用（Q44 例程） | 线程陷纯计算又要求及时响应；极少用 |

**为什么 ASYNCHRONOUS 危险**：

```c
pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
pthread_mutex_lock(&mutex);   // 刚拿锁就被取消 → 锁永不释放 → 他线程死锁
p = malloc(100);              // 刚 malloc 就被取消 → 指针没记下 → 泄漏
pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, NULL);  // 用完立刻切回
```

POSIX 忠告：async 只在"不执行非取消安全操作"的短时段临时开启，用完立即切回。

**与取消状态的正交关系（2×2）**：`setcancelstate`（enable/disable）管开关，`setcanceltype` 管生效风格：

| 状态 \ 类型 | DEFERRED | ASYNCHRONOUS |
|---|---|---|
| ENABLE | 挂起到下个取消点生效 | 请求尽快生效 |
| DISABLE | 一直挂起，重新 ENABLE 后按类型处理 | 同左：禁用期间请求都不生效 |

`setcancelstate(DISABLE)` 用于临界区防"干到一半被杀"，配合锁使用。

**Linux 实现内幕（加分点）**：NPTL 用实时信号 SIGCANCEL 传取消请求——deferred 模式下信号处理器只**置取消标志**，线程走到取消点再检查；async 模式下**当场执行退出**。这就是"async ≈ 随时可能死"的机制根源，glibc 也不保证 malloc 等库函数对 async 取消安全。

### Q46 pthread_cancel_async_test.c：async 取消下子线程停在哪？

**一句话本质**：**没有固定停点**——停在哪由 main 发取消请求与子线程切 async 的竞态决定。实测 8 次出现两种死法：6 次死在 `pthread_setcanceltype` 切换瞬间（"Working..." 没打印），2 次死在 printf/sleep 间任意点。例程见 [线程处理/线程控制/pthread_cancel_async_test.c](线程处理/线程控制/pthread_cancel_async_test.c)。

**实测输出（8 次）**：

```text
run 1,2,5,6,7,8 → Thread started / Thread was canceled        （6 次）
run 3,4         → Thread started / Working... / Thread was canceled  （2 次）
run 全部        → 没有一次出现 "After Cancelled"
```

**两种死法的竞态分析**：

| | 情形 A（6/8） | 情形 B（2/8） |
|---|---|---|
| 时序 | cancel 先到，线程还没执行到 setcanceltype（仍为默认 deferred）→ 请求挂起；第 9 行切 ASYNC 的瞬间生效 | 线程已先跑过第 9 行（async 生效），cancel 后到 |
| 停点 | 死在 `pthread_setcanceltype` 调用处/刚返回处，"Working..." 打不出 | 任意点：printf 返回后 / sleep 中……随机 |
| 原因 | NPTL 中 deferred 屏蔽 SIGCANCEL 信号，async 切换时解除屏蔽 → 早已挂起的信号当场投递 | 信号随到随死 |

**对比 Q44（deferred）**：deferred 固定死在 `sleep(1)`（第一个取消点），可预判；async 停点随机，只能靠实测统计——正是 Q45 说"可预测性低、危险"的直观证据。

**验证方法**：在 main 的 `pthread_cancel` 前加 `sleep(2)`，取消请求晚于线程全部工作到达 → 线程正常跑完，打印 "After Cancelled"，join 拿到 NULL 走 else 分支。

## 十七、读写锁 API 报错：特性测试宏 + 手抄头文件冲突

### Q47 pthread_rwlockattr_t 报错"未识别标识符"是怎么回事？

**一句话本质**：两层原因叠加。① 读写锁一族（rwlock_t / rwlockattr_t / rwlock_* 函数）是 **XSI（UNIX98）扩展**，glibc 把它们整体藏在特性测试宏 `__USE_UNIX98`/`__USE_XOPEN2K` 后面，用严格 C 标准（`-std=c11`，未定义 `_XOPEN_SOURCE`/`_GNU_SOURCE`）编译时宏不生效、类型"消失"；② 速查文件 [线程处理/线程同步/API.c](线程处理/线程同步/API.c) 手抄 typedef 时只抄了 `pthread_rwlock_t`、漏抄了 `pthread_rwlockattr_t`，且整份文件"include 系统 `<pthread.h>` + 又手抄一遍定义"，系统头无防重定义 guard，任何标准下都编不过——文件定位为**速查笔记，不参与编译**。

**复现与对照（实测 `gcc -fsyntax-only`）**：

| 编译方式 | 报错 | 原因 |
|---|---|---|
| 默认（gnu 模式） | `API.c:8:3: conflicting types for 'pthread_mutex_t'` | gnu 模式特性宏生效，rwlockattr_t 系统已声明 → 只剩手抄定义与系统头撞车 |
| `-std=c11`（严格模式） | 上述冲突 + `API.c:52:66: unknown type name 'pthread_rwlockattr_t'` | 严格模式关闭扩展宏 → 整个 rwlock 家族在系统头里"消失" |

**解答**：

1. **特性测试宏机制（主因）**：glibc 头文件里，读写锁全部声明在
   ```c
   #if defined __USE_UNIX98 || defined __USE_XOPEN2K   // pthread.h:962 函数 / pthreadtypes.h:83 类型
   ```
   之后。`__USE_UNIX98`/`__USE_XOPEN2K` 由 `<features.h>` 根据编译模式自动定：
   - 默认 / `-std=gnu*`（非严格）→ 自动启用 `_DEFAULT_SOURCE` → 宏生效；
   - `-std=c11` 这类**严格 ANSI** 模式 → 只有用户显式定义 `_XOPEN_SOURCE`、`_POSIX_C_SOURCE`、`_GNU_SOURCE` 等才生效，否则扩展 API 全部不可见。
   对比：mutex 家族不报 unknown 是因为它是 POSIX 基础部分，声明范围比 XSI 扩展广，严格模式下仍可见——于是只剩"手抄重复定义"的冲突。

2. **文件漏抄 rwlockattr_t**：系统头里 `pthread_rwlock_t` 与 `pthread_rwlockattr_t` 是两个独立 typedef（见 pthreadtypes.h:83 起），API.c 抄了前者漏了后者，严格模式下失去唯一兜底来源。

3. **结构性矛盾**：`#include <pthread.h>` 后再手抄 typedef/函数原型，等于重复定义系统已声明符号（glibc 对 `pthread_mutex_t` 等无 `#ifndef` 防重 guard，已 grep 确认）→ 任何模式下必报 conflicting types。两头堵：include 则重复定义，不 include 则 `struct __pthread_mutex_s`、`__SIZEOF_PTHREAD_*` 等 glibc 私有符号无来源。

**延伸（正确姿势）**：

- **写可运行例程**：`#include <pthread.h>` 后直接调用 API，编译 `gcc -pthread xxx.c`（默认 gnu 模式即可），同目录 `mutex_test.c` 就是这么写的；**不要手抄系统头里的定义**。
- **必须用严格 ISO 标准时**：编译加 `-D_XOPEN_SOURCE=700`（rwlock 要求 ≥500，700 = SUSv4 全集），或源文件最顶部（任何 include 之前）`#define _GNU_SOURCE`。
- **VSCode（cpptools）默认按严格 c11 做 IntelliSense**，会误报此类错误：已在 `.vscode/c_cpp_properties.json` 将 `cStandard` 设为 `"gnu17"`，并把 API.c 加入 `excludePath`（速查笔记不参与编译）。
- **关联 Q35**：`CLOCK_REALTIME 未定义` 与本问题同族——都是 glibc 把扩展 API 挡在特性测试宏后面，按报错去系统头里 grep 声明的 `#if` 行即可快速定位。

## 十八、线程同步对象：静态初始化 vs 动态初始化

### Q48 同步锁的静态初始化和动态初始化有什么区别？

**一句话本质**："静态/动态初始化"说的是**同步对象**（mutex/rwlock/cond），不是线程本身（线程只有 `pthread_create` 一种出生方式）。静态初始化 = 定义处赋宏常量（`PTHREAD_RWLOCK_INITIALIZER` 等），编译期就绪、零调用、只支持默认属性；动态初始化 = 运行期调 `pthread_*_init()`，可传自定义属性、可查错误码、适用堆对象、配 destroy。例程 [线程处理/线程同步/rwlock_test_writer_unlock.c](线程处理/线程同步/rwlock_test_writer_unlock.c) 第 21 行用的是动态初始化。

**两种写法对比**：

```c
// 静态：定义处直接初始化，之后不再调 init
pthread_rwlock_t rwlock = PTHREAD_RWLOCK_INITIALIZER;

// 动态：对象先定义，运行期再初始化（attr=NULL 即默认）
pthread_rwlock_t rwlock;
pthread_rwlock_init(&rwlock, NULL);   // 返回值可查错；与 destroy 成对
```

| | 静态初始化 | 动态初始化 |
|---|---|---|
| 默认属性 | ✅ | ✅ |
| 自定义属性（递归锁/错误检查锁） | ❌ | ✅ |
| 全局 / static 对象 | ✅（推荐） | ✅ |
| malloc 的堆对象 | ❌ | ✅ |
| 错误处理 | 无（编译期常量） | 检查返回值 |
| destroy | 不需要 | 建议成对（可销毁后重 init） |

**要点与坑**：

- Linux glibc（NPTL）下 `PTHREAD_*_INITIALIZER` 展开为全 0，与 `= {0}` 等价，但**别依赖**——可移植写法用宏（其他平台宏可能非全 0）。
- 对已初始化好且被使用的锁**重复 init 是 UB**，不是幂等操作。
- 全局锁常用静态初始化：省一次 init 调用、无"在首次使用者前完成 init"的顺序顾虑。
- 嵌入式技巧：函数内 `static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;` 实现"只初始化一次 + 懒加载"，免用 `pthread_once`。
- 若必须"运行时才知道要不要初始化/初始化几次"，动态初始化 + `pthread_once()` 是经典搭配。

**延伸**：只有默认属性才能静态初始化；想要 `PTHREAD_MUTEX_ERRORCHECK`（重复加锁报 EDEADLK 而非死锁）这类调试属性，必须动态 init + `pthread_mutexattr_settype`。

## 十九、IPC 共享内存再探：ftruncate 大小 = sizeof(int)（unnamed_sem_bin_process_condition.c）

### Q49 ftruncate(value_fd, sizeof(int)) 在调整什么？

见 [线程处理/线程同步/unnamed_sem_bin_process_condition.c](线程处理/线程同步/unnamed_sem_bin_process_condition.c) 第 14 行。**一句话：把 `value_fd` 指向的共享内存对象大小改成 `sizeof(int)` = 4 字节，让它"正好放得下一个 int"**——ftruncate 的完整语义（能扩能缩、新建对象初始为 0、越界访问 SIGBUS）已在 **Q27** 记过，这里只补本例的三个新看点。

```c
int ftruncate(int fd, off_t length);   // 单位是字节；成功返 0，失败返 -1（如 EBADF: fd 无效）
```

- **标准三步顺序**：`shm_open(O_CREAT)`（新建对象大小 0）→ `ftruncate`（先扩到目标大小）→ `mmap`（再映射，映射区内访问才不越界）。ftruncate 必须在 mmap 前、且必须用 fd——所以也不能像 Q28 例程那样先 close 再映射。
- **为什么写 `sizeof(int)` 而不写 `4`**：第二参数单位是字节，`sizeof(int)` 表达意图"放一个 int"，将来类型一改（如 int → long）大小跟着对，可读性也强。
- **与 Q27 例程 [IPC/共享内存/shared_memory.c](IPC/共享内存/shared_memory.c) 的对照**——同套路，两个允许的不同写法：

| 环节 | shared_memory.c（Q27/28） | 本例 |
|---|---|---|
| 共享内容 | 100 字节的文本区 | 一个 int（4 字节） |
| close(fd) 时机 | fork **前**：门票用完即扔，映射独立于 fd 存在 | munmap **后**：父子都持有 fd 副本（fork 复制 fd 表），父显式 close、子退出由内核回收——同样合法 |

- **shm_unlink 只在父进程调一次**（第 52 行 `if (pid > 0)`）：删名字删一次就够；子进程只做 munmap + close，不重复 unlink。
- **隐患——这正是该例程收进"线程同步"目录的原因**：父子都执行 `tmp = *value + 1; sleep(1); *value = tmp;`，两次"读旧值"几乎同时发生在 sleep 前，最终 `*value` 大概率是 **1 而不是 2**。`sleep(1)` 只能把写操作错开，无法把"读-算-写"三步串行化——这是典型的**丢失更新（lost update）**竞争。

**延伸**：解决丢更新要么让"读-改-写"原子化（原子指令），要么互斥——但注意**普通 pthread mutex 只在进程内有效**，跨进程（本例的父子）要用 `sem_init(..., pshared=1, ...)` 的无名信号量放进这块共享内存，或进程间锁；这正是信号量系列例程要解决的事。

## 二十、无名信号量：`sem_t` 对象 + `&` vs `sem_t *` 指针

### Q50 能写成 `sem_t *unnamed_sem;` 然后 `sem_wait(unnamed_sem)` 吗？

可以——`sem_wait` 收的本就是指针，见 [线程处理/线程同步/unnamed_sem_bin_thread.c](线程处理/线程同步/unnamed_sem_bin_thread.c) 第 11 行。**一句话本质：`&unnamed_sem` 只是"取对象地址再传"，和指针写法语义完全相同；但裸声明 `sem_t *p;` 只造了一个指针变量、没造信号量对象，解引用未初始化指针 = UB/段错误**。关键不是"用不用指针"，而是"指针指向的对象从哪来"。

```c
int sem_wait(sem_t *sem);   // 参数本来就是指针；init / post / destroy 同签名
```

| 对象放哪 | 写法 | 适用场景 |
|---|---|---|
| 全局/静态数据区 | `sem_t s;` → `sem_wait(&s)` | 同进程内同步，**最简推荐** |
| 堆 | `sem_t *p = malloc(sizeof(sem_t));` | 动态创建、数量运行时才定 |
| 共享内存（mmap） | `sem_t *p = mmap(...MAP_SHARED...)` | **跨进程，唯一必须指针的场合** |

**为什么跨进程必须放共享内存**：fork 后父子各有独立地址空间，各自声明一个 `sem_t` 就是**两份互不相干的对象**（写这个、读那个，互不同步）；而 mmap 出的虚拟地址虽不同，指向的却是同一块物理内存里**同一个**信号量：

```c
sem_t *sem = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE,
                  MAP_SHARED | MAP_ANONYMOUS, -1, 0);   // 匿名共享内存
sem_init(sem, 1, 1);   // pshared=1：允许跨进程使用
```

**要点与坑**：

- `sem_init` / `sem_wait` / `sem_post` / `sem_destroy` 必须都操作**同一个指针**；用 `&` 写法时"同一个"由对象本身保证，指针写法要靠自己保证别指向两个地方。
- 无名信号量没有静态初始化宏（不像 mutex 有 `PTHREAD_MUTEX_INITIALIZER`），对象定义出来后必须 `sem_init` 才算就绪——定义在全局也不行。
- 线程同步例程保持"对象 + `&`"最干净：省一次 malloc、没有野指针风险；等写进程间无名信号量例程时自然切换成指针 + mmap。

**延伸**：mutex 家族和信号量 API 全部是"传对象地址"，设计上就是为了兼容"对象住在共享内存/堆"的场景——这也是 pthread 同步对象几乎都能放进 shm 做进程间同步的原因（mutex 还要配 `PTHREAD_PROCESS_SHARED` 属性，而 `sem_init` 一个 `pshared` 参数就搞定）。

## 二十一、计数信号量控制线程执行顺序（生产者-消费者）

### Q51 unnamed_sem_count_thread.c 是怎么控制线程执行顺序的？

见 [线程处理/线程同步/unnamed_sem_count_thread.c](线程处理/线程同步/unnamed_sem_count_thread.c)。**一句话本质：信号量 = "计数器 + 等待队列"——`sem_wait` 计数减 1、为 0 就睡；`sem_post` 计数加 1、唤醒一个睡着的。控制顺序 = 给每个线程一扇"只有对方能开"的闸门，初始值决定谁先跑**。

```c
sem_init(empty, 0, 1);   // empty：生产者的闸门，初始 1 → 生产者先开工
sem_init(full,  0, 0);   // full ：消费者的闸门，初始 0 → 消费者起步必被挡住
```

| 信号量 | 初始值 | 谁 `sem_wait`（等它） | 谁 `sem_post`（开它） |
|---|---|---|---|
| `empty` | 1 | 生产者：等"缓冲区有空位" | 消费者：消费完归还空位 |
| `full` | 0 | 消费者：等"数据已就绪" | 生产者：生产完交数据 |

**执行时序推演**（两把闸门互为对方开门）：

```
t0    empty=1, full=0
P: wait(empty) 成功(1→0) → 生产 → post(full)(0→1)      ← 第 1 轮生产
C: wait(full) 刚才阻塞着，被唤醒(1→0) → 消费 → post(empty)(0→1)
P: wait(empty) 放行(1→0) → 生产 → post(full)(0→1)      ← 第 2 轮生产（必然晚于 C 第 1 轮）
C: ...
```

最终严格 **P₁ C₁ P₂ C₂ P₃ C₃ ……** 交替：

- 消费者第 1 轮**必然晚于**生产者第 1 轮：`full` 初始 0，消费者一 `wait` 就睡，直到生产者 `post(full)` 才被唤醒；
- 生产者第 2 轮**必然晚于**消费者第 1 轮：`empty` 被消费者 post 回 1 才放行下一轮。

**可提炼规则**：让 X 必须在 Y 完成之后执行 → Y 完工时 `post(X 的闸门)`，X 的闸门初始值设 0。

**要点与坑**：

- `sleep(1)` **不参与排序**，只是放慢节奏方便看打印；删掉 sleep 交替顺序依然严格——顺序由"初始值 + wait/post 配对"决定。
- 本例缓冲区容量 = 1，`empty`/`full` 只在 0/1 间跳，等于把计数信号量当**二元**用；真正体现"计数"要配 N 槽环形缓冲区，`empty` 初始 N，生产者可连产 N 份不必逐份等。
- 与"互斥用法"的区别：互斥是**同一线程** wait/post 成对包住临界区；顺序控制是**跨线程配对**——A wait 的锁由 B post（反过来也是），本质是"单向通行证"。
- 顺手一提：`rand_num()` 把 `srand(time(NULL))` 放函数里每轮重设种子，若两轮落在同一秒会得到相同伪随机数——种子应在 `main` 里设一次。

**延伸**：把同一模式套到进程间，就是生产者-消费者的进程版：两个 sem 放进共享内存 + `sem_init(..., pshared=1, ...)`（Q50），生产/消费的共享数据也放 shm——本例只是把"线程间"换成"进程间"，闸门逻辑一字不改。

## 二十二、GLib 线程池（glib.h / 任务参数 / 编译配置）

### Q52 API_2.c 里为什么会有 `#include <glib.h>`？

见 [线程处理/线程同步/API_2.c](线程处理/线程同步/API_2.c) 第 121 行。**一句话本质：第 121 行起手抄的是 GLib 线程池 API（GThreadPool/GFunc/gpointer…），这些类型既非 C 标准也非 POSIX，只能靠 include GLib 的头文件拿到定义；而 pthread 只提供线程原语、不提供"线程池"这种高层设施**。三层原因：

**① 直接目的——让类型可见**：去掉这行，`GThreadPool` 等类型名编译器一个都不认识，报 `unknown type name 'GThreadPool'`。

**② 为什么线程池要到 GLib 找**：

| | pthread（POSIX 标准） | GLib |
|---|---|---|
| 层级 | **原语**：create/join/mutex/cond/sem，自己组装 | 现成设施：线程池、任务队列、事件循环 |
| 线程池 | ❌ 标准里没有 | ✅ `g_thread_pool_*` 系列 |
| 底层 | —— | 内部仍是 pthread_create |

"线程池"（预建线程 + 任务队列 + 自动分发）是应用层组合概念，POSIX 没定义，所以要么手写、要么用现成库——GLib 是常见现成选择。

**③ glib.h 是 GLib 的"总头文件"**：公开 API 分布在几十个子头（线程池在 `gthreadpool.h`），`glib.h` 一条引入全部，用户不必记子头，惯例就是 include 它。

**④ 放本文件里的语法动机（呼应 Q17）**：API.c 的教训是手抄 typedef 与系统头重复定义冲突；API_2.c 改为**先 include 真实系统头借用类型、只手抄函数原型**——C 允许完全一致的原型重复声明，不冲突，笔记真要编译也过。GLib 组同理：类型全来自真头，笔记只补原型 + 注释。

**要点与坑**：

- 本机没装 GLib 开发包（`/usr/include/glib-2.0/` 不存在、pkg-config 未装），makefile 也无 API.c/API_2.c 编译目标——该文件定位仍是"速查笔记，不编译"（同 Q17）。
- 将来真编 glib 例程：Ubuntu 装 `libglib2.0-dev`；编译链接必须用 `pkg-config --cflags --libs glib-2.0` 提供 `-I` 路径（glib.h 不在默认搜索路径）与 `-lglib-2.0`。

**延伸**：`include` 行在速查文件里兼作"来源标注"——看到 `<glib.h>` 就知道这批 API 的 man 页要去 GLib 文档找，而不是查 pthread 或 libc；这与每个 include 都顶在最前面、注释里写清分组的作用一致。

### Q53 报"无法打开源文件 glib.h"，怎么解决？

**一句话本质：glib.h 已经装好（libglib2.0-dev），但它不在 gcc 默认搜索路径里——编译/链接要补 `-I` 头文件目录 + `-lglib-2.0` 链接库，而这套参数正是 `pkg-config --cflags --libs glib-2.0` 的输出；VS Code IntelliSense 不读 makefile，只认 `c_cpp_properties.json` 的 includePath，两处都要配**。

**实际位置（Ubuntu 22.04，路径与架构相关）**：

| 文件 | 位置 | 谁需要 |
|---|---|---|
| `glib.h` 总头文件 | `/usr/include/glib-2.0/glib.h` | 编译期 -I |
| `glibconfig.h`（架构配置，被 glib.h 内部 include） | `/usr/lib/x86_64-linux-gnu/glib-2.0/include/glibconfig.h` | 编译期 -I |
| `libglib-2.0.so` | 默认库路径内 | 链接期 -lglib-2.0 |

**踩坑点**：

- makefile 用反引号 `pkg-config --cflags --libs glib-2.0` 是**通用正解**：本机装有 pkg-config 0.29.2，`/usr/lib/x86_64-linux-gnu/pkgconfig/glib-2.0.pc` 在位，输出即 `-I/usr/include/glib-2.0 -I/usr/lib/x86_64-linux-gnu/glib-2.0/include -lglib-2.0`；没装 pkg-config 的机器才需写死这两段。
- **方法论教训**：判断软件装没装要用 `command -v <工具>` + `dpkg -l | grep <包>` 交叉验证；单次受限 shell 里报 "command not found" **不能当"未安装"的证据**——曾据此误判本机无 pkg-config，差点把 makefile 的通用写法改成写死路径（已还原）。
- VS Code 的 IntelliSense 不读 makefile，只认 `.vscode/c_cpp_properties.json` 的 `includePath` → 把 pkg-config 输出的两个 `-I` 目录加进 includePath（加后需重新解析）才消掉红线。
- `-I` 只管编译期找头文件；**链接期**还需要 `-lglib-2.0`（.so 在默认库路径，故无需 -L）。

**验证**：`make thread_pool_test` → 编译、运行（5 个工作线程轮流执行 10 个任务，打印交错即线程池在并发跑）、自动删除可执行文件，三步全通。

**延伸**：glib 系（glib/gobject/gio）、gtk 等第三方库的头文件几乎都装在 `/usr/include/<库名>-<版本>/` 这种**非默认路径**，这是发行版的规范——因此"第三方库 = 装 dev 包 + pkg-config 提供 -I/-l"要形成肌肉记忆，与 libc/pthread 这种默认路径系统库形成对照。

### Q54 `int task_num = *(int *)data;` 在做什么？

见 [线程处理/线程同步/thread_pool_test.c](线程处理/线程同步/thread_pool_test.c) 第 16 行。**一句话本质：把 void\* 形式的任务载荷指针还原回 int\* 并解引用取值——`data` 是 push 进池的任务指针，类型还原 + 解引用 + 拷贝，是"void\* 传递参数"回调约定的常规解码步骤**。

```c
int task_num = *(int *)data;
//              ↑③   ↑②   ↑①
```

| 层 | 代码 | 含义 |
|---|---|---|
| ① | `data` | `gpointer` = `void *`，携带任务的地址（main 里 `g_thread_pool_push(pool, tmp, NULL)` 的 `tmp`） |
| ② | `(int *)data` | 强转回装箱时的类型 int\*：void\* 能存任何地址但**不能直接解引用**，先还原"看待方式"（地址值不变） |
| ③ | `*(int *)data` | 解引用取 int **值**，存入局部变量 |

**为什么必须这么绕（三条原因）**：

| 疑问 | 答案 |
|---|---|
| 为什么不直接传编号 int？ | `gpointer` 是 `void *`，**只能携带地址**——int 是值类型装不进指针，必须先"装箱"：malloc 一块 + 写入 + 传地址（例程 main 第 22-24 行） |
| 为什么不能传 `&i`（循环变量地址）？ | `&i` 是**栈上同一个**地址且值每轮都变：10 个任务拿到的全是指向同一块、内容还在变的地址 → 全读到最后值。每轮 `malloc` 一份，任务各自独立（线程传参经典坑） |
| 为什么在任务函数里 `free(data)`？ | push 后所有权移交线程池，main 不再碰；worker 执行完负责释放——装箱内存的"谁消费谁释放"闭环 |

**对照**：与 `pthread_create(..., void *arg)` + 回调里还原类型是同一套 void\* 约定——回调/任务函数收到的永远是指针，具体类型自己还原。分两步的等价写法更清晰：

```c
int *num = (int *)data;   // 还原类型
int task_num = *num;      // 取值
free(num);                // 释放装箱内存
```

**延伸**：类型解读顺序口诀——从内向外：`*(int *)data` 读作"先把 data 当作 int\*（看括号内），再取它指向的值（看外层 \*）"。void\* 只做"搬运工"，类型信息在装箱（写）与拆箱（读）两端各显式转换一次，这是 C 里传递异构数据的通用手法。

## 二十三、socket API 速查文件：手抄结构体与系统头冲突

### Q55 [socket_test/API.c](socket_test/API.c) 报了一堆错（struct sockaddr 重定义、in_port_t 未知、accept/connect 类型冲突），怎么修？

**一句话本质：这是"只供阅读的 API 速查笔记"与"系统头文件"撞车——手抄的 `struct sockaddr`、`struct sockaddr_in`、`struct in_addr`、`socklen_t` 系统头里早已定义（重复定义必报错），后两个还依赖未包含的 `<netinet/in.h>`/`<stdint.h>`；accept/connect 的"类型冲突"是 struct sockaddr 重定义连带产生的假象。用 `#if 0 ... #endif` 把重复定义圈起来（保留阅读、不参与编译）即可，`gcc -Wall -Wextra -c` 实测通过且无警告**。

**报错逐条对照**：

| 报错 | 根因 |
|---|---|
| `redefinition of 'struct sockaddr'` | `<sys/socket.h>` 经 `bits/socket.h:180` 已定义该结构，文件第 111 行又抄了一遍 |
| `unknown type name 'in_port_t'`、`field 'sin_addr' has incomplete type`、`unknown type name 'uint32_t'` | 手抄的 `sockaddr_in`/`in_addr` 依赖 `<netinet/in.h>`、`<stdint.h>`，文件没 include；且 C 要求**结构体成员类型必须完整**，`in_addr` 在定义前使用 → incomplete type |
| `expected ';' before 'unsigned'`、`'__socklen_t' redeclared as different kind of symbol` | 第 153 行的 `__STD_TYPE`/`__U32_TYPE` 是 glibc 内部宏：`__STD_TYPE` 在 `bits/types.h:226` 已被 `#undef`，而本文件第 155-156 行才 `#define`——**预处理器只认出现在使用之前的宏**，所以它被当成未知标识符；`__socklen_t` 也已由系统 typedef 过 |
| `conflicting types for 'accept' / 'connect'` | 由 `struct sockaddr` 重定义连带引发（同文件靠前的 `bind` 声明在重定义之前，所以没报）。实测：只 include 系统头、单独手抄这些函数原型**完全合法**，没有冲突 |

**修复方式**（速查文件定位：注释照常看，违规定义不编译）：

```c
#if 0  /* 仅供阅读：系统头文件已定义，重复定义会报错 */
struct sockaddr { ... };
#endif
```

- `struct sockaddr` 单独包一段；
- `struct sockaddr_in` → `struct in_addr` → `socklen_t` typedef 整段包一段；
- 顺手删掉注释里嵌套的 `/*`（`/* 互联网地址*/` 在外层注释内部会触发 `-Wcomment`）。

**验证**：`gcc -Wall -Wextra -c API.c` → 编译通过，0 错误 0 警告。

**延伸**：

- C 允许**完全一致**的函数原型重复声明（所以 include 系统头后再手抄 `int bind(...)` 不冲突，见 Q52 的 API_2.c 写法）；但**结构体 tag 一律不能重复定义**，typedef 重定义到同一类型也仅在 C11 起才允许——所以头文件只能"借用"、不能"重抄"。
- glibc 的 `__STD_TYPE` 是 `bits/types.h` 内部临时宏，文件末尾就 `#undef`，属于实现细节，用户代码永远不要引用。
- 速查笔记与可编译例程要分开对待：若文件真要参与编译，正确姿势是**删掉手抄的结构体/typedef，只保留函数原型 + man 风格注释**；用 `#if 0` 则是"要阅读但不想维护"时的折中。

## 二十四、多行宏的续行符

### Q56 [socket_test/single_conn_server.c](socket_test/single_conn_server.c) 的 `handle_error` 宏报 `data definition has no type`、`conflicting types for 'perror'`、`expected declaration at end of input`，怎么回事？

**一句话本质：多行宏靠行尾反斜杠 `\` 续行，宏体中间的空行没有 `\`，预处理到空行处就认为宏定义结束了——`#define` 实际只包含到 `{` 那一行，后面的 `perror(cmd);`、`return -1;`、`}` 掉到文件作用域，变成普通代码，才引发"无类型的数据定义 / 与 `perror` 原型冲突 / 函数体外 `return` / 文件末尾括号不匹配"这一串连锁报错**。

**错误写法**（空行截断，`cat -A` 可看到行尾没有 `\`）：

```c
#define handle_error(cmd, result)   \
    if (result < 0)                 \
    {                               \

        perror(cmd);                \

        return -1;                  \
    }
```

**正确写法**（宏体内每行都要以 `\` 结尾，空行也不例外）：

```c
#define handle_error(cmd, result)   \
    if (result < 0)                 \
    {                               \
        perror(cmd);                \
        return -1;                  \
    }
```

**验证**：`gcc -Wall -Wextra -pthread single_conn_server.c -o single_conn_server` → 编译链接通过；仅剩 `main` 的 `argc`/`argv` 未使用警告（`-Wextra` 才有，不影响运行，可改 `int main(void)` 消除）。

**延伸**：

| 要点 | 说明 |
|---|---|
| 续行规则 | `\` 必须是该行**最后一个字符**（后面连空格都不行），反斜杠+换行在预处理阶段被删除，逻辑上仍是同一行 |
| 空行/注释行 | 只要还在宏体内，就必须带 `\`；**不要**在带 `\` 的行尾写 `//` 注释（行拼接先于注释删除，会把下一行吞进注释） |
| 排错方法 | `gcc -E xxx.c` 看预处理展开；或 `cat -A` 检查行尾是否真有 `\`（VS Code 里肉眼很难看出行尾空格） |
| 宏写法建议 | 多语句宏用 `do { ... } while (0)` 包裹，避免 `if (...) handle_error(...); else ...` 时的悬挂 `else` 问题 |

### Q57 [socket_test/single_conn_client.c](socket_test/single_conn_client.c) 同样用 `handle_error`，为什么报 `expected identifier or '(' before '{'`，还有空 `if` 体警告？

**一句话本质：与 Q56 同一根因，只是断得更早——`#define handle_error(cmd, result) \` 下一行 `if (result < 0)` 之后就是空行，宏体只有这个 `if`。调用点展开成 `if (sockfd < 0);`（空语句，触发 `suggest braces around empty body` 警告），而原本该属于宏的 `{ perror...; return -1; }` 独立掉在文件作用域，`{` 不是合法声明开头 → 报错**。

**错误行现状**：

```c
#define handle_error(cmd, result) \
    if (result < 0)          // ← 宏到这里就结束了（下一行是空行）

{                            // ← 期望函数/声明，实际是孤立的 {，报错

    perror(cmd);
    return -1;
}
```

**修复**：把 `{ ... }` 应并入宏体，每行行尾补 `\`：

```c
#define handle_error(cmd, result) \
    if (result < 0)               \
    {                             \
        perror(cmd);              \
        return -1;                \
    }
```

同文件还把 `while (count = recv(...))` 补成 `while ((count = recv(...)))`，消除 `-Wparentheses` 警告（赋值作条件时用双层括号表明是有意为之）。

**验证**：`gcc -Wall -Wextra -pthread single_conn_client.c` → 通过，仅剩 `argc`/`argv` 未使用警告。

**延伸**：快速定位这类宏问题的信号——
- 调用处报 `-Wempty-body`（空 if 体）而源码里明明有语句 → 宏体没覆盖到那些语句；
- 宏调用展开后多出一个孤立 `;` → 宏自身末尾带了分号或提前结束；
- `gcc -E xxx.c | grep -A3 handle_error`（或直接看展开）是最快的验证手段，比盯着反斜杠猜可靠。

## 二十五、socket 地址与字节序转换（inet_* / htons）

### Q58 [大小端/](socket_test/大小端/) 下两个例程分别演示什么？`inet_*` 系列函数怎么选？

**一句话本质：`num_endianess_convert.c` 演示 16 位整数的主机序 ↔ 网络序转换（`htons`/`ntohs`）；`inet_endian_convert.c` 演示 IPv4 地址在"点分十进制字符串" ↔ "32 位网络序二进制"之间转换（`inet_addr`/`inet_aton`/`inet_pton`/`inet_ntoa`），以及网络号/主机号的拆分与拼接（`inet_lnaof`/`inet_netof`/`inet_makeaddr`）**。两个文件都已补上 Doxygen `@file` + `@brief` 文件头（含运行方式与预期输出）。

**地址转换函数对照**：

| 函数 | 方向 | 原型要点 | 说明 |
|---|---|---|---|
| `inet_addr` | 字符串 → 二进制 | `const char *` → `in_addr_t` | 失败返回 -1，与合法地址 255.255.255.255 冲突，**不推荐** |
| `inet_aton` | 字符串 → 二进制 | `const char *, struct in_addr *` | 返回 0 失败、非 0 成功 |
| `inet_pton` | 字符串 → 二进制 | `AF_INET, src, void *dst` | **推荐**：返回 1 成功 / 0 格式错 / -1 地址族错，支持 IPv4 与 IPv6 |
| `inet_ntoa` | 二进制 → 字符串 | `struct in_addr` → `char *` | 返回**静态缓冲区**，不可重入、非线程安全；多线程用 `inet_ntop` |
| `inet_lnaof` | 拆主机号 | `struct in_addr` → `in_addr_t` | 返回值是**主机字节序**；192.168.6.101 → 0x65 |
| `inet_netof` | 拆网络号 | `struct in_addr` → `in_addr_t` | 返回值是**主机字节序**；→ 0xC0A806 |
| `inet_makeaddr` | 拼地址 | `net, host` → `struct in_addr` | 结果网络字节序；(0xC0A806, 102) → 192.168.6.102 |

**字节序对照（x86 小端，`192.168.6.101`）**：

| 视角 | 值 |
|---|---|
| 点分十进制 | `192.168.6.101` |
| 各字节 | `C0 A8 06 65`（网络序，高字节在前） |
| `%X` 按小端整数打印 | `0x6506A8C0` |
| `htons(0x001F)` | 内存字节 `1F 00` → 网络序 `00 1F` → 按小端打印 `0x1F00` |

**关键概念**：字节序转换**只改字节排列，不改数值语义**；`htons`/`ntohs` 在实现上是同一个交换操作，大端机上退化为空操作。端口是 16 位用 `htons`/`ntohs`；32 位 IP/整数用 `htonl`/`ntohl`。

**验证**：`make inet_endian_convert`、`make num_endianess_convert` 均编译、运行、清理通过，输出与文件头 `@brief` 中的预期一致。

**延伸（踩坑）**：

- 本目录 makefile 第一条规则的命令缩进用的是**空格**，`make` 报 `missing separator`；recipe 行必须以 **TAB** 开头（第二条规则本来就是 Tab，可对照）。已修复。
- `inet_ntoa` 的静态缓冲区问题：连续两次调用会互相覆盖，多线程会数据竞争 → 用 `inet_ntop(AF_INET, &addr, buf, sizeof buf)`。
- 现代代码统一用 `inet_pton`/`inet_ntop`，一套接口同时覆盖 IPv4/IPv6；`inet_addr`/`inet_aton`/`inet_ntoa` 只适合读老代码。

## 二十六、daemon 与 systemd 托管

### Q59 [daemon/](daemon/) 的 tcp_server 例程怎么用 systemd 验证？

**一句话本质：`tcp_server.c` 自己不 fork/setsid，只做“前台运行 + 处理 SIGTERM 优雅退出”，守护化交给 systemd（`Type=simple`）；验证链路是 `make → 安装 → 拷 unit → daemon-reload → start → status/ss/nc/journalctl → stop`**。

**相关文件**：

| 文件 | 作用 |
|---|---|
| [daemon/tcp_server.c](daemon/tcp_server.c) | TCP echo 服务，监听 `0.0.0.0:6666`；SIGTERM/SIGINT 置 `g_stop` 后退出 |
| [daemon/makefile](daemon/makefile) | `tcp_server` 编译、`tcp_server_install` 安装、`tcp_server_clean` 清理 |
| [daemon/tcp_server.service](daemon/tcp_server.service) | systemd unit：`Type=simple`、`Restart=on-failure` |

**unit 三段的作用**：

| 段 | 关键项 | 说明 |
|---|---|---|
| `[Unit]` | `After=network.target` | 只保证启动顺序在网络之后，不代表网卡已配好 IP |
| `[Service]` | `Type=simple` | 进程不 fork、一直占前台，systemd 启动后立刻判定成功，所以程序里**不需要** `daemon()`/`setsid()` |
| | `ExecStart=` | 必须写**绝对路径**（这里是 `/opt/tcp-echo/tcp_server`） |
| | `Restart=on-failure` + `RestartSec=2` | 非 0 退出或被信号杀死后 2 秒重启；`systemctl stop`（SIGTERM，退出码 0）不会触发重启 |
| `[Install]` | `WantedBy=multi-user.target` | 仅 `systemctl enable` 时使用，决定开机自启挂到哪个 target |

**验证步骤**：

```bash
cd phase1-嵌入式Linux/daemon
make                              # 编译出 tcp_server
sudo make tcp_server_install      # 安装到 /opt/tcp-echo/
sudo cp tcp_server.service /etc/systemd/system/
sudo systemctl daemon-reload      # 新增/修改 unit 后必须执行
sudo systemctl start tcp_server
```

**逐项检查**：

| 检查项 | 命令 | 预期 |
|---|---|---|
| 服务状态 | `systemctl status tcp_server` | `active (running)` |
| 监听端口 | `ss -ltnp \| grep 6666` | `0.0.0.0:6666`，进程为 `tcp_server` |
| echo 功能 | `printf 'hello\n' \| nc -q1 127.0.0.1 6666` | 回显 `hello` |
| 日志 | `sudo journalctl -u tcp_server -f` | 出现 `listening on 0.0.0.0:6666` |
| 优雅退出 | `sudo systemctl stop tcp_server` | 日志出现 `graceful shutdown`，状态 `inactive (dead)`，退出码 0 |
| 崩溃重启 | 服务运行中执行 `sudo systemctl kill -s KILL tcp_server`，等 2 秒 | `status` 里服务重新 running，`Main PID` 变化，restart 计数 +1 |

**踩坑**：

- 端口 6666 被占：`bind` 失败 → 程序 `return 1` → `Restart=on-failure` 反复重启；先 `ss -ltnp | grep 6666` 找占用进程。
- 报 `Unit tcp_server.service not found`：unit 没拷进 `/etc/systemd/system/`，或拷完没执行 `daemon-reload`。
- `enable` 和 `start` 是两件事：`enable` 只创建开机自启软链接，不会立即启动服务。
- 停服务用 `systemctl stop` 演示信号语义；`pkill -9` 会跳过 SIGTERM 处理，看不到 `graceful shutdown`。

**延伸**：`Type=simple` vs `Type=forking`——传统守护进程自己 `fork + setsid + 重定向标准流`，父进程退出，unit 里要用 `Type=forking`（可配 `PIDFile=`）；现代做法是程序保持前台，用 `Type=simple` 交给 systemd 统一管日志、重启和开机自启，这正是本程序不调用 `daemon(3)` 的原因。

### Q60 使用 systemd 实现守护进程的完整步骤是什么？

**问题**：不想在程序里手写 `daemon()`/`setsid()`，如何用 systemd 把一个前台程序变成守护进程（后台常驻、崩溃重启、开机自启、日志收集）？

**解答**：核心思路是「程序只负责前台运行 + 处理 SIGTERM，其余交给 systemd」。完整步骤已整理到 [daemon/steps.txt](daemon/steps.txt)，速览如下：

| 步骤 | 操作 | 命令/要点 |
|---|---|---|
| 1. 改程序 | 去掉 `daemon()`/`setsid()`/二次 fork；处理 `SIGTERM` 置 `g_stop` 后优雅退出；失败返回非 0 | 日志写 stderr，systemd 自动收进 journal |
| 2. 写 unit | 新建 `<服务名>.service`，三段式 | `Type=simple` + `ExecStart=` 绝对路径 + `Restart=on-failure` + `RestartSec=2` + `WantedBy=multi-user.target` |
| 3. 装程序 | 安装可执行文件到 `ExecStart` 指定路径 | `sudo make tcp_server_install` → `/opt/tcp-echo/` |
| 4. 装 unit | 文件名决定 unit 名 | `sudo install -m 644 tcp_server.service /etc/systemd/system/tcp-echo.service` |
| 5. 重载 | 新增/修改 unit 后必须执行 | `sudo systemctl daemon-reload` |
| 6. 启动+自启 | 一条命令同时完成 | `sudo systemctl enable --now tcp-echo` |
| 7. 验证 | 状态/日志/功能/崩溃重启/开机自启 | `systemctl status`、`journalctl -u tcp-echo -f`、`nc 127.0.0.1 6666`、`systemctl kill -s SIGKILL`、`reboot` |
| 8. 日常管理 | start/stop/restart/disable/is-enabled/mask | 改 unit 后固定流程：`daemon-reload` + `restart` |

**关键概念**：

- `enable` 与 `start` 是两件事：`enable` 只创建开机自启软链接，`enable --now` = enable + start。
- `systemctl stop` 默认发 **SIGTERM**，程序处理后可秒退；没处理则等 `TimeoutStopSec`（默认 90s）后发 SIGKILL。
- `Restart=on-failure`：非 0 退出或被信号杀死才重启；正常 `stop`（退出码 0）不会触发重启。要无条件保活用 `Restart=always`。
- `ExitCode 203/EXEC` = `ExecStart` 路径错或无可执行权限；unit 不生效 = 忘了 `daemon-reload`。
- 嵌入式裁剪系统若没有 systemd（BusyBox init），改用 `/etc/init.d/Sxx` 脚本 + `/etc/inittab`，或 supervisord 等方案。

**延伸**：Q59 的验证流程对应本步骤的 3–7 步；steps.txt 还补充了日志过滤（`--since today`、`-b`）、`systemctl cat/show`、`mask/unmask`、端口冲突与相对路径等踩坑。
