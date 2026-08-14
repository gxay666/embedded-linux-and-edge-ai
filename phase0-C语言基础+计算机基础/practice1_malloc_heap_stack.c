/*
 * 实践 1：用 GDB 打印指针地址，跟踪 malloc 返回的地址在哪个区间（heap 还是 stack）
 *
 * 目的：亲手确认「局部变量在 stack，malloc 内存在 heap，全局/静态在 data/bss，
 *       函数代码在 text」——通过地址差一眼区分。
 *
 * 编译（必须 -g -O0，否则优化会把变量优化掉，地址看不全）：
 *   gcc -g -O0 practice1_malloc_heap_stack.c -o practice1_malloc_heap_stack
 *
 * 直接跑：
 *   ./practice1_malloc_heap_stack
 *
 * 用 GDB 看（对应「实践 1 的参考命令」）：
 *   gdb ./practice1_malloc_heap_stack
 *   (gdb) break main
 *   (gdb) run
 *   (gdb) p/x malloc(4)      # 手动 malloc 看返回地址 → heap
 *   (gdb) p/x &some_local    # 对比局部变量地址       → stack
 *
 * 观察结论：malloc 的地址和局部变量地址差很多 → 一个在 heap，一个在 stack。
 */

#include <stdio.h>
#include <stdlib.h>

/* 全局/静态变量，都落在低地址区，但分属不同段 */
int g_init   = 100;   // data 段（已初始化）
int g_uninit;         // bss 段（未初始化，自动清零为 0）
static int s_global;  // bss 段（static 全局，作用域仅本文件）

int main(void) {
    static int s_local = 200;   // data 段（static 局部变量不在栈上！）
    int some_local = 1;         // stack 段（普通局部变量）
    int *p = malloc(sizeof(int));  // heap 段（动态分配）

    if (p == NULL) {
        perror("malloc");
        return 1;
    }
    *p = 42;

    printf("=== 进程内存布局：按地址区分五段 ===\n");
    printf("text  (main 函数地址)   : %p\n", (void*)main);
    printf("data  (g_init)          : %p\n", (void*)&g_init);
    printf("data  (s_local 静态)    : %p\n", (void*)&s_local);
    printf("bss   (g_uninit)        : %p\n", (void*)&g_uninit);
    printf("bss   (s_global 静态)   : %p\n", (void*)&s_global);
    printf("heap  (malloc 的 p)     : %p\n", (void*)p);
    printf("stack (some_local)      : %p\n", (void*)&some_local);

    /* 判断 p 落在哪个区间：和 some_local 比（局部在 stack，栈在高地址） */
    printf("\n=== 判断 heap vs stack ===\n");
    printf("&some_local = %p\n", (void*)&some_local);
    printf("p (malloc)  = %p\n", (void*)p);
    if ((void*)p > (void*)&some_local) {
        printf("→ malloc 地址比局部变量低（典型 Linux 布局：栈在高地址往下长，堆在低地址往上长）\n");
    } else {
        printf("→ 本平台栈/堆相对位置与常见 Linux 布局不同，正常，以实际地址为准\n");
    }

    free(p);   // 好习惯：malloc 用完要 free
    return 0;
}
