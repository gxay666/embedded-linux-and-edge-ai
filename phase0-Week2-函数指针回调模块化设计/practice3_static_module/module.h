/*
 * 实践 3：用 static 限制模块内部函数，确保外部无法直接访问（对应原文动手实践 3）
 *
 * 设计一个「电压采集模块」：
 *   头文件只暴露 3 个公开接口；
 *   module.c 里的 ADC 采样、均值滤波、校准系数全是 static 私有 ——
 *   外部看不到也碰不到。
 *
 * 验证方法：
 *   make practice3        正常编译运行
 *   make practice3_break  用反面教材 main_break.c 故意违反规则，看编译报错
 */
#ifndef MODULE_H
#define MODULE_H

void  voltage_module_init(void);
void  voltage_set_cal(float gain);   /* 通过接口修改私有校准系数（可加校验） */
float voltage_read(void);            /* 读一次电压（内部走均值滤波） */

#endif /* MODULE_H */
