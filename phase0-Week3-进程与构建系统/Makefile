# ============================================================
# Phase 0 Week 3 示例 + 动手实践 Makefile —— 格式参照 Week 1/2
# ============================================================
# 用法（Windows 用 mingw32-make，Linux 用 make）：
#   make example1       # 示例 1：fork 基础（一次调用两个返回值）
#   make example2       # 示例 2：fork + exec 模式
#   make example3       # 示例 3：waitpid 进阶（指定等待/WNOHANG/退出状态）
#   make example4       # 示例 4：Makefile 逐行注释版（构建→运行→清理全流程）
#   make example5       # 示例 5：简化网关（fork+exec+waitpid+崩溃重启）
#   make example6       # 示例 6：fork 与缓冲区（printf 为什么打印两遍）
#   make practice1      # 实践 1：strace 跟踪简化网关（需安装 strace）
#   make practice2      # 实践 2：僵尸进程实验（ps 观察 STAT=Z）
#   make practice3      # 实践 3：孤儿进程实验（父先死，子被 init 收养）
#   make practice4      # 实践 4：.PHONY bug 实验（clean 文件让 make 罢工）
#   make all            # 全部跑一遍
#   make clean          # 清理所有编译产物
#
# 注：Windows 下 gcc 产物带 .exe、Linux 不带，规则已同时兼容两种后缀。

CC := gcc
CFLAGS := -g -O0 -Wall

# ---------- 示例 ----------
example1: example1_fork_basic.c
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@
	-rm -f $@ $@.exe

example2: example2_exec_demo.c
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@
	-rm -f $@ $@.exe

example3: example3_waitpid.c
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@
	-rm -f $@ $@.exe

# Makefile 逐行注释版：构建 → 运行 → 清理全流程
example4:
	-@echo "===== 1. 进入目录, 敲 make 构建（第 1 个规则是默认目标） ====="
	-cd example4_makefile_demo && make
	-@echo "===== 2. 运行 app ====="
	-cd example4_makefile_demo && ./app
	-@echo "===== 3. make clean 清理 ====="
	-cd example4_makefile_demo && make clean
	-@echo "===== 4. 确认被清干净了（下面应该报 No such file） ====="
	-cd example4_makefile_demo && ls app

# 简化网关：正常模式 + 崩溃重启模式
example5: example5_gateway_demo/main.c example5_gateway_demo/collect.c
	-$(CC) $(CFLAGS) $< -o example5_gateway_demo/main
	-$(CC) $(CFLAGS) example5_gateway_demo/collect.c -o example5_gateway_demo/collect
	-@echo "===== 正常模式（采集 3 次后正常退出） ====="
	-./example5_gateway_demo/main normal
	-@echo "===== 崩溃重启模式（采集程序段错误 → 网关重启它 3 次后放弃） ====="
	-./example5_gateway_demo/main crash
	-rm -f example5_gateway_demo/main example5_gateway_demo/main.exe example5_gateway_demo/collect example5_gateway_demo/collect.exe

# fork 与缓冲区：经 make 管道跑（全缓冲）→ 实验 A 那句打印两遍
example6: example6_fork_buffer.c
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@
	-rm -f $@ $@.exe

# ---------- 实践 ----------
# strace 跟踪简化网关：看 fork/execve/wait4/exit_group 的系统调用序列
practice1:
	-$(CC) $(CFLAGS) example5_gateway_demo/main.c -o example5_gateway_demo/main
	-$(CC) $(CFLAGS) example5_gateway_demo/collect.c -o example5_gateway_demo/collect
	-@mkdir -p practice1_strace
	-@command -v strace >/dev/null 2>&1 && ( strace -f -e trace=process -o practice1_strace/gateway_strace.log ./example5_gateway_demo/main normal && echo "strace 日志已保存 → practice1_strace/gateway_strace.log（对照参考日志阅读）" ) || echo "未安装 strace：先 sudo apt install strace 再重试"
	-rm -f example5_gateway_demo/main example5_gateway_demo/main.exe example5_gateway_demo/collect example5_gateway_demo/collect.exe

# 僵尸进程实验（程序内部用 ps 观察，一次运行看全过程）
practice2: practice2_zombie.c
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@
	-rm -f $@ $@.exe

# 孤儿进程实验（父进程先退出，sleep 3 等孤儿子进程的输出打出来）
practice3: practice3_orphan.c
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@
	-sleep 3
	-rm -f $@ $@.exe

# .PHONY bug 实验：touch clean 之后 make clean 罢工
practice4:
	-@echo "===== 第 1 步: 正常构建 + make clean（能删） ====="
	-cd practice4_make_phony_bug && make app && make clean
	-@echo "===== 第 2 步: 在目录里创建名为 clean 的文件 ====="
	-cd practice4_make_phony_bug && touch clean
	-@echo "===== 第 3 步: 再 make clean → BUG! 什么都不干 ====="
	-cd practice4_make_phony_bug && make clean
	-@echo "===== 第 4 步: 修复版（Makefile.fixed 加了 .PHONY）→ 正常工作 ====="
	-cd practice4_make_phony_bug && make -f Makefile.fixed clean
	-@echo "===== 第 5 步: 清理现场 ====="
	-cd practice4_make_phony_bug && rm -f clean app

# ---------- 汇总 ----------
all: example1 example2 example3 example4 example5 example6 practice1 practice2 practice3 practice4

clean:
	-rm -f example1 example1.exe example2 example2.exe example3 example3.exe example6 example6.exe
	-rm -f practice2 practice2.exe practice3 practice3.exe
	-rm -f example5_gateway_demo/main example5_gateway_demo/main.exe
	-rm -f example5_gateway_demo/collect example5_gateway_demo/collect.exe
	-rm -f practice1_strace/gateway_strace.log
	-rm -f example4_makefile_demo/app example4_makefile_demo/*.o
	-rm -f practice4_make_phony_bug/app practice4_make_phony_bug/clean

.PHONY: all clean example1 example2 example3 example4 example5 example6 practice1 practice2 practice3 practice4

# Week 3 拆解小结（对应笔记第 5 节）：
#   $@ = 目标名（example5 规则里 -o example5_gateway_demo/main）
#   $^ = 所有依赖（example1 规则里的 $^ = 唯一的 .c 文件）
#   $< = 第一个依赖（example5 规则里的 $< = main.c）
