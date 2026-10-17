# ============================================================
# 实践 4：.PHONY bug 实验 —— 这份 Makefile 故意「没写」.PHONY
# ============================================================
# 实验流程（根目录 make practice4 自动完成）：
#   第 1 步：make clean       → 正常，能删除 app
#   第 2 步：touch clean      → 在目录里创建一个名为 clean 的文件
#   第 3 步：make clean       → 什么都不干！make 说 "clean is up to date"
#   第 4 步：对比 Makefile.fixed（写了 .PHONY: clean 的修复版）
#
# 原因：make 的默认世界观是「目标 = 文件」。clean 没有依赖、
# 且目录里恰好有名为 clean 的文件 → make 认为目标已存在且最新 →
# 不执行任何命令。.PHONY: clean 就是告诉 make：「clean 不是文件，
# 是个动作的名字，每次都要执行」。
# ============================================================

app: hello.c
	gcc hello.c -o app

clean:
	rm -f app
