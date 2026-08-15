/*
 * 实践 2：BQ769 驱动「不透明指针」改造版（对应原文动手实践 2）
 *
 * 背景：你真实项目的 Int_BQ769.c，头文件把结构体完全公开，
 *       外部任何代码都能直接改 pBq->xxx 成员，绕过校验。
 *
 * 改造后的头文件只给三样东西：
 *   1. typedef struct BQ769_t BQ769_t;   ← 前向声明，没有结构体内容
 *   2. 接口函数声明
 *   3. 必要的类型（这里用 <stdint.h> 的 uint8_t 等）
 * 外部只能拿到 BQ769_t * 指针，看不到内部字段，只能走接口。
 *
 * 改造完真实项目后的对照检查（笔记第 3 节四步）：
 *   1. Int_BQ769.h 删结构体定义，只留 typedef + 接口声明
 *   2. 结构体定义挪进 Int_BQ769.c
 *   3. 外部直接访问成员的代码 → 全部改成接口调用
 *   4. 重新编译，编译器会帮你列出所有越界访问
 *
 * 编译运行：make practice2
 */
#ifndef BQ769_H
#define BQ769_H

#include <stdint.h>

/* 前向声明：只有类型名，没有内容 —— 这就是"不透明" */
typedef struct BQ769_t BQ769_t;

/* 公开接口（外部唯一能用的东西） */
BQ769_t *BQ769_Create(uint8_t i2c_addr);                       /* 创建句柄（内部 malloc） */
int      BQ769_Init(BQ769_t *bq);                              /* 初始化芯片（含 ID 校验） */
int      BQ769_ReadCellVoltages(BQ769_t *bq, uint16_t *out, int n);  /* 读电芯电压（mV） */
int      BQ769_ReadTemperature(BQ769_t *bq, int16_t *out);     /* 读温度（0.1°C） */
void     BQ769_Destroy(BQ769_t *bq);                           /* 释放句柄 */

#endif /* BQ769_H */
