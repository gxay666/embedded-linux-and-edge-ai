/*
 * 实践 2：写函数交换两个 char * 指针（用二级指针），对比不用二级指针为什么不行
 *
 * 目的：搞懂「改指针指向的值」 vs 「改指针本身」的区别。
 *   - 要改指针指向的值（*p） → 传一级指针即可
 *   - 要改指针本身（让它指向新的字符串） → 必须传二级指针 char**
 *
 * 编译：
 *   gcc -g -O0 practice2_swap_ptr.c -o practice2_swap_ptr
 * 运行：
 *   ./practice2_swap_ptr
 */

#include <stdio.h>

/* ❌ 错误版本：只交换了「指针的拷贝」，外层指针根本没动 */
void swap_wrong(char *a, char *b) {
    char *tmp = a;
    a = b;
    b = tmp;
    /* a、b 是 main 里 x、y 的拷贝（传值），改了它们不影响外层的 x、y */
}

/* ✅ 正确版本：传二级指针，改 *pa / *pb 才能动到外层的 x、y 本身 */
void swap_right(char **pa, char **pb) {
    char *tmp = *pa;   // tmp 存的是「x 指向的字符串地址」
    *pa = *pb;         // 让外层 x 指向 y 原来指向的字符串
    *pb = tmp;         // 让外层 y 指向 x 原来指向的字符串
}

int main(void) {
    char *x = "hello";
    char *y = "world";

    printf("初始      : x=%s y=%s\n", x, y);

    swap_wrong(x, y);   // 传的是 x、y 的值（地址），函数里改的是拷贝
    printf("错误版之后: x=%s y=%s  (没换！)\n", x, y);

    swap_right(&x, &y); // 传的是 x、y 自己的地址，函数里改 *pa/*pb 才生效
    printf("正确版之后: x=%s y=%s  (换了！)\n", x, y);

    return 0;
}
