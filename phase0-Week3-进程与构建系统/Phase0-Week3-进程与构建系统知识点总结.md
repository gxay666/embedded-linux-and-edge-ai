# Phase 0 Week 3：逐行拆解智能网关（上）—— 进程与构建系统

> **时间**：2026.08.31 ~ 2026.09.06
> **目标**：把你智能网关 main.c 里的 fork/exec/wait 彻底搞懂，把 Makefile 每一行读懂。
> **对应原文**：《学习路线-嵌入式Linux+边缘AI.md》Phase 0 Week 3
> **说明**：原文要求用香橙派做实验。本文件夹所有命令在 PC Linux 和香橙派上**完全一样**——先在 PC 上跑通，再上板跑一遍。你的真实网关代码在 Windows 项目里，本文件夹的 example5_gateway_demo 是把网关骨架浓缩后的对照版。

---

## 本文件夹文件清单

| 文件 | 内容 |
|------|------|
| Phase0-Week3-进程与构建系统知识点总结.md | 本笔记 |
| example1_fork_basic.c | 示例 1：fork 基础（一次调用、两个返回值） |
| example2_exec_demo.c | 示例 2：fork + exec 模式 |
| example3_waitpid.c | 示例 3：waitpid（指定等待/WNOHANG/退出状态） |
| example4_makefile_demo/ | 示例 4：**Makefile 逐行注释版**（本周产出） |
| example5_gateway_demo/ | 示例 5：简化网关（fork+exec+waitpid+崩溃重启） |
| example6_fork_buffer.c | 示例 6：fork 与缓冲区（printf 为什么打两遍） |
| practice1_strace/ | 实践 1：strace 跟踪网关 + 参考日志逐行注释 |
| practice2_zombie.c | 实践 2：僵尸进程实验 |
| practice3_orphan.c | 实践 3：孤儿进程实验 |
| practice4_make_phony_bug/ | 实践 4：.PHONY bug 实验 |
| Makefile | 一键运行（`make all` / `make practice1` 等） |

---

## 目录

- [1. 进程与程序](#1-进程与程序)
- [2. fork() 详解](#2-fork-详解)
- [3. fork + exec 模式](#3-fork--exec-模式)
- [4. wait/waitpid 与僵尸、孤儿进程](#4-waitwaitpid-与僵尸孤儿进程)
- [5. Makefile 逐行拆解](#5-makefile-逐行拆解)
- [6. 简化网关拆解（对照你的真实网关）](#6-简化网关拆解对照你的真实网关)
- [7. 动手实践清单](#7-动手实践清单)
- [8. 本周产出检查清单](#8-本周产出检查清单)
- [9. 问题答案解析](#9-问题答案解析)
- [10. strace 入门](#10-strace-入门)
- [11. 本周学习建议](#11-本周学习建议)

---

## 1. 进程与程序

### 一句话总结

**程序是躺在磁盘上的文件，进程是程序跑起来后的实例。** 你在 Week 1 画的 text/data/bss/heap/stack 五段布局，是**进程**的内存布局，不是程序的。

### 关键区分

| 概念 | 是什么 | 例子 |
|------|--------|------|
| 程序 | 磁盘上的可执行文件（机器指令 + 数据） | `./main`、`/bin/ls` |
| 进程 | 程序 + 内核给它分配的资源（内存、PID、文件描述符） | `ps aux` 里每一行 |

- **PID**：进程身份证号，`getpid()` 拿自己的，`getppid()` 拿父进程的。
- 同一个程序可以跑出多个进程：开两个终端同时跑 `./main`，就是两个独立进程，各有各的 PID 和内存，互不干扰（内存是隔离的——这正是 fork 的意义所在）。
- 每个进程在 `/proc/<PID>/` 下有一个目录，`cat /proc/<PID>/status` 能看到它的状态、内存、父进程。

```bash
ps aux | grep main     # 看所有叫 main 的进程
cat /proc/self/status  # 看"自己"的进程信息（self 永远指向当前进程）
```

---

## 2. fork() 详解

### 一句话总结

**fork 把当前进程"克隆"一份。** 调用一次，返回两次：父进程里返回子进程的 PID，子进程里返回 0。fork 之后的代码，父子各执行一遍。

### 真实运行（example1，`make example1`）

```
fork 之前: 只有父进程在执行, PID=119618
子进程: fork 返回 0, 我的 PID=119619, 我的父进程 PPID=119618
=== fork 之后的共同代码: PID=119619 也执行到这里 ===
父进程: fork 返回 119619 (= 子进程的 PID), 我的 PID=119618
=== fork 之后的共同代码: PID=119618 也执行到这里 ===
```

（PID 每次运行不同；注意父子谁先打印**不确定**——由调度器决定，多跑几次顺序会变。）

### 为什么子进程返回 0？（拆解清单问题）

两个原因：

1. **子进程不需要 fork 的返回值**：它想知道自己的 PID 直接 `getpid()` 就行。
2. **返回 0 是天然的分支标志**：`if (pid == 0)` 走子进程逻辑，`else` 走父进程逻辑——父子共用同一份代码却各走各的分支，这是 fork 设计的精髓。

父进程拿到的是**子进程的 PID**——因为父进程需要知道"我以后该 wait 谁"。

### fork 到底复制了什么？（拆解清单问题，面试高频）

| 复制的东西 | 细节 |
|-----------|------|
| 内存（text/data/bss/heap/stack） | 逻辑上完整复制；物理上用 **COW 写时复制**（见下） |
| 打开的文件描述符表 | 复制一份表，但指向**同一个**文件表项 → 父子共享文件偏移 |
| 环境变量、当前目录、umask、信号屏蔽字 | 全部继承 |

| 不复制的东西 | 说明 |
|-------------|------|
| PID / PPID | 子进程有新的 PID，PPID = 父进程 |
| 未决信号 | 不继承 |

**COW（Copy-On-Write，写时复制）**：fork 时内核**不真的复制**内存，而是让父子暂时共享同一份物理页并标记为只读；谁先**写**某一页，内核才复制那一页。所以 fork 很快——这也回答了"为什么 fork 一次返回两次"的底层前提：内核克隆出一个完整的新进程后，父子都从 fork 返回处继续往下跑。

**文件描述符表复制**是管道（pipe）能工作的基础：父子共享同一个"文件表项"，所以通过 pipe 读写时偏移是同步的——Phase 1 Week 9 讲管道时会用上。

### fork 与缓冲区（经典坑，先混脸熟）

用 `make example1` 跑时，你会在输出里看到"fork 之前"这句**打印了两遍**——这不是 bug 复现，而是 fork 复制了没刷新的 stdout 缓冲区（经管道时 stdout 是全缓冲）。原理、验证、解法见 [example6_fork_buffer.c](example6_fork_buffer.c) 和问题 Q7。

### 底层真相：fork = clone

strace 跟踪时你会发现日志里没有 fork，只有 clone——Linux 上 glibc 的 `fork()` 在底层用 `clone` 系统调用实现（实践 1 的参考日志有逐行注释）。

---

## 3. fork + exec 模式

### 一句话总结

**fork 只能克隆"自己"，exec 把"自己"替换成另一个程序。fork + exec 合起来才是"启动新程序"的完整流程**：先 fork 克隆一个子进程做"壳"，子进程再 exec 把自己变成目标程序，父进程继续活着。

### 为什么不能直接 exec？（拆解清单问题）

exec 会**替换当前进程**——直接 exec，原来的进程就没了。所以要先 fork 一个子进程出来，**让子进程去 exec**，父进程不受影响。这就是你网关里"fork + exec 启动采集子进程"的原因。

### exec 替换了什么？exec 后原代码还在吗？

**不在了。** exec 成功 = 当前进程的地址空间整个换掉（text/data/stack 全换成新程序的），原程序里 exec 之后的代码**一行都不会执行**。exec 成功不返回；只有失败才返回 -1。

### exec 族函数速查

| 函数 | 参数形式 | 记忆 |
|------|---------|------|
| `execl` | 参数列表（l = list） | 参数写死几个就列几个 |
| `execv` | 参数数组（v = vector） | 参数动态生成时用 |
| `execlp`/`execvp` | 带 p = 用 PATH 搜索程序 | 只写程序名 `"ls"` 不用写 `/bin/ls` |
| `execle`/`execve` | 带 e = 指定环境变量 | 少用，知道即可 |

**execve 是唯一的系统调用，其余五个都是它的封装。**（strace 日志里看到的 execve 就是这个。）

### 固定套路（背下来）

```c
pid_t pid = fork();
if (pid == 0) {
    /* 子进程：把自己替换成目标程序 */
    execl("/bin/ls", "ls", "-l", NULL);
    /* exec 成功 = 下面永远不执行；走到这里 = exec 失败 */
    perror("execl");
    exit(1);   /* ★ 必须 exit！否则子进程继续跑父进程的代码 → 两个 main 同时跑 */
}
/* 父进程继续 */
```

**为什么 exec 失败必须 exit**：exec 失败说明子进程还是"父进程的代码"，不 exit 的话，这个子进程会接着执行父进程 main 的剩余逻辑——网关里就是两个网关进程抢同一个串口/端口，灾难。

（example2 跑一遍：子进程 exec 成 `ls -l /`，父进程等它干完活。）

---

## 4. wait/waitpid 与僵尸、孤儿进程

### 僵尸进程（Zombie）：父进程不 wait 的后果

子进程退出后，**内核必须保留它的 PCB**（退出码、资源统计）直到父进程来取。父进程没 wait 之前，子进程就是僵尸：`STAT = Z`，ps 里显示 `<defunct>`。

**僵尸不占内存**（地址空间已释放），但**占 PID 和进程表槽位**——僵尸堆积多了，进程表耗尽，fork 直接失败（`Resource temporarily unavailable`）。**服务器程序必须 wait 每一个子进程**，你的网关也不例外。

### 真实实验（practice2，`make practice2`）

```
[父进程 PID=129392] 子进程 PID=129393 已退出，但我故意 3 秒不 wait

[观察 1] 3 秒过去，看子进程的状态（应该看到 STAT = Z）：
--- 执行: ps -o pid,ppid,stat,comm --ppid 129392 ---
    PID    PPID STAT COMMAND
 129393  129392 Z    practice2 <defunct>     ← ★ 僵尸！
[父进程] waitpid 回收完成
[观察 2] 再看一次（僵尸应该消失了，列表为空）
```

### 孤儿进程（Orphan）：父进程先死

父进程先退出，子进程被 **init（PID 1）收养**（有的系统是 subreaper 收养），init 会替它 wait 回收。

### 真实实验（practice3，`make practice3`）

```
[父进程 PID=130726] 我先退出了，让子进程变孤儿
[子进程] 我变孤儿了：我的 PID=130727，原父进程 PID=130726 已死，新 PPID=1214
```

新 PPID = 1214（本机是 subreaper；桌面 Ubuntu 上通常是 1）。要点：**PPID 变了，说明有人收养了它。**

### 一句话对比（面试答案）

**孤儿无害（有人收养），僵尸有害（没人回收）。**

### wait vs waitpid

| 函数 | 行为 | 场景 |
|------|------|------|
| `wait(NULL)` | 等**任意一个**子进程退出，拿不到具体是谁 | 只有一个子进程时够用 |
| `waitpid(pid, &status, 0)` | 等**指定 PID** 的子进程 | 多个子进程时必备（你的网关） |
| `waitpid(pid, &status, WNOHANG)` | **非阻塞**：子进程没退立刻返回 0 | 轮询、父进程还要干别的活 |

退出状态解析（子进程"怎么死的"要分开处理）：

```c
if (WIFEXITED(status))          /* 正常退出（exit/return） */
    code = WEXITSTATUS(status); /* 取退出码 */
else if (WIFSIGNALED(status))   /* 被信号杀死（段错误、kill） */
    sig = WTERMSIG(status);     /* 取信号编号 */
```

example3 真实输出：c1 正常退出码 42、c2 被信号 11（SIGSEGV）杀死、c3 用 WNOHANG 轮询——三种情况全演示了。

另外：子进程退出时内核会给父进程发 **SIGCHLD** 信号（默认忽略，但 wait 依赖它被唤醒）。信号深入是 Phase 1 Week 11 的内容，strace 参考日志里先混个脸熟。

---

## 5. Makefile 逐行拆解

### make 解决什么问题

项目有十几个 .c 文件时，手动 `gcc a.c b.c c.c ...` 又长又慢——而且改一个文件要全部重编。**make 根据"目标比依赖旧才重编"的规则，只编译改动过的文件**，还能把构建流程固化下来。

### 规则骨架（一切规则都是它）

```make
目标: 依赖
	<tab>命令
```

### make 的判断逻辑（核心思想）

对每条规则，make 问自己：**目标存在吗？目标比所有依赖都新吗？**

- 目标不存在 → 执行命令生成它
- 目标比依赖旧（你改了源码）→ 重新生成
- 目标最新 → 跳过，打印 `make: 'xxx' is up to date.`

make 的世界观是"**目标 = 文件**"——记住这句话，`.PHONY` 的坑和 Week 3 所有 Makefile 问题都源自它。

### .PHONY：告诉 make"目标不是文件"

`clean` 是动作的名字，不是文件。但如果目录里**恰好有一个名为 clean 的文件**（且 clean 没有依赖），make 会认为"目标已存在且最新"→ 不执行。

### 真实实验（practice4，`make practice4`）

```
===== 第 2 步: 在目录里创建名为 clean 的文件 =====
cd practice4_make_phony_bug && touch clean
===== 第 3 步: 再 make clean → BUG! 什么都不干 =====
make[1]: "clean"已是最新。        ← ★ bug 复现：命令没执行！
===== 第 4 步: 修复版（Makefile.fixed 加了 .PHONY）→ 正常工作 =====
rm -f app                          ← 正常执行了
```

修复就一行：`.PHONY: clean`。

### 变量

```make
CC := gcc           # 编译器。以后换交叉编译器（arm-linux-gnueabihf-gcc）只改这一行
CFLAGS := -g -O0 -Wall   # 编译选项
SRCS := main.c util.c    # 源文件列表
OBJS := $(SRCS:.c=.o)    # 替换引用：把每个 .c 后缀换成 .o → main.o util.o
```

`:=`（立即展开）vs `=`（递归展开）：`A = $(B)` 每次用到 A 时才展开 B（B 后改会生效）；`A := $(B)` 定义时就展开（后面的修改不影响 A）。新手统一用 `:=` 更安全。

### 自动变量（拆解清单问题，面试必考）

| 变量 | 含义 | 典型场景 |
|------|------|---------|
| `$@` | **目标名** | `-o $@`：输出文件就是目标 |
| `$^` | **所有依赖**（去重） | 链接：把所有 .o 拼进 gcc 命令 |
| `$<` | **第一个依赖** | 模式规则里编译"当前这个 .c"（依赖通常只有一个） |

```make
app: main.o util.o
	gcc $(OBJS) -o $@        # $@ = app

%.o: %.c
	gcc $(CFLAGS) -c $< -o $@ # 编译 main.o 时：$< = main.c, $@ = main.o
```

场景选择口诀：**"输出文件名用 $@，链接全依赖用 $^，编译单文件用 $<"**。

### 模式规则

`%.o: %.c` 表示"任何 .o 由同名的 .c 生成"。make 发现 `main.o` 需要生成时，用 `%` 匹配 `main`，套用这条规则。没有模式规则就要为每个 .c 写一条规则——项目一大直接爆炸。

### 其他细节

- 命令前 `-`：这条命令失败也继续（`-rm -f` 删不存在的文件不报错）
- 命令前 `@`：不显示命令本身，只显示输出（`@echo "..."` 打印提示文字）
- 第 1 个规则是默认目标：目录里直接敲 `make` 就执行它
- 调试神器：`make -n`（只打印要执行的命令不执行）、`make -B`（强制全部重编）
- 常见错误：命令前用了**空格**而不是 TAB（报 `missing separator`）；变量写成 `$VAR` 而不是 `$(VAR)`

### 本周产出：Makefile 逐行注释版

[example4_makefile_demo/Makefile](example4_makefile_demo/Makefile) 就是产出——**每一个非注释行都有中文解释**，构建→运行→清理全流程验证过（`make example4`）。学完第 5 节再逐行读它，然后回去把你网关的 Makefile 也注释一遍。

---

## 6. 简化网关拆解（对照你的真实网关）

你真实网关的代码在 Windows 项目里，不在这。example5_gateway_demo 把网关 main.c 的**骨架**浓缩了出来，先看懂它，再回去看你真实的 main.c。

### 流程四步（对应拆解清单第一行：main.c 的整体流程）

```
第 1 步：初始化        打印版本、加载配置
第 2 步：fork          spawn_collector() 克隆出一个子进程
第 3 步：exec          子进程把自己替换成 collect 采集程序
第 4 步：waitpid 循环  父进程等采集进程；崩溃就重启（简易 watchdog）
```

### 正常模式真实输出（`make example5` 前半段）

```
[gateway] 第 1 步：初始化完成, 我的 PID=132093
[gateway] 第 2 步：已启动采集进程 PID=132094
[collect] 采集进程启动, PID=132094
[collect] 第 1 次采集: 温度=28.6°C, 湿度=63%
[collect] 第 2 次采集: 温度=21.5°C, 湿度=57%
[collect] 第 3 次采集: 温度=23.5°C, 湿度=73%
[collect] 采集完成，正常退出
[gateway] 采集进程正常退出 (exit=0)，网关退出
[gateway] 退出
```

### 崩溃重启模式真实输出（`make example5` 后半段）

```
[collect] 模拟崩溃：故意解引用空指针...
[gateway] 采集进程被信号 11 杀死！        ← WIFSIGNALED 分支
[gateway] 第 1 次重启采集进程...          ← watchdog：fork+exec 再来一遍
[collect] 采集进程启动, PID=132172
[collect] 模拟崩溃：故意解引用空指针...
[gateway] 采集进程被信号 11 杀死！
[gateway] 第 2 次重启采集进程...
[collect] 采集进程启动, PID=132174
[collect] 模拟崩溃：故意解引用空指针...
[gateway] 采集进程被信号 11 杀死！
[gateway] 重启超过 3 次，放弃（看门狗策略） ← MAX_RESTART 上限
```

### 对照表：demo ↔ 你的真实网关

| demo 里的代码 | 对应知识点 | 你真实网关里找什么 |
|--------------|-----------|------------------|
| `spawn_collector()` 里的 `fork()` | fork 克隆进程 | main.c 里启动子进程的 fork |
| 子进程分支的 `execl()` | exec 替换程序 | 子进程 exec 目标程序的调用 |
| `waitpid(pid, &status, 0)` | 回收子进程 | 父进程 wait/waitpid 的位置 |
| `WIFEXITED/WIFSIGNALED` | 解析退出状态 | 你的代码怎么判断子进程死法 |
| 重启逻辑 | watchdog 雏形 | 你的 daemon 目录里的看门狗 |

### 两个工程细节（真实网关里同样会遇到）

1. **collect 程序路径**：demo 从 `argv[0]` 推导子程序所在目录（`./example5_gateway_demo/main` → `./example5_gateway_demo/collect`）。真实项目一般用配置文件或固定安装路径，但"exec 的目标程序必须能被找到"这个坑是一样的。
2. **fork 前 `fflush(stdout)`**：防止缓冲区被 fork 复制导致日志重复（见 Q7）。

---

## 7. 动手实践清单

（对应原文 Phase 0 Week 3 的"动手实践"，全部自动化，跑一遍就有结果）

| 实践 | 命令 | 观察点 |
|------|------|--------|
| ① strace 跟踪网关 | `make practice1` | 日志里找到 clone（fork）、execve、wait4 各在哪（对照参考日志） |
| ② 故意不 wait 找僵尸 | `make practice2` | ps 输出里 STAT = Z、`<defunct>` |
| ③ 故意杀掉父进程 | `make practice3` | 子进程的 PPID 变了（被 init/subreaper 收养） |
| ④ .PHONY 删除实验 | `make practice4` | 第 3 步 `make clean` 罢工：`"clean"已是最新` |

原文要求在香橙派上做的手动版命令（PC 上同样适用）：

```bash
# ① 在香橙派上跟踪你的网关（-f = 跟子进程，-o = 输出到文件）
strace -f -o gateway.log ./main

# ② 故意不 wait 子进程后，手动找僵尸（STAT = Z）
ps aux | grep main

# ③ 杀掉父进程，看子进程被谁收养（PPID 变成 1）
ps -o pid,ppid,stat,comm -C main
```

---

## 8. 本周产出检查清单

完成以下所有项才算过掉 Week 3：

- [ ] `strace` 日志 + 你的注释——`make practice1` 生成日志，逐行注释后对照参考日志（标注每个系统调用在做什么）
- [ ] 僵尸进程 vs 孤儿进程实验 + 解释——practice2/3 跑通，能背出"孤儿无害（有人收养），僵尸有害（没人回收）"
- [ ] Makefile 逐行注释版——example4 的 Makefile 读透之后，**把你网关的 Makefile 也逐行注释一遍**
- [ ] 能不看资料写出 fork+exec 固定套路（含 exec 失败必须 exit）
- [ ] 能解释：为什么 fork 一次返回两次？为什么子进程返回 0？
- [ ] 能解释 `$@` `$^` `$<` 各自代表什么，以及 `.PHONY` 的作用

**要点速记（Week 3 核心结论）：**

- fork 一次调用两个返回值：父得子 PID，子得 0；内存逻辑复制、物理 COW。
- exec 替换整个进程，成功不返回；fork+exec = 启动新程序的完整流程；exec 失败必须 exit。
- 父不 wait → 僵尸（Z）占进程表；父先死 → 孤儿被 init 收养，无害。
- make 的世界观是"目标 = 文件"；.PHONY 告诉它"这是动作"；$@ 目标、$^ 全依赖、$< 第一个依赖。

---

## 9. 问题答案解析

### Q1：fork 到底复制了什么？（拆解清单问题）

**答**：逻辑上复制了父进程的一切，物理上用 COW 偷懒：

- **内存五段**（text/data/bss/heap/stack）：逻辑完整复制；物理上 text 只读直接共享，其余 COW——父子共享物理页并标记只读，谁先写谁触发缺页异常、内核复制那一页。所以 fork 很快。
- **文件描述符表**：复制一份表，但指向同一个"文件表项"——父子共享文件偏移量，这是管道（pipe）工作的基础。
- **环境变量、当前目录、umask、信号屏蔽字**：继承。
- **不复制**：PID（子进程有新的）、PPID、未决信号。

### Q2：为什么 fork 一次返回两次？为什么子进程返回 0？（拆解清单问题）

**答**：fork 在内核里克隆出一个完整的新进程，系统调用结束时**父子都从 fork 返回处继续执行**——所以"调用一次、返回两次"。子进程返回 0 是因为：① 子进程拿自己的 PID 用 `getpid()` 就行；② 返回 0 给代码一个天然分支标志（`pid == 0` 走子进程逻辑）。父进程返回子进程 PID，因为父进程需要知道"该 wait 谁"。

### Q3：为什么需要 exec？exec 后原进程的代码还在吗？（拆解清单问题）

**答**：fork 只能克隆自己，变不出别的程序；exec 用新程序替换当前进程的地址空间。exec **成功则原代码一行都不会再执行**（成功不返回），失败返回 -1。不能直接 exec 而不 fork：exec 会替换当前进程，直接 exec 就没有"原来的进程"了——所以 fork 一个子进程，让子进程去 exec。

### Q4：父进程不 wait 会怎样？子进程没退出父进程先死了会怎样？（拆解清单问题）

**答**：父不 wait → 子进程退出后内核保留它的 PCB 等父进程来取，变成**僵尸**（STAT=Z）：不占内存但占 PID 和进程表槽位，堆积多了进程表耗尽、fork 失败。父先死 → 子进程变**孤儿**，被 init（PID 1，或 subreaper）收养并替它回收，无害。practice2/3 有真实实验。

### Q5：.PHONY 是干什么的？不写会有什么 bug？（拆解清单问题）

**答**：make 的默认世界观是"目标 = 文件"。`.PHONY: clean` 声明 clean 是"动作的名字"而不是文件，每次 `make clean` 都执行。不写时，目录里恰好有名为 clean 的文件 → make 认为目标已存在且最新 → 不执行（practice4 真实复现：`make[1]: "clean"已是最新`）。

### Q6：`$@` `$^` `$<` 分别代表什么？（拆解清单问题）

**答**：`$@`=目标名，`$^`=所有依赖（去重），`$<`=第一个依赖。场景：链接时用 `$^` 把全部 .o 拼进命令；模式规则里用 `$<` 编译当前这个 .c；`-o $@` 命名输出文件。

### Q7：fork 之后 printf 为什么会打印两遍？（经典面试题）

**答**：缓冲区被 fork 复制了。stdout 接终端是**行缓冲**（`\n` 就写出），接管道/文件是**全缓冲**（攒 4KB 才写）。fork 时"还没写出去的缓冲区"连内存一起被复制——父子各自 exit 时各自刷新 → 同一段内容写两遍。example6 真实输出（经 make 管道跑）：

```
实验 A: 这句没有换行符，还躺在缓冲区里实验 A: 这句没有换行符，还躺在缓冲区里
```

解决办法：① fork 前 `fflush(stdout)`；② 子进程用 `_exit()`（不刷新缓冲区）。**你的网关里凡是 fork 前有日志输出的地方，都要注意这一点。**

### Q8：exec 失败之后应该怎么办？

**答**：必须 `perror` + `exit(1)`。exec 失败说明子进程还是"父进程的代码"，不 exit 的话子进程会接着跑父进程 main 的剩余逻辑——网关里就是两个网关进程抢同一个端口。固定写法见第 3 节。

### Q9：wait 和 waitpid 有什么区别？

**答**：wait 等任意一个子进程、无法指定；waitpid 可以指定 PID、可以用 WNOHANG 非阻塞。多个子进程时必须用 waitpid（不然不知道回收的是谁）。另外 waitpid 还能用 WUNTRACED/WCONTINUED 跟踪子进程停止/继续（Phase 1 Week 5 深入）。

### Q10：程序启动后第一步做什么？main.c 的整体流程是什么？（拆解清单第一行）

**答**：以网关为例的四步：初始化（日志/配置）→ fork 子进程 → 子进程 exec 采集程序 → 父进程 waitpid 管理循环（崩溃重启）。详见第 6 节，对照你真实网关的 main.c 把每一步的输入输出写下来。

---

## 10. strace 入门

### 是什么

**strace 是"系统调用跟踪器"**：程序每次请求内核干活（读文件、fork、exec、收发数据），strace 都打印一行"谁调了什么、结果如何"。你的 C 代码底层到底发生了什么，看它最直接。

### 常用选项

| 选项 | 作用 |
|------|------|
| `-f` | 跟踪 fork 出来的子进程（拆解网关必须加！） |
| `-e trace=process` | 只看进程相关调用（fork/exec/wait/exit）——拆解用这个最干净 |
| `-o 文件` | 输出到文件（默认打屏幕上） |
| `-p PID` | attach 到一个正在运行的进程 |
| `-c` | 统计每个系统调用的次数和时间 |

### 真实日志与逐行注释

`make practice1` 会生成你机器上的日志，[practice1_strace/参考日志-逐行注释.md](practice1_strace/参考日志-逐行注释.md) 是同一份骨架的逐行注释版。核心 8 行：

```
clone（fork）→ 父 wait4（阻塞）→ 子 execve（替换）→ 子 exit_group（退出）
→ 父 wait4 返回 + 收到 SIGCHLD → 父 exit_group
```

### 对照拆解清单的答案

- **fork 在哪**：`clone(...) = 子进程PID`（glibc 的 fork 在底层是 clone）
- **exec 在哪**：子进程的 `execve("./collect", ...)`（execl 的底层就是 execve）
- **wait 在哪**：父进程的 `wait4(子PID, <unfinished ...>`（waitpid 的底层就是 wait4）

（在香橙派上对真实网关跑：`strace -f -e trace=process -o gateway.log ./main`，找到你自己的 clone/execve/wait4。）

---

## 11. 本周学习建议

1. **先把 demo 全部跑通**：`make all` 一遍（约 20 秒），每个实验的输出都和笔记里的真实输出对一遍。
2. **然后拆你真实的网关**：把网关 main.c 打开，标出"第 1 步初始化在哪、fork 在哪、exec 在哪、wait 在哪"——demo 能对上号了，真实代码也一定能对上。
3. **上板跑一遍**：香橙派上 `strace -f ./main`、`ps aux` 找僵尸，命令完全一样（原文要求，别跳过）。
4. **Makefile 注释版要自己写**：example4 是参考，你网关的 Makefile 每一行也注释一遍，这比抄十遍笔记有用。
5. **提前预习**：Week 4 要拆 socket 和 IPC，这周把"文件描述符是进程间共享的资源"这个概念种进脑子，下周直接发芽。
6. **push GitHub**：本周笔记 + 代码 + 你的注释版 Makefile。

---

> **提醒**：Week 3 和 Week 4 是"拆解"周——目标不是学新 API，而是**把你已经拥有的网关代码变成你自己的**。拆完这两周，Phase 1 的 16 周 Linux 系统编程就有了一个真实项目的锚点：以后每学一个知识点（文件 I/O、多线程、epoll），你都知道"我网关里哪个模块会用到它"。
