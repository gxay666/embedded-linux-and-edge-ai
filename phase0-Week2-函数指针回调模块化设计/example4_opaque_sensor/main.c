/*
 * 示例 4（使用方）：外部只拿得到一个 sensor_t * 指针，看不到内部
 */
#include "sensor.h"

#include <stdio.h>

int main(void) {
    sensor_t *temp = sensor_create("温度");

    /* 下面这些操作全部编不过 —— 这正是不透明指针的意义：
     *   printf("%zu\n", sizeof(sensor_t));   // ✗ 外部不知道结构体大小
     *   temp->value = 99.9f;                 // ✗ 看不到成员，无法直接改
     *   temp->min = -100.0f;                 // ✗ 无法绕过范围校验
     *   sensor_t s;                          // ✗ 栈上创建：编译器算不出 sizeof
     * （想看真实报错？把任意一行取消注释，重新 make example4 试试）
     */

    printf("写入 25.5 → %s\n",
           sensor_set_value(temp, 25.5f) == 0 ? "成功" : "失败");
    printf("写入 999  → %s（超出范围被接口拒绝）\n",
           sensor_set_value(temp, 999.0f) == 0 ? "成功" : "失败");
    sensor_print(temp);

    sensor_destroy(temp);   /* 用完必须释放：外部不能 free 私有实现，只能走接口 */
    return 0;
}
