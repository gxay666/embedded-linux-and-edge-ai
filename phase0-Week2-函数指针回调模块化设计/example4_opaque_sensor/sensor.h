/*
 * 示例 4：不透明指针（Opaque Pointer）—— 头文件只给类型名，不给结构体内容
 *
 * 注意这个头文件里只有：
 *   1. typedef struct sensor_t sensor_t;   ← 前向声明：只告诉编译器"有这么个类型"
 *   2. 5 个接口函数声明
 * 结构体真正的定义在 sensor.c 里 —— 外部不知道它多大、有什么成员。
 *
 * 外部能做的只有这 5 个函数；想直接改成员？没有接口，做不到。
 * → 数据只能通过合法的路径进出，校验逻辑不可能被绕过。
 *
 * 编译运行：make example4
 */
#ifndef SENSOR_H
#define SENSOR_H

/* 前向声明：只有类型名，没有内容 */
typedef struct sensor_t sensor_t;

/* 公开接口（外部唯一能用的东西） */
sensor_t *sensor_create(const char *name);       /* 创建句柄（内部 malloc） */
int       sensor_set_value(sensor_t *s, float value);
float     sensor_get_value(const sensor_t *s);
void      sensor_print(const sensor_t *s);
void      sensor_destroy(sensor_t *s);           /* 释放句柄 */

#endif /* SENSOR_H */
