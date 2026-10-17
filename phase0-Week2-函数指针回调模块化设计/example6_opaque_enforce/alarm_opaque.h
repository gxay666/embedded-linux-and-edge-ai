/*
 * 示例 6（好设计版）：温度告警模块 —— 不透明指针
 *
 * 外部只有 5 个函数可用；threshold / alarm_count / max_temp 全在 .c 里：
 *   - 想伪造告警次数？没有接口，做不到
 *   - 想改阈值让所有温度都告警？没有接口，做不到
 *   - count 和 max_temp 的一致性由接口保证，外部破坏不了
 *
 * 对比实验：main.c 对两个版本做了同一组"恶意操作"，
 *           公开版全部得逞，不透明版全部编不过。
 *
 * 编译运行：make example6
 */
#ifndef ALARM_OPAQUE_H
#define ALARM_OPAQUE_H

/* 前向声明：只有类型名，没有内容 */
typedef struct temp_alarm_t temp_alarm_t;

temp_alarm_t *temp_alarm_create(float threshold);            /* 创建（内部 malloc） */
int   temp_alarm_feed(temp_alarm_t *ta, float temp);        /* 喂一个温度值，超阈值返回 1 */
int   temp_alarm_get_count(const temp_alarm_t *ta);         /* 查告警次数（只读） */
float temp_alarm_get_max(const temp_alarm_t *ta);           /* 查历史最高温（只读） */
void  temp_alarm_destroy(temp_alarm_t *ta);                 /* 释放 */

#endif /* ALARM_OPAQUE_H */
