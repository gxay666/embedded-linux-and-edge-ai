/*
 * 实践 3：定义结构体，用 sizeof 看大小，加 #pragma pack(1) 再看
 *
 * 目的：理解「结构体内存对齐」——编译器为了 CPU 访问效率，会在成员之间塞 padding，
 *       导致 sizeof(struct) 大于「所有成员大小之和」。#pragma pack(1) 可取消对齐。
 *
 * 编译：
 *   gcc -g -O0 practice3_struct_align.c -o practice3_struct_align
 * 运行：
 *   ./practice3_struct_align
 */

#include <stdio.h>
#include <stddef.h>   // offsetof 宏，看每个成员相对结构体开头的偏移

/* 默认对齐：编译器按「最大成员对齐要求」排布，中间会补 padding */
struct sensor {
    char  type;      // 1 字节，偏移 0
    int   value;     // 4 字节，需 4 字节对齐 → 前面补 3 字节 padding，偏移 4
    char  unit;      // 1 字节，偏移 8
    // 结构体整体大小要能被「最大对齐数 4」整除 → 末尾再补 3 字节 padding
    // 所以 sizeof = 12，而成员实际只占 1+4+1 = 6 字节
};

/* #pragma pack(1)：按 1 字节对齐，取消所有 padding */
#pragma pack(push, 1)
struct sensor_packed {
    char  type;      // 偏移 0
    int   value;     // 偏移 1（紧接着，不再对齐）
    char  unit;      // 偏移 5
    // sizeof = 1+4+1 = 6
};
#pragma pack(pop)

int main(void) {
    struct sensor        s;
    struct sensor_packed sp;

    printf("=== 结构体内存对齐对比 ===\n");
    printf("默认对齐 struct sensor        : sizeof = %zu 字节\n", sizeof(s));
    printf("#pragma pack(1) sensor_packed : sizeof = %zu 字节\n", sizeof(sp));
    printf("\n");

    printf("=== 各成员偏移量（默认对齐）===\n");
    printf("type  偏移 = %zu\n", offsetof(struct sensor, type));
    printf("value 偏移 = %zu  (前面有 padding)\n", offsetof(struct sensor, value));
    printf("unit  偏移 = %zu\n", offsetof(struct sensor, unit));
    printf("\n");

    printf("=== 各成员偏移量（pack(1) 紧凑）===\n");
    printf("type  偏移 = %zu\n", offsetof(struct sensor_packed, type));
    printf("value 偏移 = %zu  (紧跟 type，无 padding)\n", offsetof(struct sensor_packed, value));
    printf("unit  偏移 = %zu\n", offsetof(struct sensor_packed, unit));

    return 0;
}
