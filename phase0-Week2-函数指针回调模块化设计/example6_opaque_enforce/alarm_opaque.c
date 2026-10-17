/*
 * 示例 6（好设计版实现）：结构体定义只在 .c 里 —— 外部看不到这三个成员
 */
#include "alarm_opaque.h"

#include <stdlib.h>

struct temp_alarm_t {
    float threshold;
    int   alarm_count;
    float max_temp;
};

temp_alarm_t *temp_alarm_create(float threshold) {
    temp_alarm_t *ta = malloc(sizeof(*ta));
    if (!ta) return NULL;
    ta->threshold = threshold;
    ta->alarm_count = 0;
    ta->max_temp = -1000.0f;
    return ta;
}

int temp_alarm_feed(temp_alarm_t *ta, float temp) {
    if (!ta) return 0;
    if (temp > ta->max_temp)
        ta->max_temp = temp;          /* 一致性维护藏在接口里，外部插不了手 */
    if (temp >= ta->threshold) {
        ta->alarm_count++;
        return 1;
    }
    return 0;
}

int temp_alarm_get_count(const temp_alarm_t *ta) {
    return ta ? ta->alarm_count : 0;
}

float temp_alarm_get_max(const temp_alarm_t *ta) {
    return ta ? ta->max_temp : 0.0f;
}

void temp_alarm_destroy(temp_alarm_t *ta) {
    free(ta);
}
