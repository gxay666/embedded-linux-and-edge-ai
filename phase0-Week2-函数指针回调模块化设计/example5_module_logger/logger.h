/*
 * 示例 5：模块化设计 + static/extern —— .h 只给接口，.c 藏实现
 *
 * 这个头文件示范了「.h 放什么、不放什么」（笔记第 4 节）：
 *   ✅ 宏定义（LOG_LEVEL_*）
 *   ✅ 函数声明（log_message、log_total）
 *   ✅ extern 变量声明（g_log_level —— 只声明，不定义！）
 *   ❌ 没有函数实现、没有全局变量定义、没有 static
 *
 * 验证实验（笔记第 8 节 Q1）：
 *   把 extern int g_log_level; 改成 int g_log_level = 1;
 *   重新 make example5 → 链接报 multiple definition of `g_log_level'
 *
 * 编译运行：make example5
 */
#ifndef LOGGER_H
#define LOGGER_H

/* 日志级别宏：放头文件没问题（宏不是定义，预处理期就展开了） */
#define LOG_LEVEL_DEBUG 0
#define LOG_LEVEL_INFO  1
#define LOG_LEVEL_ERROR 2

/* extern 声明："g_log_level 在某个 .c 里定义"，这里不分配内存 */
extern int g_log_level;

/* 公开接口：函数声明（实现藏在 logger.c） */
void log_message(int level, const char *msg);
int  log_total(void);   /* 只读访问模块私有状态的公开接口 */

#endif /* LOGGER_H */
