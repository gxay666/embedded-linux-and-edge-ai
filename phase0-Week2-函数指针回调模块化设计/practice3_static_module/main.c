/*
 * 实践 3（使用方）：外部只能通过公开接口使用模块
 */
#include "module.h"

#include <stdio.h>

int main(void) {
    voltage_module_init();

    printf("=== 通过公开接口使用电压模块 ===\n");
    printf("校准前(增益1.0): %.1f mV\n", voltage_read());
    printf("校准前(增益1.0): %.1f mV\n", voltage_read());

    voltage_set_cal(1.5f);   /* 私有状态只能通过接口改 */
    printf("校准后(增益1.5): %.1f mV\n", voltage_read());
    printf("校准后(增益1.5): %.1f mV\n", voltage_read());

    /* 下面的调用全部编不过 —— static 把模块私有函数/变量挡住了：
     *   adc_read_raw();            // ✗ 其他文件看不到这个 static 函数
     *   average_filter(buf, 8);    // ✗ 其他文件看不到这个 static 函数
     *   g_cal_gain = 2.0f;         // ✗ 其他文件改不了这个 static 变量
     *   g_adc_buf[0] = 1.0f;       // ✗ 其他文件改不了这个 static 变量
     * 想看真实报错？运行 make practice3_break（用 main_break.c 故意违反规则）
     */

    return 0;
}
