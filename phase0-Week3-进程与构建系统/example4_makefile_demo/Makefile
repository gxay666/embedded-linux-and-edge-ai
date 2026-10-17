# ============================================================
# ★ Makefile 逐行注释版（Phase 0 Week 3 产出）★
# 项目：多文件编译演示（main.c + util.c → app）
# 每一个非注释行都有中文解释，对照笔记第 5 节阅读
# ============================================================

# ---------- 第 1 部分：变量定义 ----------

# CC：编译器变量。以后交叉编译（香橙派上 arm-linux-gnueabihf-gcc）
# 只改这一行，不用动任何规则。
CC := gcc

# CFLAGS：编译选项。
#   -g   加调试信息（GDB 定位段错误要用，Week 1 讲过）
#   -O0  不优化（和 -g 搭配，保证变量不被优化掉）
#   -Wall 打开常用警告（目标是零警告编译通过）
CFLAGS := -g -O0 -Wall

# SRCS：源文件列表。项目加新的 .c 文件时在这里加一行。
SRCS := main.c util.c

# OBJS：目标文件列表。
# $(SRCS:.c=.o) 是"替换引用"：把 SRCS 里每个 .c 后缀换成 .o
# 展开后 OBJS = main.o util.o
OBJS := $(SRCS:.c=.o)

# TARGET：最终可执行文件的名字
TARGET := app

# ---------- 第 2 部分：规则 ----------

# 第 1 个规则是 make 的默认目标：在目录里直接敲 make 就执行它。
#
# 规则格式（记住这个骨架，一切规则都是它）：
#   目标: 依赖
# 	<tab>命令
#
# 本规则的含义（make 的判断逻辑）：
#   - app 不存在 → 执行命令生成它
#   - app 比 main.o/util.o 旧（改过代码后 .o 重新生成了）→ 重新链接
#   - app 比所有依赖都新 → 什么都不做（"make: 'app' is up to date."）
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)

# 模式规则：%.o: %.c 表示"任何 .o 文件都由同名的 .c 文件生成"。
# make 发现 main.o 需要生成时，用这个规则匹配：% 替换成 main。
#   $< = 第一个依赖（这里 = 正在编译的那个 .c）
#   $@ = 目标名（这里 = 正在生成的那个 .o）
# 展开到编译 main.o 时等价于：gcc -g -O0 -Wall -c main.c -o main.o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# 伪目标声明：告诉 make "clean 和 run 不是文件名，是动作的名字"。
# 不写 .PHONY 的 bug：目录里恰好有个叫 clean 的文件时，
# make 认为目标已存在且最新 → 不执行命令（practice4 有完整实验）。
.PHONY: clean run

# clean：清理编译产物。
# rm 前面加 -：文件不存在也别报错（make 每条命令失败默认会中断）。
clean:
	-rm -f $(OBJS) $(TARGET)

# run：快捷运行。依赖 $(TARGET)：先保证 app 是最新的，再运行。
run: $(TARGET)
	./$(TARGET)
