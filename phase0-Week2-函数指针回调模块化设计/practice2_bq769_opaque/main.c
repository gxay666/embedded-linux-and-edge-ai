/*
 * 实践 2（使用方）：外部只拿得到 BQ769_t *，拿不到结构体内容
 */
#include "bq769.h"

#include <stdio.h>

int main(void) {
    /* 外部只拿得到指针：BQ769_t *bq */
    BQ769_t *bq = BQ769_Create(0x08);   /* BQ76920 默认 I2C 地址 0x08 */

    /* 下面的操作全部编不过 —— 不透明指针强制你走接口：
     *   bq->i2c_addr = 0x09;              // ✗ 看不到成员，无法改芯片地址
     *   bq->initialized = 1;              // ✗ 无法绕过 Init 的 ID 校验
     *   printf("%zu\n", sizeof(BQ769_t)); // ✗ 不知道结构体大小
     *   BQ769_t bq2;                      // ✗ 栈上创建编不过
     * （想看真实报错？把任意一行取消注释，重新 make practice2 试试）
     */

    if (BQ769_Init(bq) != 0) {
        printf("初始化失败，退出\n");
        BQ769_Destroy(bq);
        return 1;
    }

    uint16_t volts[5] = {0};
    int n = BQ769_ReadCellVoltages(bq, volts, 5);
    printf("读取 %d 串电芯电压:\n", n);
    for (int i = 0; i < n; i++)
        printf("  Cell%d = %u mV\n", i + 1, volts[i]);

    int16_t temp = 0;
    BQ769_ReadTemperature(bq, &temp);
    printf("温度 = %.1f°C\n", temp / 10.0);

    BQ769_Destroy(bq);   /* 用完走接口释放 */
    return 0;
}
