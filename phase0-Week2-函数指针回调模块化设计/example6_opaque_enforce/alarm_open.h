/*
 * 示例 6（坏设计版）：温度告警模块 —— 结构体公开
 *
 * 外部能直接碰到 threshold / alarm_count / max_temp：
 *   1. ta->alarm_count = 999;   想伪造多少次告警就伪造多少次
 *   2. ta->threshold = -1000;   让任何温度都触发"告警"
 * 模块想维护的"一致性"（count 和 max_temp 应同步）形同虚设 ——
 * 外部绕过接口改成员后，两者立刻不一致。
 *
 * 编译运行：make example6（和好设计版对比看）
 */
#ifndef ALARM_OPEN_H
#define ALARM_OPEN_H

typedef struct {
    float threshold;      /* 告警阈值（°C） */
    int   alarm_count;    /* 累计告警次数 */
    float max_temp;       /* 历史最高温度（本应由模块自己维护） */
} temp_alarm_open_t;

void temp_alarm_open_init(temp_alarm_open_t *ta, float threshold);
int  temp_alarm_open_feed(temp_alarm_open_t *ta, float temp);   /* 超阈值返回 1 并计数 */

#endif /* ALARM_OPEN_H */
