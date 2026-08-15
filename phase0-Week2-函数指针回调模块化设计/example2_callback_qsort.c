/*
 * 示例 2：回调机制 —— 标准库 qsort 是「回调」最经典的例子
 *
 * 目的：理解「回调 = 把自己的函数交给别人，让别人在某个时机回头调用」。
 *   qsort 负责"怎么排序"（算法流程：分治、交换、递归），
 *   "两个元素谁大谁小"由你的比较函数决定 —— 排序流程里回头调用你。
 *
 * 注意比较函数的原型必须匹配 qsort 的约定：
 *   int (*compar)(const void *, const void *)
 * 这就是「框架定接口，你填实现」。
 *
 * 编译：gcc -g -O0 example2_callback_qsort.c -o example2
 * 运行：./example2
 */

#include <stdio.h>
#include <stdlib.h>

/* 升序比较：a < b 返回负数，a == b 返回 0，a > b 返回正数 */
int cmp_int_asc(const void *a, const void *b) {
    return *(const int *)a - *(const int *)b;
}

/* 降序比较：换个比较函数，qsort 流程一行不用改 */
int cmp_int_desc(const void *a, const void *b) {
    return *(const int *)b - *(const int *)a;
}

int main(void) {
    int arr[] = {5, 2, 8, 1, 9, 3};
    int n = (int)(sizeof(arr) / sizeof(arr[0]));

    /* 同一个 qsort，传不同的比较函数 → 完全不同的排序结果 */
    qsort(arr, n, sizeof(int), cmp_int_asc);
    printf("升序: ");
    for (int i = 0; i < n; i++) printf("%d ", arr[i]);
    printf("\n");

    qsort(arr, n, sizeof(int), cmp_int_desc);
    printf("降序: ");
    for (int i = 0; i < n; i++) printf("%d ", arr[i]);
    printf("\n");

    /* 比较函数本身也是一个地址（text 段） */
    printf("cmp_int_asc 的入口地址 = %p\n", (void *)cmp_int_asc);

    return 0;
}
