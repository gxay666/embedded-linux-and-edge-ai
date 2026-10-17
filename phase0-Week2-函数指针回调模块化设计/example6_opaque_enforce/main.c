/*
 * 示例 6（对比演示）：同一个模块两种设计，同一组"恶意操作"
 *
 * 第 1 幕：公开结构体版 —— 正常使用后，外部直接改成员 → 全部得逞
 * 第 2 幕：不透明指针版 —— 同样的恶意操作，全部编不过（注释展示）
 *
 * 编译运行：make example6
 */
#include "alarm_open.h"
#include "alarm_opaque.h"

#include <stdio.h>

int main(void) {
    printf("================ 第 1 幕：公开结构体版（坏设计） ================\n");
    {
        temp_alarm_open_t ta;
        temp_alarm_open_init(&ta, 60.0f);   /* 阈值 60°C */

        printf("正常喂温度: 25 -> %s, 70 -> %s, 80 -> %s\n",
               temp_alarm_open_feed(&ta, 25.0f) ? "告警" : "正常",
               temp_alarm_open_feed(&ta, 70.0f) ? "告警" : "正常",
               temp_alarm_open_feed(&ta, 80.0f) ? "告警" : "正常");
        printf("接口看到的数据: 告警 %d 次, 最高温 %.1f°C\n",
               ta.alarm_count, ta.max_temp);

        /* ---- 外部代码绕过接口，直接改成员（全部得逞） ---- */
        ta.alarm_count = 999;        /* ✅ 编译通过：伪造告警次数 */
        ta.threshold = -1000.0f;     /* ✅ 编译通过：改阈值，任何温度都告警 */

        printf("\n【绕过成功】外部直接执行了:\n");
        printf("  ta.alarm_count = 999;\n  ta.threshold = -1000.0f;\n");
        printf("伪造后的数据: 告警 %d 次 (真实只有 2 次！)\n", ta.alarm_count);
        printf("再喂 10°C: %s (阈值被改成 -1000，10°C 也告警了)\n",
               temp_alarm_open_feed(&ta, 10.0f) ? "告警" : "正常");
        printf("注意: 伪造 count 后 max_temp 还是 %.1f —— 数据已经不一致\n",
               ta.max_temp);
    }

    printf("\n================ 第 2 幕：不透明指针版（好设计） ================\n");
    {
        temp_alarm_t *ta = temp_alarm_create(60.0f);   /* 阈值 60°C */

        printf("正常喂温度: 25 -> %s, 70 -> %s, 80 -> %s\n",
               temp_alarm_feed(ta, 25.0f) ? "告警" : "正常",
               temp_alarm_feed(ta, 70.0f) ? "告警" : "正常",
               temp_alarm_feed(ta, 80.0f) ? "告警" : "正常");
        printf("接口看到的数据: 告警 %d 次, 最高温 %.1f°C\n",
               temp_alarm_get_count(ta), temp_alarm_get_max(ta));

        /* ---- 同样的恶意操作：一条都编不过 ----
         *   ta->alarm_count = 999;    // ✗ error: invalid use of incomplete type
         *   ta->threshold = -1000;    // ✗ 同上
         *   （想看真实报错？取消注释任意一行，重新 make example6 试试）
         */
        printf("\n【强制走接口】想伪造数据？没有接口，做不到 —— 编译期直接拒绝\n");
        printf("外部能做的只有: feed / get_count / get_max —— 数据永远可信\n");

        temp_alarm_destroy(ta);
    }

    return 0;
}
