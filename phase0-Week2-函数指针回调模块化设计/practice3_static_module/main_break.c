/*
 * 实践 3 反面教材：故意去调用模块私有函数/变量
 *
 * 编译会报错 —— 用这个错误验证「static 真的把访问挡住了」。
 *
 * 编译（预期失败）：
 *   gcc -g -O0 -Wall main_break.c module.c -o main_break
 * 预期报错（各编译器版本措辞略有差异）：
 *   error: 'adc_read_raw' undeclared (first use in this function)
 *   error: 'g_cal_gain' undeclared (first use in this function)
 *   （老版本编译器还可能报 warning: implicit declaration ...
 *     然后链接期报 undefined reference to 'adc_read_raw'）
 *
 * 快捷方式：make practice3_break
 */
#include "module.h"

int main(void) {
    adc_read_raw();      /* ✗ 编不过：别的文件看不到这个 static 函数 */
    g_cal_gain = 2.0f;   /* ✗ 编不过：别的文件看不到这个 static 变量 */
    return 0;
}
