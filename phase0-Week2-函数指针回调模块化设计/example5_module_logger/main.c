/*
 * 示例 5（使用方）：跨文件共享 extern 变量 + 只能走公开接口
 */
#include "logger.h"

#include <stdio.h>

int main(void) {
    log_message(LOG_LEVEL_DEBUG, "这条被过滤（低于 INFO）");
    log_message(LOG_LEVEL_INFO,  "系统启动");
    log_message(LOG_LEVEL_ERROR, "传感器离线");

    /* 跨文件共享：main.c 里直接读写 logger.c 中定义的 g_log_level
     * （能这样用，正是因为 .h 里有 extern 声明） */
    printf("当前日志级别 = %d\n", g_log_level);
    g_log_level = LOG_LEVEL_DEBUG;   /* 调低级别，DEBUG 也能打出来 */
    log_message(LOG_LEVEL_DEBUG, "现在能打印了");

    /* 私有状态的只读出口：外部看不到 g_total_logs，只能问 log_total() */
    printf("累计日志数 = %d\n", log_total());

    /* 下面的调用全部编不过 —— 它们是 logger.c 的私有实现：
     *   g_total_logs++;        // ✗ 其他文件看不见这个 static 变量
     *   level_name(1);         // ✗ static 函数，外部调不了
     */

    return 0;
}
