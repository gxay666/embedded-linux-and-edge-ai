/*
 * 实践 3（实现文件）：所有内部细节都是 static —— 这就是 C 的"封装"
 */
#include "module.h"

#include <stdlib.h>

#define ADC_BUF_LEN 8

/* 模块私有状态：static 全局变量，其他文件看不到也改不了 */
static float g_cal_gain = 1.0f;        /* 校准系数 */
static float g_adc_buf[ADC_BUF_LEN];   /* 采样缓冲（均值滤波用） */

/* 模块私有函数 1：模拟 ADC 采样（真实项目里是 HAL_ADC_GetValue） */
static int adc_read_raw(void) {
    return rand() % 1000;   /* 0 ~ 999 的原始值 */
}

/* 模块私有函数 2：均值滤波（平均掉噪声） */
static float average_filter(const float *buf, int n) {
    float sum = 0.0f;
    for (int i = 0; i < n; i++)
        sum += buf[i];
    return sum / n;
}

/* 公开接口：初始化 */
void voltage_module_init(void) {
    srand(42);   /* 固定种子，输出可复现，方便对比 */
    for (int i = 0; i < ADC_BUF_LEN; i++)
        g_adc_buf[i] = 0.0f;
}

/* 公开接口：设置校准系数 —— 私有变量的唯一修改入口，还能拒绝非法值 */
void voltage_set_cal(float gain) {
    if (gain <= 0.0f) return;   /* 非法校准值直接拒绝（私有状态受保护） */
    g_cal_gain = gain;
}

/* 公开接口：读一次电压（内部调用两个私有函数，外部无感） */
float voltage_read(void) {
    static int idx = 0;   /* static 局部变量：记住上次写到哪个位置 */
    g_adc_buf[idx % ADC_BUF_LEN] = adc_read_raw() * g_cal_gain;
    idx++;
    return average_filter(g_adc_buf, ADC_BUF_LEN);
}
