/*
 * 示例 5（实现文件）：全局变量的唯一定义处 + 模块私有实现
 */
#include "logger.h"

#include <stdio.h>

/* 全局变量的「唯一定义处」——全程序只有这一处 */
int g_log_level = LOG_LEVEL_INFO;

/* 模块私有状态：static 全局变量，其他文件看不到 */
static int g_total_logs = 0;

/* 模块私有函数：static 函数，其他文件调不了 */
static const char *level_name(int level) {
    switch (level) {
    case LOG_LEVEL_DEBUG: return "DEBUG";
    case LOG_LEVEL_INFO:  return "INFO ";
    case LOG_LEVEL_ERROR: return "ERROR";
    default:              return "?????";
    }
}

/* 公开接口：低于当前级别的日志直接丢弃 */
void log_message(int level, const char *msg) {
    if (level < g_log_level)
        return;
    g_total_logs++;
    printf("[%s] %s (累计 %d 条)\n", level_name(level), msg, g_total_logs);
}

/* 公开接口：私有状态 g_total_logs 的只读出口 */
int log_total(void) {
    return g_total_logs;
}
