# ============================================================
# Phase 0 Week 1 动手实践清单（前三个）—— 格式参照项目 Makefile
# ============================================================
# 用法（Windows 用 mingw32-make，Linux 用 make）：
#   mingw32-make practice1   # 编译 + 运行 + 清理 实践 1
#   mingw32-make practice2   # 同上，实践 2
#   mingw32-make practice3   # 同上，实践 3
#   mingw32-make all         # 三个实践都「编译→运行→清理」一遍
#   mingw32-make clean       # 清理所有编译产物
#
# 注：Windows 下 gcc 产物带 .exe、Linux 不带，下面规则已同时兼容两种后缀。

CC := gcc
CFLAGS := -g -O0 -Wall

# 源文件分组（每个实践一个 .c）
practice1 := practice1_malloc_heap_stack.c
practice2 := practice2_swap_ptr.c
practice3 := practice3_struct_align.c

# 全部源文件
OBJS := $(practice1) $(practice2) $(practice3)

# 实践 1：跟踪 malloc 返回地址在 heap 还是 stack
practice1_malloc_heap_stack: $(practice1)
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@
	-rm -f $@ $@.exe

# 实践 2：二级指针交换两个 char *，对比一级指针为什么不行
practice2_swap_ptr: $(practice2)
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@
	-rm -f $@ $@.exe

# 实践 3：结构体 sizeof，加 #pragma pack(1) 对比
practice3_struct_align: $(practice3)
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@
	-rm -f $@ $@.exe

# 便捷入口：只跑某个实践
practice1: practice1_malloc_heap_stack
practice2: practice2_swap_ptr
practice3: practice3_struct_align

# 一次性跑全部三个
all: practice1_malloc_heap_stack practice2_swap_ptr practice3_struct_align

# 清理（Windows 带 .exe、Linux 不带，一并删掉）
clean:
	-rm -f $(OBJS:.c=) $(addsuffix .exe,$(OBJS:.c=))

.PHONY: all clean practice1 practice2 practice3

# gcc -I 选项用于指定包含文件（header files）的搜索路径
# $^: 所有依赖
# $@：目标名
# -l: 链接库 按照这种格式来写
