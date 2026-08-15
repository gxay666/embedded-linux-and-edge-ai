/*
 * 示例 3：回调机制 —— 模拟 MQTT 消息回调（Phase 1 Week 14 会真用上）
 *
 * 目的：理解真实框架里回调的三个要素：
 *   1. 注册：mqtt_set_callback(你的函数, 你的数据)
 *   2. 触发：库在"收到消息"这个时机回头调用你的函数
 *   3. user_data：注册时塞进去的上下文，触发时原样还回来
 *
 * 关键点：同一个 on_sensor_data 回调服务两个传感器，
 *         靠 user_data 区分"这条消息该更新谁"。
 *         这就是 C 语言手工实现的"闭包"。
 *
 * 编译：gcc -g -O0 example3_callback_mqtt.c -o example3
 * 运行：./example3
 */

#include <stdio.h>
#include <stdlib.h>   /* atof */

/* ================= 模拟的 MQTT 库（只演示回调，不真连网络） ================= */

/* 回调原型：topic=主题，payload=消息内容，user_data=注册时的上下文 */
typedef void (*mqtt_msg_cb_t)(const char *topic, const char *payload, void *user_data);

/* 库内部私有保存回调 + 上下文（static：外面碰不到，正是笔记第 4 节的写法） */
static mqtt_msg_cb_t g_cb = NULL;
static void *g_user_data = NULL;

/* 注册回调：真实项目是 MQTTClient_setCallbacks(...) */
void mqtt_set_callback(mqtt_msg_cb_t cb, void *user_data) {
    g_cb = cb;
    g_user_data = user_data;
}

/* 模拟库收到一条消息：真实项目这里是网络线程收到数据后调用 */
void mqtt_simulate_recv(const char *topic, const char *payload) {
    printf("[mqtt库] 收到消息 topic=%s payload=%s\n", topic, payload);
    if (g_cb)
        g_cb(topic, payload, g_user_data);   /* ← 回头调用你注册的函数 */
}

/* ================= 你的应用层 ================= */

struct sensor {
    const char *name;
    float value;
};

/* 一个回调服务两个对象：靠 user_data 区分是哪个传感器 */
void on_sensor_data(const char *topic, const char *payload, void *user_data) {
    struct sensor *s = (struct sensor *)user_data;   /* 取回上下文 */
    s->value = (float)atof(payload);
    printf("[你的回调] %s 更新为 %.1f\n", s->name, s->value);
}

int main(void) {
    struct sensor temp = {"温度", 0.0f};
    struct sensor humi = {"湿度", 0.0f};

    /* 注册：告诉库「收到消息时调 on_sensor_data，上下文是 &temp」 */
    mqtt_set_callback(on_sensor_data, &temp);
    mqtt_simulate_recv("home/temp", "25.6");

    /* 换上下文再注册：同一个函数，服务另一个对象 */
    mqtt_set_callback(on_sensor_data, &humi);
    mqtt_simulate_recv("home/humi", "61.2");

    return 0;
}
