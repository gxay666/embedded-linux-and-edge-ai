/*
 * 实践 1：用函数指针实现一个简单的事件分发器（对应原文动手实践 1）
 *
 * 核心三件事：注册回调 → 触发事件 → 回调被调用
 *
 * 设计（仿照嵌入式真实框架的简化版）：
 *   - 事件类型用枚举表示
 *   - 每个事件可以挂多个回调（回调链）
 *   - 注册时可以携带 user_data，触发时原样传回
 *
 * 真实框架对照：
 *   - FreeRTOS 定时器：xTimerCreate(回调, ...)
 *   - epoll：epoll_event.data.ptr 就是 user_data 的另一种形式
 *   - MQTT：MQTTClient_setCallbacks(...)
 *
 * 编译运行：make practice1
 *
 * 进阶练习（做完这个再做，笔记第 10 节）：
 *   给它加 dispatcher_unregister()（注销回调）和按优先级排序的触发顺序。
 */

#include <stdio.h>
#include <string.h>

/* 事件类型：最后一项 EVENT_MAX 不是事件，是"事件总数"（枚举技巧） */
typedef enum {
    EVENT_SYSTEM_BOOT = 0,   /* 系统启动 */
    EVENT_TEMP_ALARM,        /* 温度告警 */
    EVENT_BATT_LOW,          /* 电量低 */
    EVENT_MAX                /* 事件总数（不是事件！只用来定数组大小） */
} event_type_t;

/* 回调原型：触发时把 事件类型 + 事件数据 + 注册时的 user_data 都传给你 */
typedef void (*event_handler_t)(event_type_t ev, const void *ev_data, void *user_data);

/* 回调链的每个节点 */
#define MAX_HANDLERS_PER_EVENT 4
typedef struct {
    event_handler_t fn;
    void *user_data;
} handler_entry_t;

/* 分发器：每个事件一条回调链 */
typedef struct {
    handler_entry_t handlers[EVENT_MAX][MAX_HANDLERS_PER_EVENT];
    int count[EVENT_MAX];   /* 每个事件当前挂了多少个回调 */
} dispatcher_t;

/* 注册：给指定事件追加一个回调（返回 0 成功，-1 回调链已满） */
int dispatcher_register(dispatcher_t *d, event_type_t ev,
                        event_handler_t fn, void *user_data) {
    if (d->count[ev] >= MAX_HANDLERS_PER_EVENT)
        return -1;   /* 回调链满了：真实框架要么返回错误，要么扩容 */
    d->handlers[ev][d->count[ev]].fn = fn;
    d->handlers[ev][d->count[ev]].user_data = user_data;
    d->count[ev]++;
    return 0;
}

/* 触发：按注册顺序依次调用该事件的所有回调 */
void dispatcher_trigger(dispatcher_t *d, event_type_t ev, const void *ev_data) {
    for (int i = 0; i < d->count[ev]; i++)
        d->handlers[ev][i].fn(ev, ev_data, d->handlers[ev][i].user_data);
}

/* 温度告警的事件数据：触发时把数据带上 */
typedef struct {
    float temperature;
    float threshold;
} temp_event_data_t;

/* ---- 用户注册的回调们 ---- */

/* 温度告警回调：同一个函数注册两次，靠 user_data 区分是哪个对象 */
void on_temp_alarm(event_type_t ev, const void *ev_data, void *user_data) {
    const temp_event_data_t *d = ev_data;
    const char *who = (const char *)user_data;
    (void)ev;
    printf("  [%s 的回调] 温度告警！当前 %.1f°C，阈值 %.1f°C\n",
           who, d->temperature, d->threshold);
}

/* 电量低回调：ev_data 指向一个 int（剩余电量百分比） */
void on_batt_low(event_type_t ev, const void *ev_data, void *user_data) {
    const char *who = (const char *)user_data;
    (void)ev;
    printf("  [%s 的回调] 电量低！剩余 %d%%\n", who, *(const int *)ev_data);
}

/* 系统启动回调：数据都不要，只打日志 */
void on_boot_log(event_type_t ev, const void *ev_data, void *user_data) {
    (void)ev; (void)ev_data; (void)user_data;
    printf("  [系统日志] 系统启动，初始化完成\n");
}

int main(void) {
    dispatcher_t d;
    memset(&d, 0, sizeof(d));   /* 分发器清零：count 全部归 0 */

    /* ===== 注册：把「发生什么事时做什么」提前登记好 ===== */
    dispatcher_register(&d, EVENT_TEMP_ALARM, on_temp_alarm, "BMS 板");
    dispatcher_register(&d, EVENT_TEMP_ALARM, on_temp_alarm, "充电柜");
    dispatcher_register(&d, EVENT_BATT_LOW,   on_batt_low,   "BMS 板");
    dispatcher_register(&d, EVENT_SYSTEM_BOOT, on_boot_log,   NULL);

    /* ===== 触发：采集线程/主循环里一旦条件满足，就触发事件 =====
     * 注意：触发方完全不知道有哪些回调、回调里做了什么 —— 这就是解耦 */
    temp_event_data_t temp = { 62.5f, 60.0f };
    int batt = 15;

    printf("=== 触发 EVENT_TEMP_ALARM（两个回调依次执行） ===\n");
    dispatcher_trigger(&d, EVENT_TEMP_ALARM, &temp);

    printf("\n=== 触发 EVENT_BATT_LOW ===\n");
    dispatcher_trigger(&d, EVENT_BATT_LOW, &batt);

    printf("\n=== 触发 EVENT_SYSTEM_BOOT ===\n");
    dispatcher_trigger(&d, EVENT_SYSTEM_BOOT, NULL);

    return 0;
}
