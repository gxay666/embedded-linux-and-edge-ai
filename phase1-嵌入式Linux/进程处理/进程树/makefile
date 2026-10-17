# ============================================================
# Phase1 进程处理 进程树 示例 Makefile —— 格式参照 execve 目录
# ============================================================
# 用法:
#   make pstree_test   # 编译 erlou + pstree_test,运行演示,跑完一起清理
#   make clean         # 清理所有编译产物
#
# 注:erlou 源码在 execve 目录,这里编译出本地一份 ./erlou 供 execve 加载,
#     跑完连同 pstree_test 一起删掉,下次演示重新 make 即可。

CC := gcc
CFLAGS := -g -O0 -Wall

# ---------- 二楼:被 execve 加载的新程序 ----------
erlou: /home/gxay/桌面/嵌入式linux+端侧AI/phase1-嵌入式Linux/进程处理/execve/erlou.c
	-$(CC) $(CFLAGS) -o $@ $<

# ---------- 一楼:fork + execve 进程树演示 ----------
# $< = 第一个依赖 = pstree_test.c
# $(lastword $^) = 最后一个依赖 = erlou
pstree_test: pstree_test.c erlou
	-$(CC) $(CFLAGS) -o $@ $<
	-./$@
	-rm ./$@ ./$(lastword $^)

# ---------- 汇总 ----------
.PHONY: clean
clean:
	-rm -f pstree_test erlou
