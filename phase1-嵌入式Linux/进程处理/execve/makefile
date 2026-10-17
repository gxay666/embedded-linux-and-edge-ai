# ============================================================
# Phase1 进程处理 execve 示例 Makefile —— 格式参照前几周
# ============================================================
# 用法:
#   make erlou         # 编译并单独运行二楼程序(无参数会被拒,演示 argc 检查)
#   make execve_test   # 编译 erlou + 一楼,运行演示 execve 跳转,跑完一起清理
#   make fork_execve_test  # fork+execve 组合:子进程上二楼,父进程留在一楼
#   make all           # 同 make execve_test
#   make clean         # 清理所有编译产物
#
# 注:execve_test.c 里写死了 erlou 的绝对路径,目录移动后要同步改;
#     execve 演示需要 erlou 二进制存活,所以本文件的 erlou 规则只编译不清理,
#     由 execve_test 规则跑完统一清理。

CC := gcc
CFLAGS := -g -O0 -Wall

# ---------- 二楼:被 execve 加载的新程序 ----------
# 单独运行:无参数 → argc<2 → 拒绝上二楼
erlou: erlou.c
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@

# ---------- 一楼:execve 跳转演示 ----------
# 先编译出 erlou 的二进制供 execve 加载,再编译一楼并运行
execve_test: erlou.c execve_test.c
	-$(CC) $(CFLAGS) erlou.c -o erlou
	-$(CC) $(CFLAGS) execve_test.c -o $@
	-./$@
	-rm -f $@ $@.exe erlou erlou.exe


# ---------- fork + execve 组合演示 ----------
# 依赖 erlou 只是"触发编译";erlou 目标自己会运行+清理,所以这里再编译一次,
# 保证 execve 时 erlou 二进制在场(和 execve_test 规则同理)
# $(firstword $^) = 依赖里第一个文件 = fork_execve_test.c
# $(lastword $^)  = 依赖里最后一个文件 = erlou(编译出的二进制,跑完一起清掉)
fork_execve_test: fork_execve_test.c erlou
	-$(CC) -o erlou erlou.c
	-$(CC) -o $@ $(firstword $^)
	-./$@
	-rm -f ./$@ ./$(lastword $^) ./$(lastword $^).exe

# ---------- 汇总 ----------
all: execve_test

clean:
	-rm -f erlou erlou.exe execve_test execve_test.exe

.PHONY: all clean erlou execve_test fork_execve_test

# ---------- 特殊符号注释(知识点小结) ----------
#
# 变量:
#   CC := gcc           := 立即赋值,解析到这行就求值;$(CC) 是"取变量的值"
#   CFLAGS := ...       同理,$(CFLAGS) = "-g -O0 -Wall"
#
# 自动变量(只在配方里用,make 自动填好,不用自己写):
#   $@                  当前目标名,如 execve_test
#   $^                  所有依赖文件,空格分隔,如 "erlou.c execve_test.c"
#   $(firstword $^)     $^ 里的第一个词 = fork_execve_test.c
#   $(lastword $^)      $^ 里的最后一个词 = erlou
#   $@.exe              $@ 后面拼字符串 → execve_test.exe
#
# 配方行写法:
#   tab 开头            配方必须以 tab 开头,空格会报错(最常见错误)
#   - 前缀(如 -$(CC))   这条命令失败也继续往下走,不中断 make
#   $(CC) -o $@         -o 指定输出文件名(默认 a.out)
#
# 伪目标:
#   .PHONY: ...         声明不产生同名文件的目标(如 all/clean),防止与同名文件冲突
