/*
 * 示例 4（实现文件）：结构体定义只出现在 .c 里 —— 这就是"不透明"
 */
#include "sensor.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ★ 结构体定义只出现在 .c 里，外部（main.c）不知道它长什么样 ★ */
struct sensor_t {
    char  name[32];
    float value;
    float min;   /* 合法范围：接口里做校验用 */
    float max;
};

/* 模块私有函数：static → 其他文件看不到（笔记第 4 节） */
static int value_in_range(const sensor_t *s, float v) {
    return v >= s->min && v <= s->max;
}

sensor_t *sensor_create(const char *name) {
    sensor_t *s = malloc(sizeof(*s));
    if (!s) return NULL;
    snprintf(s->name, sizeof(s->name), "%s", name);
    s->value = 0.0f;
    s->min = -50.0f;
    s->max = 150.0f;
    return s;
}

int sensor_set_value(sensor_t *s, float value) {
    if (!s) return -1;
    if (!value_in_range(s, value)) {   /* 校验只能在接口里做，外部绕不过 */
        printf("[sensor] 拒绝写入 %.1f（合法范围 %.1f ~ %.1f）\n",
               value, s->min, s->max);
        return -1;
    }
    s->value = value;
    return 0;
}

float sensor_get_value(const sensor_t *s) {
    return s ? s->value : 0.0f;
}

void sensor_print(const sensor_t *s) {
    if (!s) return;
    printf("[sensor:%s] value=%.1f (范围 %.1f ~ %.1f)\n",
           s->name, s->value, s->min, s->max);
}

void sensor_destroy(sensor_t *s) {
    free(s);
}
