/*
 * 示例 6（坏设计版实现）：接口里本来维护着"count 和 max_temp 同步"的一致性
 */
#include "alarm_open.h"

void temp_alarm_open_init(temp_alarm_open_t *ta, float threshold) {
    ta->threshold = threshold;
    ta->alarm_count = 0;
    ta->max_temp = -1000.0f;
}

int temp_alarm_open_feed(temp_alarm_open_t *ta, float temp) {
    if (temp > ta->max_temp)
        ta->max_temp = temp;          /* 一致性：最高温度随喂入数据更新 */
    if (temp >= ta->threshold) {
        ta->alarm_count++;
        return 1;
    }
    return 0;
}
