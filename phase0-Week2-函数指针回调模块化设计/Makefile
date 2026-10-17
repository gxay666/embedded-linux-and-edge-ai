# ============================================================
# Phase 0 Week 2 示例 + 动手实践 Makefile —— 格式参照 Week 1
# ============================================================
# 用法（Windows 用 mingw32-make，Linux 用 make）：
#   make example1       # 示例 1：函数指针基础（声明/赋值/调用/typedef/数组）
#   make example2       # 示例 2：标准库 qsort 回调
#   make example3       # 示例 3：模拟 MQTT 消息回调（user_data 上下文）
#   make example4       # 示例 4：不透明指针（sensor 多文件示例）
#   make example5       # 示例 5：模块化 + static/extern（logger 多文件示例）
#   make example6       # 示例 6：不透明指针"强制走接口"对比实验（公开 vs 不透明）
#   make practice1      # 实践 1：事件分发器（注册 + 触发）
#   make practice2      # 实践 2：BQ769 驱动不透明指针改造版
#   make practice3      # 实践 3：static 限制模块内部函数
#   make practice3_break# 实践 3 反面教材：故意违反规则，看编译报错（预期失败）
#   make all            # 全部跑一遍
#   make clean          # 清理所有编译产物
#
# 注：Windows 下 gcc 产物带 .exe、Linux 不带，规则已同时兼容两种后缀。

CC := gcc
CFLAGS := -g -O0 -Wall

# ---------- 示例 ----------
example1: example1_func_ptr_basic.c
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@
	-rm -f $@ $@.exe

example2: example2_callback_qsort.c
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@
	-rm -f $@ $@.exe

example3: example3_callback_mqtt.c
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@
	-rm -f $@ $@.exe

# 多文件示例：目录下的 main.c + 模块.c 一起编译
example4: example4_opaque_sensor/main.c example4_opaque_sensor/sensor.c
	-$(CC) $(CFLAGS) $^ -o example4_opaque_sensor/main
	-./example4_opaque_sensor/main
	-rm -f example4_opaque_sensor/main example4_opaque_sensor/main.exe

example5: example5_module_logger/main.c example5_module_logger/logger.c
	-$(CC) $(CFLAGS) $^ -o example5_module_logger/main
	-./example5_module_logger/main
	-rm -f example5_module_logger/main example5_module_logger/main.exe

# 对比实验：公开结构体 vs 不透明指针，同一组"恶意操作"看谁能拦住
example6: example6_opaque_enforce/main.c example6_opaque_enforce/alarm_open.c example6_opaque_enforce/alarm_opaque.c
	-$(CC) $(CFLAGS) $^ -o example6_opaque_enforce/main
	-./example6_opaque_enforce/main
	-rm -f example6_opaque_enforce/main example6_opaque_enforce/main.exe

# ---------- 实践 ----------
practice1: practice1_event_dispatcher.c
	-$(CC) $(CFLAGS) $^ -o $@
	-./$@
	-rm -f $@ $@.exe

practice2: practice2_bq769_opaque/main.c practice2_bq769_opaque/bq769.c
	-$(CC) $(CFLAGS) $^ -o practice2_bq769_opaque/main
	-./practice2_bq769_opaque/main
	-rm -f practice2_bq769_opaque/main practice2_bq769_opaque/main.exe

practice3: practice3_static_module/main.c practice3_static_module/module.c
	-$(CC) $(CFLAGS) $^ -o practice3_static_module/main
	-./practice3_static_module/main
	-rm -f practice3_static_module/main practice3_static_module/main.exe

# 反面教材：故意调用模块私有函数/变量 —— 预期编译失败，
# 用报错信息验证「static 真的把私有实现挡住了」
practice3_break:
	@echo "=== 下面这条编译命令预期失败（static 挡住了模块私有函数/变量）==="
	-$(CC) $(CFLAGS) practice3_static_module/main_break.c practice3_static_module/module.c -o practice3_static_module/main_break
	@echo "=== 若上面报 'undeclared' 或 'undefined reference'，说明 static 隔离生效 ==="
	-rm -f practice3_static_module/main_break practice3_static_module/main_break.exe

# ---------- 汇总 ----------
all: example1 example2 example3 example4 example5 example6 practice1 practice2 practice3

clean:
	-rm -f example1 example1.exe example2 example2.exe example3 example3.exe
	-rm -f practice1 practice1.exe
	-rm -f example4_opaque_sensor/main example4_opaque_sensor/main.exe
	-rm -f example5_module_logger/main example5_module_logger/main.exe
	-rm -f example6_opaque_enforce/main example6_opaque_enforce/main.exe
	-rm -f practice2_bq769_opaque/main practice2_bq769_opaque/main.exe
	-rm -f practice3_static_module/main practice3_static_module/main.exe
	-rm -f practice3_static_module/main_break practice3_static_module/main_break.exe

.PHONY: all clean example1 example2 example3 example4 example5 example6 practice1 practice2 practice3 practice3_break

# 多文件编译小结（Week 3 会逐行拆解 Makefile）：
#   $^ = 所有依赖（这里 = main.c + 模块.c）
#   $@ = 目标名
#   - 前缀 = 这条命令失败也继续往下走
