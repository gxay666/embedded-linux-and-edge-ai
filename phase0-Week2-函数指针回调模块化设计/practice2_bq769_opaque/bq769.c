/*
 * 实践 2（实现文件）：BQ769 驱动不透明指针改造版
 *
 * PC 上没有真芯片，I2C 部分用「假寄存器表」模拟；
 * 真实项目里把 i2c_read_reg / i2c_write_reg 换成
 * HAL_I2C_Mem_Read / HAL_I2C_Mem_Write 即可，其余结构不动。
 */
#include "bq769.h"

#include <stdio.h>
#include <stdlib.h>

/* ★★★ 结构体定义只出现在 .c 里 —— 这就是"不透明"的含义 ★★★ */
struct BQ769_t {
    uint8_t  i2c_addr;        /* 芯片 I2C 地址 */
    uint8_t  chip_id_ok;      /* Init 时读回芯片 ID 校验结果 */
    uint16_t cell_voltage[5]; /* 5 串电芯电压（mV） */
    int16_t  temperature;     /* 温度（0.1°C） */
    int      initialized;
};

/* ===== 模拟 I2C 总线上的寄存器（替代真实硬件，仅演示用） ===== */
static uint16_t g_fake_regs[32];

static void mock_load_defaults(void) {
    g_fake_regs[0x00] = 0x7692;   /* 芯片 ID 寄存器（BQ76920 的 ID） */
    g_fake_regs[0x10] = 3850;     /* Cell1 = 3.850 V */
    g_fake_regs[0x11] = 3825;     /* Cell2 = 3.825 V */
    g_fake_regs[0x12] = 3890;     /* Cell3 = 3.890 V */
    g_fake_regs[0x13] = 3830;     /* Cell4 = 3.830 V */
    g_fake_regs[0x14] = 3865;     /* Cell5 = 3.865 V */
    g_fake_regs[0x1F] = 256;      /* 温度 = 25.6°C（单位 0.1°C） */
}

/* ===== 模块私有函数（static）：外部调不了，这正是实践 3 讲的东西 ===== */

/* I2C 写寄存器（真实项目：HAL_I2C_Mem_Write） */
static int i2c_write_reg(uint8_t addr, uint8_t reg, uint16_t val) {
    (void)addr;
    if (reg < 32)
        g_fake_regs[reg] = val;
    return 0;
}

/* I2C 读寄存器（真实项目：HAL_I2C_Mem_Read） */
static int i2c_read_reg(uint8_t addr, uint8_t reg, uint16_t *val) {
    (void)addr;
    if (!val || reg >= 32)
        return -1;
    *val = g_fake_regs[reg];
    return 0;
}

/* CRC-8（多项式 0x07）：真实 BQ76920 数据带 CRC，读回来先校验再信 */
static uint8_t crc8(const uint8_t *buf, int len) {
    uint8_t crc = 0;
    for (int i = 0; i < len; i++) {
        crc ^= buf[i];
        for (int b = 0; b < 8; b++)
            crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x07) : (uint8_t)(crc << 1);
    }
    return crc;
}

/* ===== 公开接口实现（头文件里声明的那些） ===== */

BQ769_t *BQ769_Create(uint8_t i2c_addr) {
    BQ769_t *bq = malloc(sizeof(*bq));
    if (!bq) return NULL;
    bq->i2c_addr    = i2c_addr;
    bq->chip_id_ok  = 0;
    bq->initialized = 0;
    return bq;
}

int BQ769_Init(BQ769_t *bq) {
    uint16_t chip_id = 0;
    if (!bq) return -1;

    mock_load_defaults();
    /* 真实项目：Init 里通常会先写配置寄存器（如充放电保护阈值），再读 ID 校验 */
    i2c_write_reg(bq->i2c_addr, 0x01, 0x0003);
    i2c_read_reg(bq->i2c_addr, 0x00, &chip_id);
    if (chip_id != 0x7692) {   /* ID 不对 → 拒绝初始化，外部绕不过这个校验 */
        printf("[BQ769] 芯片 ID 校验失败: 0x%04X\n", chip_id);
        return -2;
    }
    bq->chip_id_ok  = 1;
    bq->initialized = 1;
    printf("[BQ769] 初始化成功 (i2c_addr=0x%02X, chip_id=0x%04X)\n",
           bq->i2c_addr, chip_id);
    return 0;
}

int BQ769_ReadCellVoltages(BQ769_t *bq, uint16_t *out, int n) {
    uint8_t raw[5 * 2] = {0};
    uint8_t crc;
    if (!bq || !bq->initialized || !out || n <= 0)
        return -1;
    if (n > 5) n = 5;   /* 芯片最多 5 串 */

    for (int i = 0; i < n; i++) {
        i2c_read_reg(bq->i2c_addr, (uint8_t)(0x10 + i), &bq->cell_voltage[i]);
        raw[i * 2]     = (uint8_t)(bq->cell_voltage[i] & 0xFF);
        raw[i * 2 + 1] = (uint8_t)(bq->cell_voltage[i] >> 8);
        out[i] = bq->cell_voltage[i];
    }

    /* 真实项目：这里和芯片返回的 CRC 字节比对，不一致就报错重读 */
    crc = crc8(raw, n * 2);
    printf("[BQ769] 读 %d 串电压完成，CRC-8 = 0x%02X\n", n, crc);
    return n;
}

int BQ769_ReadTemperature(BQ769_t *bq, int16_t *out) {
    uint16_t raw = 0;
    if (!bq || !bq->initialized || !out)
        return -1;
    i2c_read_reg(bq->i2c_addr, 0x1F, &raw);
    bq->temperature = (int16_t)raw;   /* 单位 0.1°C */
    *out = bq->temperature;
    return 0;
}

void BQ769_Destroy(BQ769_t *bq) {
    free(bq);
}
