# FreeRTOS Bootloader 项目指令

## 项目概述

这是一个基于 **SWM320 MCU** 的 **FreeRTOS 演示项目**，实现了嵌入式系统的多任务管理、网络通信和硬件控制功能。

**主要特性**:
- FreeRTOS v9.0.0 实时操作系统
- SWM320 微控制器支持
- Air7xx 无线网络模块集成
- 多任务架构（网络监听、主控、控制任务等）
- LED 和继电器控制
- UART 调试接口
- FAL（Flash Abstraction Layer）文件系统支持

## 工作区结构

```
├── APP/                          # 应用层
│   ├── main.c                   # 主程序入口
│   ├── FreeRTOSConfig.h         # FreeRTOS 配置
│   ├── task/                    # 任务模块
│   │   ├── start_task.c         # 启动任务
│   │   ├── listen_task.c        # 网络监听任务
│   │   ├── host_task.c          # 主控任务
│   │   └── crtl_task.c          # 控制任务
│   ├── network/                 # 网络通信
│   │   └── air7xx/              # Air7xx 无线模块驱动
│   ├── led_board/               # LED 和继电器控制
│   ├── work/                    # 工作流程模块
│   ├── cmdline/                 # 命令行解析
│   └── FreeRTOS/                # FreeRTOS 内核代码
├── framework/                    # 硬件框架层
│   ├── driver/                  # 通用驱动接口
│   ├── driver_port/             # SWM320 驱动实现
│   ├── lib_fal/                 # Flash 文件系统库
│   ├── lib_hc595/               # HC595 移位寄存器库
│   ├── lib_loopbuf/             # 循环缓冲区库
│   ├── lib_stropt/              # 字符串操作库
│   └── lib_utc/                 # UTC 时间库
├── wapp/                         # Web 应用相关
├── doc/                          # 文档
└── *.uvprojx                    # Keil uVision 项目文件
```

## 编码规范与约定

### 命名规范

- **文件**: 使用小写 + 下划线（`mytask.h`, `fk_typedef.h`）
- **宏定义**: 大写 + 下划线（`MaxSock`, `IO_hc595_sck`）
- **函数**: 小写 + 下划线（`mem_alloc()`, `thread_delay_ms()`）
- **中文注释**: 广泛使用，特别在函数说明和错误处理中

### 宏定义约定

框架层在 [framework/fk_typedef.h](framework/fk_typedef.h) 中定义了常用的宏，统一封装 FreeRTOS API：

```c
// 内存管理
#define mem_alloc(size)     pvPortMalloc(size)
#define mem_free(pv)        vPortFree(pv)

// 任务延迟
#define thread_delay_ms(ms) vTaskDelay(pdMS_TO_TICKS(ms))

// 队列操作
#define thread_mq_init(mq_name, Onesize, MqNum)  xQueueCreate(MqNum, Onesize)
#define thread_mq_send(mq, sbuf, size, time)     xQueueSend(mq, sbuf, time)
#define thread_mq_recv(mq, sbuf, size, time)     xQueueReceive(mq, sbuf, time)

// 系统时间（单位：ms）
#define get_sys_ticks()     ((uint32_t)(xTaskGetTickCount() * (1000.0/configTICK_RATE_HZ)))
```

**最佳实践**: 使用这些宏而不是直接调用 FreeRTOS API，便于维护和切换。

### 硬件控制约定

硬件 IO 定义集中在 [framework/framework.h](framework/framework.h)：

```c
#define NetRST          56              // 网络模块复位
#define IO_hc595_sck    35              // HC595 时钟
#define IO_HLW0         22              // 电源计量芯片 0
#define IO_HLW1         20              // 电源计量芯片 1
#define IO_ELC0         26              // 继电器 0
#define IO_ELC1         3               // 继电器 1
```

修改硬件映射时，在此文件中统一更新。

## 构建与部署

### 编译方式

使用 **Keil uVision** 打开项目文件：
- `framework.uvprojx` - 框架库项目
- `FreeRTOS.uvprojx` - 完整应用项目（推荐使用）

### 编译流程

1. 打开 Keil uVision
2. 打开 `FreeRTOS.uvprojx` 项目
3. Build → Rebuild All（或 Ctrl+Shift+F7）
4. 编译输出在 `out/` 目录

### 烧录

使用 SWM320 对应的下载器（JLINK/CMSIS-DAP）烧录生成的 `.bin` 或 `.hex` 文件。

## 常见任务类型

### 添加新任务

1. 在 [APP/task/](APP/task/) 中创建新的任务文件（例如 `new_task.c`）
2. 在文件中实现任务函数：
   ```c
   void new_task(void *arg)
   {
       while(1) {
           // 任务逻辑
           thread_delay_ms(100);
       }
   }
   ```
3. 在任务初始化函数中创建任务：
   ```c
   xTaskCreate(new_task, "new_task", 256, NULL, 1, NULL);
   ```
4. 在 [APP/task/start_task.c](APP/task/start_task.c) 中调用初始化函数

### 添加驱动器

1. 在 [framework/driver/](framework/driver/) 中定义接口
2. 在 [framework/driver_port/](framework/driver_port/) 中实现 SWM320 版本
3. 或者直接在驱动端口中实现完整功能

### 网络通信

Air7xx 无线模块驱动位于 [APP/network/air7xx/](APP/network/air7xx/)，支持：
- HTTP GET 文件下载（获取大小、获取数据、完成）
- 设备初始化和复位
- 底层命令交互

**文件传输任务**参考 [APP/work/work_debug.c](APP/work/work_debug.c) 和相关网络模块。

## 常见问题与陷阱

### 硬故障处理

main.c 中定义了各类硬故障处理器：
- `HardFault_Handler()` - 硬故障
- `MemManage_Handler()` - 内存管理故障（通常是野指针）
- `BusFault_Handler()` - 总线故障（访问不存在的寄存器）
- `UsageFault_Handler()` - 使用错误

调试时检查串口输出确定故障类型。

### 栈溢出检测

`vApplicationStackOverflowHook()` 检测栈溢出，输出任务名称。任务栈大小在 `xTaskCreate()` 中指定，根据任务复杂度调整。

### 内存管理

使用 `mem_alloc()` 和 `mem_free()` 而不是 C 库的 `malloc()/free()`：
- 使用 `mem_get_free()` 检查剩余堆内存
- 注意内存碎片化，大任务应在初始化时分配

### UART 调试

[APP/main.c](APP/main.c) 中 `fputc()` 拦截 printf 调用，输出到 UART0：
- 波特率: 115200
- 使用 `myprintf()` 或标准 `printf()` 即可

## 工作流程建议

### 功能开发流程

1. **需求分析** → 设计任务分解和通信接口
2. **模块实现** → 按驱动 → 库 → 应用层的顺序编码
3. **本地测试** → 通过串口日志验证功能
4. **集成测试** → 多任务协作和边界条件测试
5. **优化** → 性能评估和内存调优

### 调试技巧

- 使用 `myprintf()` 在关键位置输出调试信息
- 监控 `mem_get_free()` 检查内存泄漏
- 通过 `get_sys_ticks()` 测量任务执行时间
- 启用 FreeRTOS 的 `configUSE_TRACE_FACILITY` 进行任务追踪

## 相关文件导航

| 功能 | 关键文件 |
|------|--------|
| 配置 | [FreeRTOSConfig.h](APP/FreeRTOSConfig.h), [framework.h](framework/framework.h) |
| 任务管理 | [APP/task/mytask.h](APP/task/mytask.h), [APP/task/start_task.c](APP/task/start_task.c) |
| 网络通信 | [APP/network/network.h](APP/network/network.h), [APP/network/air7xx/](APP/network/air7xx/) |
| 硬件驱动 | [framework/driver/](framework/driver/), [framework/driver_port/](framework/driver_port/) |
| 类型定义与宏 | [framework/fk_typedef.h](framework/fk_typedef.h) |
| UART 调试 | [APP/main.c](APP/main.c) |

## AI 助手指导

当请求代码改进或新增功能时，请描述：
1. **模块位置** - 修改的是应用、驱动还是库代码
2. **相关任务** - 涉及的任务或功能模块
3. **预期行为** - 改动后的期望结果
4. **约束条件** - 内存、性能或兼容性限制

这样有助于生成符合项目约定且高效的代码。
