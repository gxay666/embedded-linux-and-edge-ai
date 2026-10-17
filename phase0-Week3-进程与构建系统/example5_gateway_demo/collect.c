/*
 * 示例 5（被 exec 的采集程序）：模拟周期采集传感器数据
 *
 * 用法（由网关 main 通过 execl 启动，也可以单独跑）：
 *   ./collect          # 正常模式：采集 3 次后正常退出
 *   ./collect crash    # 崩溃模式：启动即段错误（用来演示网关的重启逻辑）
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    printf("[collect] 采集进程启动, PID=%d\n", getpid());

    /* 崩溃模式：模拟程序 bug（空指针解引用 → SIGSEGV） */
    if (argc > 1 && strcmp(argv[1], "crash") == 0) {
        printf("[collect] 模拟崩溃：故意解引用空指针...\n");
        fflush(stdout);
        int *p = NULL;
        *p = 1;          /* 段错误！进程被 SIGSEGV 杀死 */
    }

    /* 正常模式：模拟周期采集（每次 1 秒，共 3 次） */
    for (int i = 1; i <= 3; i++) {
        sleep(1);
        printf("[collect] 第 %d 次采集: 温度=%.1f°C, 湿度=%d%%\n",
               i, 20.0 + (rand() % 100) / 10.0, 40 + rand() % 40);
        fflush(stdout);
    }

    printf("[collect] 采集完成，正常退出\n");
    return 0;
}
