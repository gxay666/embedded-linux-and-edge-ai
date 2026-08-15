/*
 * 示例 1：函数指针基础 —— 声明、赋值、调用、typedef、函数指针数组
 *
 * 目的：把「函数指针」的四种核心用法各跑一遍：
 *   1. 声明 + 两种赋值写法（&func 和 func 等价）
 *   2. 两种调用写法（(*fp)(x) 和 fp(x) 等价）
 *   3. typedef 简化类型名
 *   4. 函数指针数组（命令分发/状态机的雏形）
 *   5. 函数指针作为结构体成员（C 模拟"类的方法"）
 *
 * 编译：gcc -g -O0 example1_func_ptr_basic.c -o example1
 * 运行：./example1
 *
 * 配合 GDB 看（见笔记第 9 节）：
 *   (gdb) p/x say_hello     # 函数名 = 函数入口地址（text 段）
 *   (gdb) call fp(9)        # 通过函数指针调用
 */

#include <stdio.h>

/* 两个普通函数，之后被函数指针指向 */
void say_hello(int x) { printf("  [say_hello] 参数 = %d\n", x); }
void say_bye(int x)   { printf("  [say_bye]   参数 = %d\n", x); }

/* typedef：把难读的函数指针类型起个名字，之后当普通类型用 */
typedef void (*func_ptr_t)(int);

int main(void) {
    /* 1. 声明函数指针 + 两种赋值写法（等价） */
    void (*fp)(int);
    fp = &say_hello;   /* 显式取地址 */
    fp = say_hello;    /* 函数名自动退化为地址（和数组名一样），两种写法等价 */

    /* 2. 两种调用写法（等价） */
    printf("=== 两种调用写法 ===\n");
    (*fp)(100);   /* 先解引用再调用 */
    fp(200);      /* 直接调用（更常用） */

    /* 3. typedef 之后和普通类型一样用 */
    printf("\n=== typedef 后的用法 ===\n");
    func_ptr_t f1 = say_hello;
    func_ptr_t f2 = say_bye;
    f1(1);
    f2(2);

    /* 4. 函数指针数组：用下标选择"调哪个函数"（命令分发雏形） */
    printf("\n=== 函数指针数组（命令分发） ===\n");
    func_ptr_t cmd_table[] = { say_hello, say_bye };
    printf("cmd_table 里存的是函数入口地址:\n");
    for (int i = 0; i < 2; i++)
        printf("  cmd_table[%d] = %p\n", i, (void *)cmd_table[i]);
    cmd_table[0](10);   /* 调 say_hello(10) */
    cmd_table[1](20);   /* 调 say_bye(20) */

    /* 5. 函数指针作为结构体成员（C 模拟"类的方法"，Linux 驱动常见） */
    printf("\n=== 函数指针作为结构体成员 ===\n");
    struct ops {
        func_ptr_t on_start;
        func_ptr_t on_stop;
    } machine = { say_hello, say_bye };
    machine.on_start(1);
    machine.on_stop(2);

    return 0;
}

/*
 * 易错点提醒（笔记第 1 节）：
 *   void (*fp)(int)    → fp 是「函数指针」，指向 函数(int)→void
 *   void *fp(int)      → fp 是「函数」，接收 int 返回 void* —— 差一对括号，意思完全不同
 */
