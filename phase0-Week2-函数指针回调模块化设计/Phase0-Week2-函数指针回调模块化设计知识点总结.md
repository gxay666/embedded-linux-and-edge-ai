# Phase 0 Week 2：函数指针、回调、模块化设计

> **时间**：2026.08.24 ~ 2026.08.30
> **目标**：搞懂"代码是怎么被别人调用的"——函数指针、回调机制、不透明指针、模块化设计。这周学完，你才算真正会"设计"一个 C 模块，而不只是会"写"一个 C 函数。
> **对应原文**：《学习路线-嵌入式Linux+边缘AI.md》Phase 0 Week 2

---

## 本文件夹文件清单

| 文件 | 内容 |
|------|------|
| Phase0-Week2-函数指针回调模块化设计知识点总结.md | 本笔记 |
| example1_func_ptr_basic.c | 示例 1：函数指针基础（声明/赋值/调用/typedef/数组） |
| example2_callback_qsort.c | 示例 2：标准库 qsort 回调 |
| example3_callback_mqtt.c | 示例 3：模拟 MQTT 消息回调（带 user_data） |
| example4_opaque_sensor/ | 示例 4：不透明指针（多文件） |
| example5_module_logger/ | 示例 5：模块化 + static/extern（多文件） |
| example6_opaque_enforce/ | 示例 6：不透明指针"强制走接口"对比实验（公开 vs 不透明） |
| practice1_event_dispatcher.c | 实践 1：事件分发器（注册 + 触发） |
| practice2_bq769_opaque/ | 实践 2：BQ769 驱动不透明指针改造版 |
| practice3_static_module/ | 实践 3：static 限制模块内部函数 |
| Makefile | 一键编译运行（`make all` / `make practice1` 等） |

---

## 目录

- [1. 函数指针](#1-函数指针)
- [2. 回调机制](#2-回调机制)
- [3. 不透明指针](#3-不透明指针)
- [4. 模块化设计](#4-模块化设计)
- [5. static 与 extern 详解](#5-static-与-extern-详解)
- [6. 动手实践清单](#6-动手实践清单)
- [7. 本周产出检查清单](#7-本周产出检查清单)
- [8. 问题答案解析](#8-问题答案解析)
- [9. 用 GDB 看函数指针](#9-用-gdb-看函数指针)
- [10. 本周学习建议](#10-本周学习建议)

---

## 1. 函数指针

### 一句话总结

**函数指针就是"指向函数的指针"。** 函数编译后是 text 段里的一段机器指令，函数名在表达式里会退化成"这段指令的入口地址"——所以它完全可以被指针指向。`void (*func)(int)` 里，`func` 是一个指针变量，指向"接收 int、返回 void 的函数"。

### 声明语法拆解（最容易写错的括号）

| 写法 | 含义 |
|------|------|
| `void (*func)(int)` | func 是**函数指针**：指向 函数(int)→void |
| `void *func(int)` | func 是**函数**：接收 int、返回 void* —— 差一对括号，意思完全不同！ |

括号把 `*func` 绑在一起，说明"func 是指针"。这就是函数指针声明必须带括号的原因。

### 赋值与调用：两种写法都合法

```c
#include <stdio.h>

void my_func(int x) { printf("参数 = %d\n", x); }

int main(void) {
    void (*fp)(int);

    fp = &my_func;   // 显式取地址
    fp = my_func;    // 函数名自动退化为地址（和数组名一样），两种写法等价

    (*fp)(10);       // 先解引用再调用（老派写法）
    fp(10);          // 直接调用（等价，更常用）
    return 0;
}
```

### typedef 拯救可读性

函数指针类型写起来太绕，`typedef` 之后就是一个普通类型名：

```c
typedef void (*func_ptr_t)(int);   // func_ptr_t = "指向 void(int) 函数的指针"类型

func_ptr_t f1 = my_func;           // 之后和 int *p 一样清爽
```

**读声明的方法：从内往外读。** `int (*comp)(const void*, const void*)` → comp 是"指针" → 指向"接收两个 const void*、返回 int 的函数"。

### 函数指针数组（命令分发/状态机）

```c
void cmd_start(int id) { /* ... */ }
void cmd_stop(int id)  { /* ... */ }
void cmd_reset(int id) { /* ... */ }

void (*cmd_table[])(int) = { cmd_start, cmd_stop, cmd_reset };
cmd_table[1](42);   // 等价 cmd_stop(42)：用下标选择"调哪个函数"
```

### 函数指针作为结构体成员（C 模拟"类的方法"）

```c
struct sensor_ops {
    int (*init)(struct sensor *s);
    int (*read)(struct sensor *s, float *out);
};
// Linux 内核驱动里满眼都是这种 file_operations 结构体
```

### 为什么重要（对应原文"为什么重要"列）

**FreeRTOS 任务入口就是函数指针：**

```c
// FreeRTOS: typedef void (*TaskFunction_t)(void *pvParameters);
void vLedTask(void *pvParameters) { while (1) { /* ... */ } }

xTaskCreate(vLedTask, "Led", 128, NULL, 1, NULL);
//           ↑ 把 vLedTask 的地址存进任务控制块(TCB)
//             调度器切换到这个任务时，把 CPU 的 PC 指到这段代码
```

内核不认识你的 `vLedTask`，也不需要认识——它只需要一个入口地址。**"框架用函数指针调用你的代码"是 C 语言最核心的解耦手段**：Cortex-M 的中断向量表本质也是一个函数指针数组。

### 常见误区

- `void *func(int)` 和 `void (*func)(int)` 搞混 → 声明里漏了括号，含义天差地别
- 以为函数指针必须"先解引用才能调用" → `fp(10)` 和 `(*fp)(10)` 都合法
- 没有 typedef 的习惯 → 声明越写越像天书（尤其"返回函数指针的函数"）
- 强行把函数指针和普通指针互转（`(void*)` 打印地址可以，互相强转调用是未定义行为）

---

## 2. 回调机制

### 一句话总结

**回调 = 把你自己的函数作为参数传给另一个函数/模块，让对方在某个时机回头调用你。** 注册时你决定"发生什么时做什么"，触发时机由对方（框架/库）决定。

### 类比

去窗口办业务、材料不齐：不留回调 = 一直站窗口等（阻塞）；留回调 = 留个电话，办好通知你（异步）。快递到站短信、公众号推送，都是回调。

### 标准库现成例子：qsort

```c
int cmp_int(const void *a, const void *b) {
    return *(const int *)a - *(const int *)b;
}

int arr[] = {5, 2, 8, 1};
qsort(arr, 4, sizeof(int), cmp_int);
// qsort 负责"怎么排序"（算法流程），你只负责"两个元素怎么比"（cmp_int）
// → 跑一遍 example2_callback_qsort.c
```

### 模拟 MQTT 消息回调（Phase 1 Week 14 会真用上）

```c
typedef void (*mqtt_msg_cb_t)(const char *topic, const char *payload, void *user_data);

void mqtt_set_callback(mqtt_msg_cb_t cb, void *user_data);
// mqtt 库收到消息 → 回头调用你注册的函数（example3_callback_mqtt.c 可跑）
```

### 关键进阶：user_data（上下文指针）

#### 为什么需要它

回调函数的签名是框架定死的——MQTT 只给你 `(topic, payload)`，**回调触发时，它自己不知道这条消息属于哪个传感器**。两个传感器共用一个回调，怎么区分？

| 方案 | 问题 |
|------|------|
| 每个传感器写一个回调 | 代码重复，传感器一多就爆炸 |
| 用全局变量 | 破坏封装，多实例（两个 BMS 板）彻底没法写 |
| **user_data** | ✅ 标准答案 |

#### 机制：四步走

框架对你的数据一无所知，它只是**存下你塞进来的 `void *`，回调时原样还给你**：

```c
/* 第 1 步：注册时把对象指针塞进去 */
mqtt_set_callback(on_sensor_data, &sensor_a);

/* 第 2 步：库内部只是原样保存——它根本不知道也不关心这是什么 */
static void *g_user_data;
void mqtt_set_callback(mqtt_msg_cb_t cb, void *user_data) {
    g_cb = cb;
    g_user_data = user_data;      /* 不读、不写、不关心，只保管 */
}

/* 第 3 步：触发时原样还回来 */
g_cb(topic, payload, g_user_data);

/* 第 4 步：回调里强转回你注册时的类型 */
void on_sensor_data(const char *topic, const char *payload, void *user_data) {
    struct sensor *s = (struct sensor *)user_data;   /* 拿回"这是哪个传感器" */
    s->value = (float)atof(payload);
}
```

关键点：**`void *` 是"快递箱"**——框架负责原样搬运、不拆箱；你负责打包和拆箱。**谁打包的，谁才知道怎么拆。**

#### 能装什么

| 装什么 | 例子 |
|--------|------|
| 单个对象指针（最常见） | `mqtt_set_callback(cb, &sensor)` |
| 数组元素 + 下标 | `mqtt_set_callback(cb, &devices[i])` |
| 打包多个参数的小结构体 | `struct ctx { int id; float threshold; };` |
| NULL | 这个回调不需要数据 |

#### 真实框架对照

| 框架 | 上下文参数 | 说明 |
|------|-----------|------|
| FreeRTOS | `pvParameters` | 同一个任务函数创建 3 个任务实例，各自拿到自己的参数 |
| epoll | `epoll_event.data.ptr` | 事件触发时直接拿到对应的连接对象（Phase 1 Week 13） |
| paho-mqtt-c | `context` | `MQTTClient_setCallbacks(..., context)`（Phase 1 Week 14） |
| pthread | `pthread_create` 的 `arg` | 线程入口函数拿到自己的参数 |

**FreeRTOS 的例子——你早就见过它了，只是换了个参数名**：

```c
void vLedTask(void *pvParameters) {
    uint8_t pin = *(uint8_t *)pvParameters;   /* 拿回"我控制哪个引脚" */
    while (1) {
        toggle_pin(pin);
        vTaskDelay(500);
    }
}

/* 同一个任务函数创建两个任务实例，各自拿自己的参数 */
xTaskCreate(vLedTask, "led0", 128, &pin0, 1, NULL);   /* 上下文 = &pin0 */
xTaskCreate(vLedTask, "led1", 128, &pin1, 1, NULL);   /* 上下文 = &pin1 */
```

和 MQTT 回调完全是一个套路：**同一个函数 + 不同的 user_data = 多个互不干扰的实例**。

**反面例子**：qsort 的比较函数**没有** user_data——所以"带状态的排序"（比如按到某个点的距离排）只能靠全局变量，很痛苦。这也是为什么 C++ 的 `std::sort` 配 lambda 更舒服（lambda 能捕获环境）。P2 学 C++ 时你会深有体会。

#### 常见坑

1. **传局部变量的地址**：局部变量函数一返回就没了，回调触发时就是悬空指针（Week 1 的 stack 生命周期知识用上了）
2. **强转错类型**：打包时是 `struct A *`，拆箱强转成 `struct B *` → 未定义行为
3. **生命周期**：user_data 指向的对象必须活到"最后一次可能触发回调"之后——对象已经 free 了、回调还在跑，是嵌入式里的经典崩溃来源
4. **忘了判 NULL**：注册时传了 NULL，回调里又没判，直接解引用就崩

#### 本质：C 语言的手工闭包

**闭包 = 函数 + 它捕获的环境。** 函数指针 = 函数，user_data = 环境。C++ 的 lambda 捕获列表 `[&sensor]() { ... }` 做的就是这件事，只是编译器帮你打了包；C 里全手动——但原理完全一样。

（完整可运行版本见 example3_callback_mqtt.c）

### 回调 vs 直接调用

| 方式 | 依赖方向 | 场景 |
|------|---------|------|
| 直接调用 | A 调 B → A 依赖 B 的接口 | 普通业务逻辑 |
| 回调 | A 把函数给 B，B 回头调 A → B 不依赖 A | 框架/库/事件系统 |

**回调的价值是"依赖反转"**：mqtt 库不知道"你的传感器"是什么东西，照样能在收到消息时通知你。

### 回调的常见应用场景

| 场景 | 回调 |
|------|------|
| epoll 事件循环（Phase 1 Week 13） | 可读/可写事件的处理函数 |
| MQTT（Phase 1 Week 14） | on_message 消息回调 |
| FreeRTOS | 定时器回调、任务函数 |
| libmodbus | 错误处理回调 |
| qsort / bsearch | 比较函数 |
| 信号处理 | sigaction 注册的 handler |

### 注意事项（面试常问）

- 回调运行在**谁的线程上下文**里，就受谁的规则约束：ISR 里的回调不能 sleep、不能用可睡眠锁；FreeRTOS 定时器回调运行在 timer 服务任务里，不能阻塞。
- 回调函数要"快进快出"，耗时操作交给别的线程/队列。

---

## 3. 不透明指针

### 一句话总结

**头文件里只放 `typedef struct BQ769_t BQ769_t;`（前向声明，不给内容），结构体的真正定义藏在 .c 文件里。外部只能拿到一个 `BQ769_t *` 指针，看不到内部、访问不了成员——所有操作必须走接口函数。** 这就是"不透明指针"（Opaque Pointer，也叫 handle 模式）。

### 坏设计 vs 好设计

坏设计（公开内部）—— 你的 BMS 项目可能就长这样：

```c
// bq769_open.h —— ❌ 内部全暴露
typedef struct {
    uint8_t  i2c_addr;
    uint16_t cell_voltage[5];
    int16_t  temperature;
} BQ769_t;
// 外部能写：bq->i2c_addr = 0x99;  → 绕过你的初始化校验直接改芯片地址
```

好设计（不透明指针）：

```c
// bq769.h —— ✅ 只给类型名 + 接口
typedef struct BQ769_t BQ769_t;

BQ769_t *BQ769_Create(uint8_t i2c_addr);
int      BQ769_Init(BQ769_t *bq);
int      BQ769_ReadCellVoltages(BQ769_t *bq, uint16_t *out, int n);
void     BQ769_Destroy(BQ769_t *bq);
```

```c
// bq769.c —— 结构体定义只在实现文件里
struct BQ769_t {
    uint8_t  i2c_addr;
    uint16_t cell_voltage[5];
    /* ... */
};
```

### 好处

1. **隐藏实现**：内部加字段、换算法，外部代码一行不用改（只要接口不变）
2. **强制走接口**：外部改不了成员 → 校验逻辑不可能被绕过 → 数据一致性有保证
3. **边界清晰**：外部能做的只有头文件里声明的那几件事，代码读起来不费脑
4. **ABI 稳定**：动态库升级时结构体变大，不影响已编译的外部代码

### 代价

1. 外部不知道大小 → 不能在栈上创建（`BQ769_t bq;` 编不过），必须 `Create/Destroy`（堆分配）
2. 访问成员必须过函数 → 多一次函数调用（现代编译器大多能内联，开销可忽略）

### 对比实验：强制走接口（example6_opaque_enforce/）

同一个"温度告警模块"写两个版本，用同一组"恶意操作"对比：

| 恶意操作 | 公开结构体版 | 不透明指针版 |
|---------|-------------|-------------|
| `ta->alarm_count = 999;`（伪造告警次数） | ✅ 编译通过，得逞 | ✗ 编译报错 invalid use of incomplete type |
| `ta->threshold = -1000;`（让任何温度都告警） | ✅ 编译通过，得逞 | ✗ 同上 |
| 绕过接口后数据一致性 | count 和 max_temp 立刻不一致 | 破坏不了，永远一致 |

```bash
make example6    # 跑一遍看两幕对比
```

结论：公开结构体里，接口里的校验和一致性维护是"防君子不防小人"；不透明指针把"只能走接口"变成了**编译期强制**——想违规的代码根本编不过。

### 身边的例子

- `FILE *`：你从没见过 glibc 的 `struct _IO_FILE` 内容——标准的 handle 模式
- FreeRTOS 的 TCB（任务控制块）：对应用层不可见
- 商业 SDK（蓝牙/加密库）：全是 `xxx_create()` + `xxx_destroy()` + 接口函数

### 动手改造你真实的 BMS 代码（对应原文实践 2）

改造 `Int_BQ769.c` 的四步：

1. `Int_BQ769.h` 里删掉结构体定义，只留 `typedef struct BQ769_t BQ769_t;` + 接口声明
2. 结构体定义挪进 `Int_BQ769.c`
3. 所有外部"直接访问成员"的代码，改成调用接口函数
4. 重新编译——**编译器会帮你列出所有越界访问**，改到编译通过为止

（本文件夹 practice2_bq769_opaque/ 是完整示范，先看示范再改自己的。）

---

## 4. 模块化设计

### 一句话总结

**`.h` 是"合同"（对外接口），`.c` 是"实现"（内部细节）。** 外部只依赖 .h，不关心 .c 里怎么写。合同不能乱改，实现随便换。你的 BMS 三层架构（APP/Com/Int）本质就是在做这件事。

### .h 放什么、不放什么

| ✅ 放（对外可见） | ❌ 不放 |
|------------------|---------|
| 函数声明 `int BQ769_Init(BQ769_t *bq);` | 函数实现 `{ ... }` |
| 类型定义（typedef、enum、宏） | **全局变量定义** `int g_count = 0;` |
| 结构体定义（视封装程度，见第 3 节） | static 变量/函数 |
| `extern` 变量声明 | 可执行代码 |

### include guard（防重复包含）

```c
#ifndef BQ769_H
#define BQ769_H
/* ... */
#endif

/* 或现代编译器都支持的等价写法 */
#pragma once
```

没有 guard 会怎样：`a.h` 被 `b.h` 和 `c.h` 都 include，而 `main.c` 又 include 了 `b.h`、`c.h` → `a.h` 的内容被展开两次 → 类型/宏重复定义，编译报错。

### static 隐藏实现

```c
// modbus.c
static int crc16(const uint8_t *buf, int len) { /* ... */ }  // 私有函数：外面调不了
static uint8_t rx_buf[256];                                  // 私有状态：外面碰不到

int modbus_read_regs(/* ... */) {          // 公开接口
    /* 内部随意使用 crc16、rx_buf */
}
```

外部文件调用 `crc16` → 链接错误（undefined reference）。**这就是 C 的"封装"。**（example5_module_logger/、practice3_static_module/ 都是这个模式，跑起来看。）

### 头文件的四条铁律

1. **不放全局变量定义**——只放 `extern` 声明（为什么？见第 8 节 Q1）
2. **不放函数实现**——只放声明
3. **必须有 include guard**
4. **尽量自包含**——用到什么类型就 include 什么，不指望使用者先 include 别的

### 一个好习惯

**每个 .c 都 include 自己的 .h。** 编译器会帮你检查"声明和定义是否一致"——函数签名写错了立刻报错，而不是等链接期才炸。

---

## 5. static 与 extern 详解

### static 的三种用法

| 位置 | 作用 | 记忆 |
|------|------|------|
| static 局部变量 | 生命周期 = 整个进程，值在两次调用间保留（Week 1 讲过，在 data/bss 段） | "只初始化一次" |
| static 全局变量 | 作用域 = 本文件（内部链接），其他文件看不见 | "模块私有状态" |
| static 函数 | 只能被本文件调用 | "模块私有函数" |

### extern 的用法

| 用法 | 说明 |
|------|------|
| `extern int g_log_level;` | 声明"g_log_level 在别的 .c 里定义"，**不分配内存** |
| 函数 | 函数默认就是 extern（全程序可见），不需要写 |
| `extern "C"` | C++ 里调用 C 库用（阻止名字改编），P2 学 C++ 时会遇到 |

### 一句话区分

**static = 内部链接（自家用）；extern = 外部链接（声明别人家的）。** 链接器只允许"同名强符号"出现一次，static 就是用来避免重名冲突、隐藏实现的工具。

---

## 6. 动手实践清单

（对应原文 Phase 0 Week 2 的"动手实践"，代码都在本文件夹）

### 实践 1：事件分发器（practice1_event_dispatcher.c）

注册回调 → 触发事件 → 回调被调用。

```bash
make practice1
```

观察点：

- 同一个事件挂了两个回调（BMS 板 + 充电柜），触发时**依次**被调用
- 回调拿到的 user_data 就是注册时塞进去的那个字符串
- `dispatcher_register` 里 "回调链满了返回 -1" 是真实框架的常见设计

### 实践 2：BQ769 驱动不透明指针改造版（practice2_bq769_opaque/）

```bash
make practice2
```

观察点：

- main.c 里只有 `BQ769_t *bq`，任何直接访问成员的代码都编不过（文件里有注释掉的 ✗ 示范）
- 初始化有芯片 ID 校验，外部无法绕过（因为改不了成员）
- 改造完后，对照第 3 节的四步去改你的真实 `Int_BQ769.c`

### 实践 3：static 限制模块内部函数（practice3_static_module/）

```bash
make practice3         # 正常版本：私有状态只能通过接口访问
make practice3_break   # 反面教材：故意调用私有函数/变量 → 预期编译报错
```

观察点：

- 报错信息 `'adc_read_raw' undeclared` / `undefined reference` 就是 static 隔离生效的证据
- 私有校准系数 `g_cal_gain` 只能通过 `voltage_set_cal()` 改，函数里还能拒绝非法值

---

## 7. 本周产出检查清单

完成以下所有项才算过掉 Week 2：

- [ ] 事件分发器 demo（注册 + 触发）——practice1 跑通，能讲清"注册"和"触发"各做了什么
- [ ] BQ769 驱动不透明指针改造版——practice2 跑通，且把真实 `Int_BQ769.c` 也改造了（不只是看 demo！）
- [ ] 能解释：为什么头文件里不该放全局变量定义？static 和 extern 各自用于什么场景？（答案在第 8 节）
- [ ] 能不看资料写出 `void (*func)(int)` 并 typedef，能说出 `void *func(int)` 和它的区别
- [ ] 能把 FreeRTOS 的 `xTaskCreate` 参数跟函数指针对上号
- [ ] 能解释回调里 user_data 是干什么的

**要点速记（Week 2 核心结论）：**

- 函数指针存的是"函数入口地址"；`void (*f)(int)` 是指针，`void *f(int)` 是函数。
- 回调 = 把函数指针交给框架，框架在合适时机回头调用；user_data 用来给回调传上下文。
- 不透明指针 = 头文件只给 `typedef struct X X;`，定义藏 .c；好处是隐藏实现 + 强制走接口。
- static = 私有（文件内可见）；extern = 声明别处的全局变量；头文件只放声明，定义只能有一处。
- .h 是合同（声明），.c 是实现；include guard 防重复包含。

---

## 8. 问题答案解析

### Q1：为什么头文件里不该放全局变量定义？（本周产出的核心问题）

**答**：头文件会被多个 .c 文件 include。`int g_count = 0;` 是**定义**（分配内存），每 include 一次，那个 .c 编译出的 .o 里就有一份 g_count。链接时多个 .o 出现同名强符号 → 链接器直接报错：

```
multiple definition of `g_count'
```

正确姿势：定义放在**一个** .c 里，头文件里只放声明：

```c
// logger.c
int g_log_level = 1;        // 全程序唯一的定义

// logger.h
extern int g_log_level;     // 声明："g_log_level 在某个 .c 里定义"，可重复出现无数次
```

**声明可以重复无数次，定义只能有一处。**（example5_module_logger/ 就是这么写的，跑一遍看。）

补充细节：`int g;`（不带初始化）在 gcc ≥ 10 默认下也会报 multiple definition；老编译器（gcc ≤ 9 的 -fcommon）会"侥幸"合并通过——别赌编译器版本，按规范写。

例外情况（知道即可）：头文件里放 `static int g = 0;` 合法，但每个 .c 会得到一份**互不相干**的副本（改了一个，别的文件看到的是另一个值）——几乎永远是 bug 来源。const 变量在 C 里默认也是外部链接，跨文件使用同样要 extern 声明。

**亲自验证（可选）**：

```bash
# 1. 在 example5_module_logger/logger.h 里把 extern int g_log_level;
#    改成 int g_log_level = 1;（即"定义"放进头文件）
# 2. 重新编译 → main.c 和 logger.c 各拿到一份定义
#    → 链接报 multiple definition of `g_log_level'
```

### Q2：static 和 extern 各自用于什么场景？

**答**：

- **static**：
  - static 局部变量 → 函数内需要"记住上次状态"（计数器、缓存、上次的采样值）
  - static 全局变量 → 模块私有状态（驱动的句柄、缓冲区，不许别的文件碰）
  - static 函数 → 模块内部辅助函数（i2c_read_reg、crc8 这类实现细节）
  - 共同点：**内部链接**，名字不出文件，防重名 + 隐藏实现
- **extern**：
  - 头文件里声明跨文件共享的全局变量（定义在某个 .c 里）
  - 函数默认 extern，不用写
  - 工程实践：全局变量能不用就不用；非要跨文件共享，优先用 get/set 函数接口（能加校验、加锁），而不是裸 extern 变量

### Q3：为什么 FreeRTOS 任务入口是函数指针？

**答**：调度器只关心"这段代码的入口地址"，不关心函数叫什么名字。创建任务时把函数地址存进 TCB，切换任务时把 PC 指过去执行。用函数指针，内核框架和用户逻辑彻底解耦——内核不认识你的 `vLedTask`，照样能调度。中断向量表同理：Cortex-M 上电时取的是向量表里 Reset_Handler 的地址。

### Q4：回调函数怎么拿到自己的上下文？

**答**：`void *user_data`。注册时把对象指针塞进去，触发时原样还回来，回调里强转回来用。这是 C 语言"闭包"的手工实现。没有它，同一个回调就没法服务多个对象。

### Q5：不透明指针模式下外部怎么创建对象？为什么不能 `BQ769_t bq;`？

**答**：外部不知道结构体大小（定义在 .c 里），编译器算不出 `sizeof(BQ769_t)`，所以栈上定义编不过。必须 `BQ769_Create()`（内部 malloc 或静态对象池）返回指针，用完 `BQ769_Destroy()`。在嵌入式裸机上常把 Create 改成"从静态对象池里取"来避免用堆。

### Q6：函数名为什么能直接赋给函数指针？`&func` 和 `func` 一样吗？

**答**：函数名在表达式中自动退化为"函数入口地址"（就像数组名退化为首元素地址），所以 `func` 与 `&func` 等价，`fp(10)` 与 `(*fp)(10)` 也等价。

### Q7：回调函数里有什么限制？

**答**：看回调运行在什么上下文。普通线程上下文（epoll/MQTT 回调）没有特殊限制；中断上下文（ISR）里的回调不能 sleep、不能用可睡眠锁、不能 malloc；FreeRTOS 定时器回调运行在 timer 服务任务里，不能阻塞。面试常问，Phase 1 Week 11（信号）还会深入。

### Q8：`static` 函数和普通函数，对链接器来说有什么区别？

**答**：static 函数是内部链接——符号只在本 .o 里可见，别的文件可以定义同名函数不冲突，链接器不会把外部引用解析到它。普通函数是外部链接——全程序唯一，两个 .o 有同名普通函数会 multiple definition。所以"工具函数一律 static"是 C 项目的基本纪律。

---

## 9. 用 GDB 看函数指针

```bash
gcc -g -O0 example1_func_ptr_basic.c -o example1
gdb ./example1
(gdb) break main
(gdb) run
(gdb) p/x say_hello        # 函数入口地址 —— 和 Week1 里 main 的地址在同一个区间（text 段）
(gdb) call say_hello(7)    # 直接调用函数
(gdb) next                 # 单步到 fp 赋值之后
(gdb) p fp                 # fp 里存的就是 say_hello 的地址
(gdb) call fp(9)           # 通过函数指针调用
```

看到"函数名 = 地址、函数指针 = 存地址的变量"，Week 1 的指针概念就完全闭环了。

---

## 10. 本周学习建议

### 节奏建议（7 天分配）

| 天 | 内容 |
|----|------|
| 周一 | 函数指针：example1 + 第 1 节笔记 |
| 周二 | 回调机制：example2/3 + 第 2 节笔记 |
| 周三 | 不透明指针：example4 + 第 3 节笔记 |
| 周四 | 模块化 + static/extern：example5 + 第 4/5 节笔记 |
| 周五 | 实践 1：事件分发器 |
| 周六 | 实践 2/3 + 改造真实 Int_BQ769.c |
| 周日 | 复盘：过第 7 节检查清单 + push GitHub |

### 比打卡更重要的五件事

1. **真的改造你的 Int_BQ769.c**。practice2 是示范，照着把真实项目改成不透明指针版，编译 + 上板测试通过才算完成。这是本周含金量最高的一件事——面试能讲"我用不透明指针封装了 BQ769 驱动"。
2. **翻 FreeRTOS 源码**：搜 `TaskFunction_t`（task.h）和 `xTaskCreate`（tasks.c），亲眼确认"任务入口就是函数指针"。你学过 FreeRTOS，这是把新知识和旧知识焊在一起的绝佳机会。
3. **进阶练习（可选但推荐）**：用"回调 + 注册表"实现一个串口协议解析器——收到一帧 → 按帧类型查表 → 调用注册好的处理函数。这比事件分发器更接近网关项目的真实需求。
4. **养成 `-Wall -Wextra` 零警告的习惯**：本周所有代码都该无警告编译通过。警告是编译器在帮你发现"以后会变成 bug 的东西"。
5. **push GitHub**：把 Week 1 + Week 2 的笔记和代码提交，commit message 写清楚（参照路线图的每周检查清单）。

---

> **提醒**：Week 2 是 Week 3-4 拆解智能网关源码前的最后一块拼图——网关项目里的 epoll 回调、MQTT 回调、模块化目录结构，全是这一周的知识点。学完这周，你回头看自己的智能网关代码，应该能看懂"它为什么要这样组织"。
