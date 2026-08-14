# Phase 0 Week 1：C 语言深挖 —— 指针、内存、结构体

> **时间**：2026.08.17 ~ 2026.08.23
> **目标**：把"能用但不懂"的 C 语言地基搞懂，特别是指针、内存、结构体这三块，为后面 APUE 和嵌入式 Linux 打底。
> **对应原文**：《学习路线-嵌入式Linux+边缘AI.md》Phase 0 Week 1

---

## 目录

- [1. 指针本质](#1-指针本质)
- [2. 指针与数组](#2-指针与数组)
- [3. 二级指针](#3-二级指针)
- [4. 内存布局（text/data/bss/heap/stack）](#4-内存布局)
- [5. 结构体内存对齐](#5-结构体内存对齐)
- [6. const 与指针](#6-const-与指针)
- [7. 动手实践清单](#7-动手实践清单)
- [8. 本周产出检查清单](#8-本周产出检查清单)
- [9. GCC 编译器入门](#9-gcc-编译器入门)
- [10. GDB 调试器入门](#10-gdb-调试器入门)

---

## 1. 指针本质

### 一句话总结

**指针是一个"存地址的变量"。** `int *p` 里，`p` 是变量，它的值是某个内存地址；`*p` 是解引用，读的是"p 指向的那个地址里存的值"。

### 关键区分（最常见的误区）

| 写法 | 含义 |
|------|------|
| `int *p` | 声明：p 是一个指针变量，指向 int |
| `p` | p 本身（一个地址值） |
| `*p` | 解引用：p 指向的那个 int |
| `&x` | 取地址：变量 x 的地址 |
| `int *p = &x` | 让 p 指向 x |

### 代码示例

```c
#include <stdio.h>

int main(void) {
    int x = 42;        // 一个普通的 int 变量
    int *p = &x;       // p 存的是 x 的地址

    printf("x 的值      = %d\n", x);       // 42
    printf("x 的地址    = %p\n", (void*)&x);
    printf("p 的值(地址)= %p\n", (void*)p);  // 和 &x 一样
    printf("*p 解引用   = %d\n", *p);       // 42，等价于 x

    *p = 100;          // 通过指针修改 x
    printf("改完 x      = %d\n", x);       // 100

    return 0;
}
```

### 为什么重要

嵌入式里到处都是指针：寄存器映射（`*(volatile uint32_t *)0x40021000`）、外设句柄（`BQ769_t *pBq`）、函数传参避免拷贝大结构体。指针没搞懂，后面寸步难行。

---

## 2. 指针与数组

### 一句话总结

**`arr[3]` 和 `*(arr + 3)` 完全等价**——下标运算本质上是指针运算。但**数组名不是指针**：数组名在大多数表达式里会"退化"成指向首元素的指针，但它本身携带了"整个数组"的信息（sizeof、& 时能看出来）。

### 关键区分

| 表达式 | 结果 |
|--------|------|
| `arr[3]` | 第 4 个元素（等价 `*(arr+3)`） |
| `arr` | 退化为 `&arr[0]`（首元素地址） |
| `sizeof(arr)` | **整个数组**的大小（字节） |
| `sizeof(ptr)` | **指针本身**的大小（8 字节 / 4 字节） |
| `&arr` | 指向整个数组的指针，类型是 `int (*)[N]` |

### 代码示例：sizeof 的差异

```c
#include <stdio.h>

int main(void) {
    int arr[5] = {10, 20, 30, 40, 50};
    int *p = arr;    // 退化：等价于 &arr[0]

    printf("sizeof(arr) = %zu\n", sizeof(arr));  // 20 = 5 * 4
    printf("sizeof(p)   = %zu\n", sizeof(p));    // 8（64 位机器）

    // 下标 vs 指针运算：二者等价
    printf("arr[2]      = %d\n", arr[2]);
    printf("*(arr+2)    = %d\n", *(arr + 2));

    // 指针递增步长 = 元素大小（4 字节），不是 1 字节
    printf("p 指向     = %d\n", *p);   // 10
    p++;                                // 地址 +4
    printf("p++ 后     = %d\n", *p);   // 20

    return 0;
}
```

### 代码示例：指针遍历数组

```c
#include <stdio.h>

int main(void) {
    int arr[5] = {1, 2, 3, 4, 5};

    // 三种遍历方式，结果一样
    for (int i = 0; i < 5; i++) {
        printf("%d ", arr[i]);          // 下标
    }
    printf("\n");

    for (int *p = arr; p < arr + 5; p++) {
        printf("%d ", *p);              // 指针
    }
    printf("\n");

    int *end = arr + 5;
    for (int *p = arr; p != end; p++) {
        printf("%d ", *p);
    }
    printf("\n");

    return 0;
}
```

### 常见误区

- **"数组名任何时候都是指针"** → 错。`sizeof(arr)` 和 `&arr` 时数组名不退化。
- **"指针和数组可以随便互相赋值"** → 错。`int arr[5]; int *p = arr;` 合法，但 `int a[5]; a = p;` 非法（数组名是常量，不能当左值）。

---

## 3. 二级指针

### 一句话总结

**二级指针就是"指向指针的指针"。** `int **pp` 里，`pp` 指向一个 `int *`，那个 `int *` 再指向一个 `int`。

### 什么时候需要它

**当你想在函数里修改"指针本身"（而不是指针指向的值）时，就必须传二级指针。**

这是最容易踩的坑：`void f(int *p)` 改的是 `*p`（值）；如果你想在函数里让外层的指针指向新的东西，得传 `int **pp`，改 `*pp`。

### 代码示例：交换两个指针（经典考题）

```c
#include <stdio.h>

// ❌ 错误版本：只交换了"指针的拷贝"，外层不变
void swap_wrong(char *a, char *b) {
    char *tmp = a;
    a = b;
    b = tmp;
    // 函数结束，a、b 是局部拷贝，外层指针根本没动
}

// ✅ 正确版本：传二级指针，才能真正交换外层指针
void swap_right(char **pa, char **pb) {
    char *tmp = *pa;
    *pa = *pb;
    *pb = tmp;
}

int main(void) {
    char *x = "hello";
    char *y = "world";

    swap_wrong(x, y);
    printf("错误版: x=%s y=%s\n", x, y);   // hello world（没换）

    swap_right(&x, &y);
    printf("正确版: x=%s y=%s\n", x, y);   // world hello（换了）

    return 0;
}
```

### 记忆方式

| 想改什么 | 传什么进去 |
|----------|-----------|
| 改一个 `int` 的值 | `int *`（改 `*p`） |
| 改一个 `int *` 指针本身 | `int **`（改 `*pp`） |
| 改一个 `int **` | `int ***`……以此类推 |

### 实际场景

- 函数里 `malloc` 一块内存，要把新指针"传出来"给调用者 → 二级指针（或返回指针）。
- 链表头节点指针的插入/删除操作（函数要改 head 本身）。

```c
// malloc 传出的经典写法
void alloc_buf(char **out, size_t n) {
    *out = malloc(n);   // 通过 *out 把新指针写回调用者的变量
}

int main(void) {
    char *buf = NULL;
    alloc_buf(&buf, 100);
    free(buf);
    return 0;
}
```

---

## 4. 内存布局

### 一句话总结

**一个进程的内存分五段：text（代码）、data（已初始化全局/静态）、bss（未初始化全局/静态）、heap（堆，malloc 用）、stack（栈，局部变量）。**

### 五段速查表

| 段 | 存放内容 | 生命周期 | 例子 |
|----|---------|---------|------|
| **text** | 机器指令（只读） | 整个进程 | 函数的代码 |
| **data** | 已初始化的全局/静态变量 | 整个进程 | `int g = 5;` |
| **bss** | 未初始化的全局/静态变量（自动清零） | 整个进程 | `int g2;` |
| **heap** | `malloc`/`free` 动态分配 | 手动控制 | `malloc(100)` |
| **stack** | 局部变量、函数参数、返回地址 | 函数作用域 | `int a = 1;` |

![内存](D:\嵌入式linux+端侧AI\phase0-C语言基础+计算机基础\image\内存.png)

### 代码示例：打印各变量落在哪一段

```c
#include <stdio.h>
#include <stdlib.h>

int g_init = 100;     // data 段（已初始化）
int g_uninit;         // bss 段（未初始化，自动为 0）
static int s_static;  // bss 段（static 全局）

int main(void) {
    static int s_local = 200;  // data 段（static 局部变量不在栈上！）
    int local = 1;             // stack 段
    int *p = malloc(sizeof(int));  // heap 段

    printf("text (函数地址)      : %p\n", (void*)main);
    printf("data (g_init)        : %p\n", (void*)&g_init);
    printf("data (s_local)       : %p\n", (void*)&s_local);
    printf("bss  (g_uninit)      : %p\n", (void*)&g_uninit);
    printf("bss  (s_static)      : %p\n", (void*)&s_static);
    printf("heap (malloc)        : %p\n", (void*)p);
    printf("stack(local)         : %p\n", (void*)&local);

    free(p);
    return 0;
}
```

**观察结论**（同一台机器上跑一次你就记住了）：
- 函数地址（text）和全局变量（data/bss）地址靠得很近，都在低地址区。
- `malloc` 的地址和它们有距离，在中间偏上。
- 局部变量地址明显在最高处（栈从高地址往低地址长）。

### malloc 的具体实现：它到底怎么工作的

#### 核心事实

**malloc 不是系统调用，它是 libc 里的一个"内存分配器"（allocator）。** 它先向内核要一大块连续内存，再自己把这大块切成小块、记录哪些在用哪些空闲。

- 向内核要内存的两条路：`sbrk`（往上顶堆顶，适合小块）、`mmap`（独立映射，适合大块）。
- 内核只管"给你一大块连续内存"，**怎么切、怎么复用，全在 malloc 内部**。
- 所以 `free` 之后，内存通常**并没有还给内核**，只是被标记成"空闲"，留着下次 malloc 复用。

#### 每个块长什么样：块头（header）

malloc 返回给你的是"数据区"指针，但它在数据区前面偷偷藏了一个**块头**，记录块大小和状态。free 时就是靠这个块头知道"这块多大、要释放多少"。

```
+----------+----------------------+
|  header  |   数据区（返回给你）   |
+----------+----------------------+
   ↑                     ↑
 块头                  malloc 返回的指针
```

```c
struct block_header {
    size_t size;              // 块大小（含 header，单位是 Header）
    int    free;              // 1=空闲  0=已分配
    struct block_header *next;// 空闲链表指针（仅空闲时才有意义）
};
```

#### 核心结构：空闲链表（free list）

**所有空闲块用单向链表串起来**，malloc 就是在这个链表里找块。

- **malloc**：遍历链表，找第一个够大的块（首次适配）；太大就切一块，剩下的继续留在链表里。
- **free**：把块标记为空闲、插回链表，并尝试和前后相邻的空闲块**合并**（coalescing），避免碎片。

#### 一个可运行的简化实现（K&R 经典版）

下面是《The C Programming Language》第 8.7 节的 malloc/free 实现，是理解分配器原理的最佳起点：

```c
#include <unistd.h>   // sbrk
#include <stddef.h>   // size_t

typedef char Align[16];   // 保证每块 16 字节对齐

union header {
    struct {
        size_t       size;   // 块大小（单位：Header）
        union header *next;  // 空闲链表指针
    } s;
    Align x;                 // 强制对齐
};
typedef union header Header;

static Header base;          // 空链表的哨兵节点
static Header *freep = NULL; // 空闲链表头

/* 向内核再要一块内存，挂到空闲链表上 */
static Header *morecore(size_t nu) {
    if (nu < 4096) nu = 4096;               // 至少一次要一页
    void *p = sbrk(nu * sizeof(Header));    // 向内核要内存
    if (p == (void*)-1) return NULL;        // sbrk 失败
    Header *hp = (Header*)p;
    hp->s.size = nu;
    my_free((void*)(hp + 1));               // 整块挂进空闲链表
    return freep;
}

void *my_malloc(size_t nbytes) {
    Header *p, *prevp;
    size_t nunits = (nbytes + sizeof(Header) - 1) / sizeof(Header) + 1;

    if ((prevp = freep) == NULL) {   // 第一次：初始化哨兵
        base.s.next = &base;
        base.s.size = 0;
        prevp = freep = &base;
    }
    for (p = prevp->s.next; ; prevp = p, p = p->s.next) {
        if (p->s.size >= nunits) {          // 找到够大的空闲块
            if (p->s.size == nunits)        // 刚好装下：整块拿走
                prevp->s.next = p->s.next;
            else {                          // 太大：切一块，剩的留下
                p->s.size -= nunits;
                p += p->s.size;             // 新块挪到尾部
                p->s.size = nunits;
            }
            freep = prevp;
            return (void*)(p + 1);          // 返回数据区（跳过 header）
        }
        if (p == freep)                     // 绕一圈没找到 → 再要内存
            if ((p = morecore(nunits)) == NULL)
                return NULL;                // 真没内存了
    }
}

void my_free(void *ap) {
    Header *bp, *p;
    if (ap == NULL) return;
    bp = (Header*)ap - 1;                   // 由数据区指针找回块头

    /* 在空闲链表中找到 bp 的插入位置（按地址排序） */
    for (p = freep; !(bp > p && bp < p->s.next); p = p->s.next)
        if (p >= p->s.next && (bp > p || bp < p->s.next))
            break;

    if (bp + bp->s.size == p->s.next) {     // 和后一个空闲块相邻 → 合并
        bp->s.size += p->s.next->s.size;
        bp->s.next = p->s.next->s.next;
    } else
        bp->s.next = p->s.next;

    if (p + p->s.size == bp) {              // 和前一个空闲块相邻 → 合并
        p->s.size += bp->s.size;
        p->s.next = bp->s.next;
    } else
        p->s.next = bp;

    freep = p;
}
```

用 `sbrk` 向内核要内存，`my_malloc`/`my_free` 自己维护空闲链表。三个关键点：

1. **返回的是 `p+1`（跳过块头）**，所以 free 时要 `(Header*)ap - 1` 找回块头。
2. **free 时按地址顺序插入链表 + 双向合并**，这是"外部碎片"能被复用的关键。
3. 分配策略是**首次适配**（first-fit）。

> 注意：`sbrk` 是教学用的老接口，现代 glibc 的 malloc 早已改用 `mmap`，且在 macOS 上 `sbrk` 已废弃。这个实现用来**理解原理**，别拿到生产环境用。

#### 分配策略对比

| 策略 | 做法 | 特点 |
|------|------|------|
| 首次适配 first-fit | 从头找第一个够大的 | 快，头部碎片多 |
| 最佳适配 best-fit | 找最接近需求大小的 | 省空间，但慢 |
| 下次适配 next-fit | 从上次位置接着找 | 折中 |

#### 碎片（fragmentation）

- **外部碎片**：小块东一块西一块，空闲总量够，但没有一块**连续**够大，导致大块 malloc 失败。
- **内部碎片**：分配时按对齐/最小块向上取整，块内有多余用不到的空间。
- **缓解**：free 时合并相邻块（上面的 `my_free` 就在做）、按大小分桶的分离空闲链表（segregated free list）。

#### 真实的 glibc malloc：ptmalloc

系统里真正的 malloc 远比上面复杂，glibc 用的是 **ptmalloc**（源自 dlmalloc）：

- 小块按大小分到不同 **bin**（分离空闲链表），避免全局遍历大链表。
- **大块（默认 > 128KB）直接用 mmap**，free 时 munmap 真正还给内核。
- 多线程下每个线程有独立的 **arena**，减少锁竞争。
- 可用 `mallopt` 调参数（如 `M_MMAP_THRESHOLD`、`M_TRIM_THRESHOLD`）。

```bash
man malloc          # 看 glibc 的说明和 mallopt 参数
```

#### 为什么嵌入式/后端要懂这个

- 理解**为什么频繁 malloc/free 小对象会碎片化、变慢** → 于是有内存池、对象池。
- 理解**悬空指针**：free 只是把块标记为空闲，**数据并没有被清掉**，所以 free 后继续用指针可能"看起来还能读"，但随时被新 malloc 覆盖 → 这是很多 bug 的根源。
- 交叉编译目标板 libc 不同（glibc / musl / newlib），malloc 行为和大小阈值有差异。

### static 关键字的位置

**`static` 变量不在栈上，而在 data/bss 段**——所以函数退出后它还活着，下次进来值还在。这是 `static` 和普通局部变量最本质的区别。

```c
#include <stdio.h>

void counter(void) {
    static int n = 0;   // 只在第一次调用时初始化一次，之后保留
    n++;
    printf("调用次数: %d\n", n);
}

int main(void) {
    counter();  // 1
    counter();  // 2
    counter();  // 3
    return 0;
}
```

### 用 GDB 验证（对应原文动手实践）

```bash
gcc -g -O0 demo.c -o demo
gdb ./demo
(gdb) break main
(gdb) run
(gdb) print &g_init      # 看 data 段地址
(gdb) print &g_uninit    # 看 bss 段地址
(gdb) print &local       # 看 stack 地址
(gdb) print p            # 看 heap 地址（malloc 返回的）
```

对比三个地址区间，就能直观看到"heap 和 stack 是两块不同方向生长的内存"。

---

## 5. 结构体内存对齐

### 一句话总结

**`sizeof(struct)` 往往不等于成员大小之和**——编译器为了 CPU 访问效率，会在成员之间"填充"（padding）空隙，让每个成员落在自己大小的整数倍地址上。这叫**内存对齐**。

### 对齐规则（简化版）

1. 每个成员的地址 = 它的对齐值（通常是它自身大小的较小者）的整数倍。
2. 整个结构体的大小 = 最大成员对齐值的整数倍。
3. 用 `#pragma pack(n)` 可以把对齐压到 n 字节（1 = 取消对齐）。

### 代码示例

```c
#include <stdio.h>

// 不对齐 vs 对齐 的对比
struct A {
    char  c;   // 1 字节
    int   i;   // 4 字节
    char  c2;  // 1 字节
};
// 实际布局: c[1] + pad[3] + i[4] + c2[1] + pad[3] = 12 字节

struct B {
    int   i;   // 4 字节
    char  c;   // 1 字节
    char  c2;  // 1 字节
};
// 实际布局: i[4] + c[1] + c2[1] + pad[2] = 8 字节

#pragma pack(1)      // 取消对齐
struct C {
    char  c;
    int   i;
    char  c2;
};
#pragma pack()        // 恢复默认

int main(void) {
    printf("sizeof(char)  = %zu\n", sizeof(char));   // 1
    printf("sizeof(int)   = %zu\n", sizeof(int));    // 4
    printf("sizeof(A)     = %zu (成员之和 6)\n", sizeof(struct A));  // 12
    printf("sizeof(B)     = %zu (成员之和 6)\n", sizeof(struct B));  // 8
    printf("sizeof(C)     = %zu (pack(1))\n", sizeof(struct C));     // 6
    return 0;
}
```

### 为什么嵌入式里要小心对齐

**寄存器映射场景**：如果你用一个结构体去映射一块外设寄存器的连续地址，一旦对齐导致结构体里"凭空多出 padding 字节"，你读到的偏移就错了——寄存器全读错位。

```c
// 假设某外设寄存器连续布局：u8 状态 + u16 数据
// 如果用这个结构体去映射，就会踩坑：
struct BadMap {
    uint8_t  status;   // 偏移 0
    uint16_t data;     // 因为对齐，实际偏移 2！中间多了 1 字节 padding
};
// 而硬件上 data 寄存器在偏移 1，读到的值就是错的。
```

**解决方案**：
1. 用 `#pragma pack(1)` 强制紧凑，但要注意有些 CPU 上未对齐访问会崩溃。
2. 更稳妥：用**逐字节手动解析**，或用 `memcpy` 而不是直接强转结构体指针。

### 检查你的 BMS 项目

把你 BMS 里映射 BQ76920 寄存器的结构体拿出来，用 `sizeof` 打印，再对照芯片手册的寄存器偏移，确认没有因对齐错位。

---

## 6. const 与指针

### 一句话总结

**`const` 修饰谁，谁就不能改。** 两个经典写法的区别：

| 写法 | 读法 | 谁能改 |
|------|------|--------|
| `const int *p` | p 指向一个"常量 int" | 值不能改，p 本身可以改 |
| `int * const p` | p 是一个"常量指针" | 值可以改，p 本身不能改 |
| `const int * const p` | 常量指针指向常量 | 都不能改 |

### 记忆口诀

**从右往左读**：
- `const int *p` → p 是 pointer to **const int** → 指向的值不能改。
- `int * const p` → p 是 **const pointer** to int → 指针本身不能改。

### 代码示例

```c
#include <stdio.h>

int main(void) {
    int a = 10, b = 20;

    const int *p1 = &a;   // 值不能改
    // *p1 = 30;          // ❌ 编译错误
    p1 = &b;              // ✅ 指针本身可以改

    int *const p2 = &a;   // 指针不能改
    *p2 = 30;             // ✅ 值可以改
    // p2 = &b;           // ❌ 编译错误

    printf("a = %d, b = %d, *p1 = %d\n", a, b, *p1);
    return 0;
}
```

### 常见误区

- 搞混两种 const → 面试必考。记住"const 在 `*` 左边 = 锁值，在 `*` 右边 = 锁指针"。
- 以为 `const` 是"真常量" → 其实可以通过强转绕过，`const` 更多是**给编译器看的约定**，防止手滑改错。

---

## 7. 动手实践清单

（对应原文 Phase 0 Week 1 的"动手实践"）

- [ ] 用 GDB 打印指针地址，跟踪 `malloc` 返回的地址在哪个区间（heap 还是 stack）
- [ ] 写函数交换两个 `char *` 指针（用二级指针），对比不用二级指针为什么不行
- [ ] 定义结构体，用 `sizeof` 看大小，加 `#pragma pack(1)` 再看
- [ ] 把 BMS 项目里用到的结构体（寄存器映射）拿出来，检查对齐是否正确

### 实践 1 的参考命令

```bash
gcc -g -O0 mem_demo.c -o mem_demo
gdb ./mem_demo
(gdb) break main
(gdb) run
(gdb) p/x malloc(4)      # 手动 malloc 看返回地址
(gdb) p/x &some_local    # 对比局部变量地址
```

观察：malloc 的地址和局部变量地址差很多 → 一个在 heap，一个在 stack。

---

## 8. 本周产出检查清单

完成以下所有项才算过掉 Week 1：

- [ ] 手绘一张"进程内存布局图"，标出 text/data/bss/heap/stack，并标注 `malloc` 变量和局部变量各自的位置
- [ ] 能解释：为什么 `void swap(int *a, int *b)` 能交换值，但 `void swap_ptr(char *a, char *b)` 交换不了原指针？（答案：因为后者要改的是"指针本身"，必须传二级指针 `char **`）
- [ ] 能不看资料说出 `const int *p` 和 `int *const p` 的区别
- [ ] 能说出 `sizeof(arr)`（数组）和 `sizeof(p)`（指针）为什么不一样
- [ ] 能解释 static 变量在内存的哪个段、为什么函数退出后值还在

**要点速记（Week 1 核心结论）：**

- 局部变量 → stack 栈；malloc 内存 → heap 堆；static 不在栈，在 data/bss。
- `swap(int* a, int* b)` 修改 `*a` 修改外部数据；`swap_ptr(char* a, char* b)` 只修改栈上副本 a/b，碰不到外部指针变量，要改指针本体必须传二级指针 `char**`。
- `const int *p`：指向的值不可改，指针可改；`int *const p`：指针本身不可改，指向的值可以改。
- `sizeof(arr)`：数组，得到全部数组字节；数组传参退化为指针；`sizeof(p)` 永远是指针本身大小（64 位 = 8 字节）。
- static 局部变量存放在 Data/BSS 段，生命周期是整个进程，只初始化一次，函数退出内存不会释放，值保留。

---

> **提醒**：这一周是打地基，不要赶进度。每个知识点都自己敲一遍代码、跑一遍，比看懂十遍都强。尤其是"二级指针"和"结构体对齐"，这两块是后续 BMS 重构（C++ RAII）和寄存器操作的基础。

---

## 9. GCC 编译器入门

### 一句话总结

**gcc 是 GNU 的 C 编译器**，把 `.c` 源码一步步变成能跑的可执行文件。它其实是"编译驱动"，内部按顺序调用预处理器、编译器本体、汇编器、链接器四个工具。

### 编译的四个阶段

| 阶段 | 命令 | 产物 | 说明 |
|------|------|------|------|
| 预处理 | `gcc -E` | `.i` | 展开 `#include`、`#define`、条件编译 |
| 编译 | `gcc -S` | `.s` | 生成汇编代码 |
| 汇编 | `gcc -c` | `.o` | 汇编 → 机器码（目标文件） |
| 链接 | `gcc` | 可执行文件 | 把多个 `.o` + 库 合并，解析符号 |

```bash
# 手动走一遍四阶段（体会 "编译" 其实是四步）
gcc -E hello.c -o hello.i   # 1. 预处理：看宏展开后的代码
gcc -S hello.i -o hello.s   # 2. 编译：看汇编
gcc -c hello.s -o hello.o   # 3. 汇编：看目标文件
gcc hello.o -o hello        # 4. 链接：得到可执行文件
```

平时一句 `gcc hello.c -o hello` 就是把这四步一次性做完。

### 常用选项速查表

| 选项 | 作用 | 例子 |
|------|------|------|
| `-o <名字>` | 指定输出文件名 | `gcc hello.c -o hello` |
| `-g` | 加调试信息（GDB 必需） | `gcc -g hello.c -o hello` |
| `-O0 / -O1 / -O2 / -O3` | 优化级别（调试用 `-O0`） | `gcc -g -O0 demo.c` |
| `-Wall -Wextra` | 打开更多警告 | `gcc -Wall -Wextra hello.c` |
| `-Werror` | 把警告当错误（强制改干净） | `gcc -Wall -Werror hello.c` |
| `-std=c11` | 指定 C 语言标准 | `gcc -std=c11 hello.c` |
| `-I <目录>` | 加头文件搜索路径 | `gcc -I./include main.c` |
| `-L <目录>` | 加库文件搜索路径 | `gcc main.c -L./lib -lm` |
| `-l <库名>` | 链接某个库（`-lm`=libm） | `gcc main.c -lm` |
| `-c` | 只编译不链接，生成 `.o` | `gcc -c util.c -o util.o` |
| `-E` / `-S` | 停在预处理 / 汇编阶段 | `gcc -E hello.c` |

### 单文件编译（最小流程）

```bash
gcc hello.c -o hello     # 编译 + 链接一步到位
./hello                  # 运行
```

### 多文件编译（项目里常见）

```c
// main.c
#include "util.h"
int main(void) { return add(1, 2); }

// util.c
int add(int a, int b) { return a + b; }
```

```bash
# 方式一：分别编译再链接（改哪个文件就只重编哪个）
gcc -c main.c -o main.o
gcc -c util.c -o util.o
gcc main.o util.o -o app
./app

# 方式二：一次性全编译（文件少时省事）
gcc main.c util.c -o app
```

### 两类最常见的编译报错

| 报错 | 阶段 | 典型原因 |
|------|------|---------|
| `error: expected ';' ...` | 编译期 | 语法错误、漏分号 |
| `error: 'xxx' undeclared` | 编译期 | 变量/函数没声明，或没 include 头文件 |
| `undefined reference to 'xxx'` | **链接期** | 只声明没定义，或忘了把 `.o`/库一起链接 |

**区分记忆**：`undeclared`（编译期）是"看不到声明"，`undefined reference`（链接期）是"看到声明但找不到实现"。

---

## 10. GDB 调试器入门

### 一句话总结

**gdb 是命令行调试器**，配合 `gcc -g` 使用。核心能力就四件事：**打断点、单步执行、看变量、看内存/调用栈**。嵌入式/后端的 C 程序没有 IDE 时，GDB 是唯一利器。

### 先决条件

**必须用 `-g` 编译**，否则 gdb 里看不到变量名和行号，只剩汇编地址。

```bash
gcc -g -O0 demo.c -o demo   # -O0 关优化，否则变量可能被优化掉、行号对不上
gdb ./demo                  # 进入 gdb
```

### 常用命令速查表

| 命令 | 简写 | 作用 |
|------|------|------|
| `break main` | `b main` | 在函数入口打断点 |
| `break 12` | `b 12` | 在第 12 行打断点 |
| `run` | `r` | 运行程序（到断点停下） |
| `next` | `n` | 单步，**不进入**函数 |
| `step` | `s` | 单步，**进入**函数 |
| `continue` | `c` | 继续跑到下一个断点 |
| `print x` | `p x` | 打印变量 x 的值 |
| `print/x p` | `p/x p` | 十六进制打印（指针地址常用） |
| `info locals` | | 看当前函数的局部变量 |
| `info registers` | `i r` | 看寄存器 |
| `backtrace` | `bt` | 看调用栈（谁调用了谁） |
| `x/4wx addr` | | 从 addr 开始看 4 个字（word）的内存，hex |
| `watch x` | | 观察变量：x 一变就停 |
| `quit` | `q` | 退出 |

### 完整示例：调试指针解引用

```c
// demo.c
#include <stdio.h>

int main(void) {
    int x = 42;
    int *p = &x;

    *p = 100;           // 第 7 行
    printf("x = %d\n", x);

    return 0;
}
```

```bash
gcc -g -O0 demo.c -o demo
gdb ./demo

(gdb) break 7          # 在第 7 行打断点
(gdb) run              # 跑到第 7 行停下（还没执行 *p = 100）
(gdb) print x          # 42
(gdb) print p          # 0x7fffffff...  p 存的是地址
(gdb) print *p         # 42
(gdb) next             # 执行 *p = 100 这一行
(gdb) print x          # 100，看到指针改了原变量
(gdb) print/x &x       # 打印 x 的地址（hex）
(gdb) x/1wx &x         # 直接看 &x 处 1 个字的内存
(gdb) quit
```

### 调用栈：程序崩了先看 bt

```bash
(gdb) run              # 假设跑到段错误崩溃
# Program received signal SIGSEGV, Segmentation fault.
(gdb) backtrace        # bt：看是哪一行、哪个函数崩的
# #0  0x... in main () at demo.c:9
(gdb) print p          # 多半是 p 是个野指针/空指针
```

**记住这个流程**：段错误（SIGSEGV）→ `bt` 定位崩溃点 → `print` 检查那个指针是不是 `NULL` 或野指针。

### 观察变量（watch）

```bash
(gdb) break main
(gdb) run
(gdb) watch x          # 盯着 x
(gdb) continue         # 一旦 x 被改，gdb 自动停下来告诉你改在哪一行
```

### 为什么嵌入式/后端必须会 GDB

- 段错误（野指针、越界）这种运行时错误，编译器帮不了你，只能靠 gdb 打断点定位。
- 验证前面第 4 节的内存布局：`print &g_init` / `print p` 看地址落在哪个区间。
- 交叉编译到板子上时，用 `arm-linux-gnueabihf-gdb` + gdbserver 远程调试，原理和本机 gdb 一样。

---

> **Week 1 工具小结**：gcc 负责"把代码变成能跑的程序"，gdb 负责"程序跑不对时看它到底哪一步错了"。这一周所有指针、内存的实验，都用 `gcc -g -O0` 编译、`gdb` 打断点观察，比只看打印结果理解深得多。
