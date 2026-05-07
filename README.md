  # Calendar — STM32 电子日历/时钟

基于 **STM32F103C8T6** 的桌面电子日历，配备 128x64 OLED 屏幕显示、AHT20 温湿度传感器读数，并通过旋转编码器进行交互设置。

![硬件概览](docs/hardware_overview.jpg)

---

## 目录

- [功能特性](#功能特性)
- [硬件平台](#硬件平台)
- [引脚分配](#引脚分配)
- [软件架构](#软件架构)
- [构建与烧录](#构建与烧录)
- [操作说明](#操作说明)
- [模块详解](#模块详解)
- [依赖项](#依赖项)
- [项目来源](#项目来源)

---

## 功能特性

- **实时时钟** — 显示年-月-日、星期、时:分:秒，走时精确（32.768kHz LSE）
- **温湿度监测** — 通过 AHT20 传感器采集并实时显示温湿度
- **OLED 图形界面** — 128×64 分辨率，显示中文日期/图标/数值
- **旋钮交互** — 旋转编码器切换/修改设置项，按下确认
- **时间设置** — 支持按顺序设置年→月→日→时→分→秒，设置完秒后自动保存
- **掉电保持** — 首次设置时间后通过 BKP 寄存器标记，复位后时间不丢失

---

## 硬件平台

| 项目           | 规格                         |
| -------------- | ---------------------------- |
| **MCU**        | STM32F103C8T6 (Cortex-M3)    |
| **主频**       | 72 MHz                       |
| **Flash**      | 64 KB                        |
| **SRAM**       | 20 KB                        |
| **HSE 晶振**   | 8 MHz                        |
| **LSE 晶振**   | 32.768 kHz（RTC 专用）       |
| **显示屏**     | 128×64 OLED (CH1116 / I2C)   |
| **传感器**     | AHT20 温湿度 (I2C)           |
| **交互器件**   | 旋转编码器 (增量式) + 按钮   |
| **调试口**     | SWD (PA13/PA14)              |
| **串口**       | USART2 (PA2/PA3, 115200)     |

---

## 引脚分配

| 引脚     | 功能               | 用途                        |
| -------- | ------------------ | --------------------------- |
| PA2      | USART2_TX          | 串口调试输出                |
| PA3      | USART2_RX          | 串口调试输入                |
| PA8      | TIM1_CH1           | 编码器相位 A 输入           |
| PA9      | TIM1_CH2           | 编码器相位 B 输入           |
| PB6      | I2C1_SCL           | OLED + AHT20 时钟线         |
| PB7      | I2C1_SDA           | OLED + AHT20 数据线         |
| PB15     | GPIO_Input (上拉)  | 编码器按钮（按下 → GND）    |
| PA13     | SWDIO              | 调试接口                    |
| PA14     | SWCLK              | 调试接口时钟                |

> **I2C 地址：** OLED (CH1116) — `0x7A`，AHT20 — `0x70`

---

## 软件架构

```
├── App/                    # 应用业务逻辑层
│   ├── Inc/task_main.h     # 主任务声明
│   └── Src/task_main.c     # 主循环：状态机、显示更新、旋钮回调
├── Core/                   # CubeMX 生成的硬件抽象层
│   ├── Src/main.c          # 程序入口、系统时钟、外设初始化
│   ├── Src/gpio.c          # GPIO 初始化
│   ├── Src/i2c.c           # I2C1 初始化 (400kHz)
│   ├── Src/rtc.c           # RTC 外设初始化
│   ├── Src/tim.c           # TIM1 编码器模式
│   ├── Src/usart.c         # USART2 (115200)
│   └── ...
├── Lib/                    # 用户自定义库
│   ├── Inc/oled.h          # OLED 驱动 (CH1116)
│   ├── Inc/font.h          # 字库/图标定义
│   ├── Inc/AHT20.h         # AHT20 传感器驱动
│   ├── Inc/kk_rtc.h        # RTC 高级封装 (UNIX 时间戳)
│   ├── Inc/knob.h          # 旋钮编码器驱动
│   ├── Src/oled.c          # OLED 驱动 + 绘图 API
│   ├── Src/font.c          # 4 套 ASCII 字库 + 16×16 中文 + 3 张图标
│   ├── Src/AHT20.c         # AHT20 初始化/读取
│   ├── Src/kk_rtc.c        # UNIX 时间戳 ↔ RTC
│   └── Src/knob.c          # 编码器轮询 + 按钮消抖
├── Drivers/                # ST 官方 HAL 库 + CMSIS
├── CMakeLists.txt          # CMake 构建配置
└── STM32F103C8TX_FLASH.ld  # 链接脚本
```

### 程序执行流程

```
main()
 ├─ HAL_Init()                     // HAL 库 + SysTick 初始化
 ├─ SystemClock_Config()           // 72MHz (HSE 8MHz ×9)
 ├─ MX_GPIO_Init()                 // 按钮 PB15
 ├─ MX_I2C1_Init()                 // I2C 400kHz
 ├─ MX_RTC_Init()                  // RTC 外设
 ├─ MX_TIM1_Init()                // TIM1 编码器模式
 ├─ MX_USART2_UART_Init()          // 串口 115200
 │
 ├─ MainTaskInit()                 // 应用初始化
 │    ├─ OLED_Init()               // OLED 上电
 │    ├─ aht20_init()              // AHT20 校准
 │    ├─ KK_RTC_Init()             // RTC 时间恢复/默认
 │    ├─ Knob_Init()               // 编码器启动
 │    └─ 注册旋钮回调
 │
 └─ while(1)
      └─ MainTask()               // 每帧
           ├─ OLED_NewFrame()      // 清缓冲
           ├─ Knob_Loop()          // 处理旋钮
           ├─ [普通模式] 显示时间、温湿度
           ├─ [设置模式] 显示闪烁光标、调整字段
           └─ OLED_ShowFrame()     // 刷新屏幕
```

---

## 构建与烧录

### 前置条件

- **ARM GCC 工具链** (`arm-none-eabi-gcc`)
- **CMake** ≥ 3.0
- **OpenOCD** 或 **STM32_Programmer_CLI**（烧录用）

### 编译

```bash
# 在项目根目录下
mkdir -p build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=../cmake/gcc-arm-none-eabi.cmake
make -j$(nproc)
```

生成产物：`Calendar.elf`、`Calendar.hex`、`Calendar.bin`

### 烧录

**方式一 — 一键脚本（Windows）：**

双击 `下载这个例程.bat` 即可通过 SWD 烧录。

**方式二 — OpenOCD：**

```bash
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg -c "program build/Calendar.hex verify reset exit"
```

**方式三 — STM32_Programmer_CLI：**

```bash
STM32_Programmer_CLI.exe -c port=SWD -w build/Calendar.hex -rst
```

---

## 操作说明

### 普通模式（Normal）

上电后进入普通模式，屏幕显示：

- **第 1 行：** 星期 + 年-月-日
- **第 2 行：** 时:分:秒（冒号每秒闪烁）
- **第 3 行：** 温度计图标 + 温度值（℃）
- **第 4 行：** 湿度图标 + 湿度值（%RH）

### 设置模式（Setting）

1. **按下旋钮** → 进入设置模式，年份字段开始闪烁
2. **旋转旋钮** → 调整当前闪烁字段的值
3. **按下旋钮** → 确认当前字段，跳到下一个字段
4. 设置顺序：`年 → 月 → 日 → 时 → 分 → 秒`
5. **设置完秒后** → 自动保存时间并返回普通模式

> 光标以 **500ms** 周期闪烁，指示当前可调字段

---

## 模块详解

### 1. OLED 驱动 (`Lib/Src/oled.c`)

- 驱动芯片：**CH1116**，128×64 分辨率，I2C 接口
- **双缓冲机制**：`OLED_GRAM[8][128]` 8 页 × 128 列帧缓冲区
- **绘图 API**：
  - `OLED_DrawPoint()` — 画点
  - `OLED_DrawLine()` — 画线（Bresenham 算法）
  - `OLED_DrawRectangle()`、`OLED_DrawFillRectangle()` — 矩形
  - `OLED_DrawCircle()`、`OLED_DrawFillCircle()` — 圆
  - `OLED_DrawTriangle()` — 三角形
  - `OLED_PrintASCII()` — ASCII 字符打印（4 种字号）
  - `OLED_PrintChinese()` — 中文字符串打印（UTF-8 字库查找）
  - `OLED_ShowImage()` — 单色图片显示
- 作者：波特律动 (keysking)

### 2. 字体资源 (`Lib/Src/font.c`)

- 4 套 ASCII 字体：`8×6`、`12×6`、`16×8`、`24×12`
- 1 套 16×16 中文点阵字库
- 3 张图标：温度计、湿度、B站
- 字模由 [led.baud-dance.com](https://led.baud-dance.com) 生成

### 3. AHT20 驱动 (`Lib/Src/AHT20.c`)

- I2C 地址：`0x70`（7 位）
- 初始化：发送校准命令 `0xBE 0x08 0x00`
- 读取：触发测量 `0xAC 0x33 0x00` → 等待 75ms → 读取 7 字节
- 数据解析：20 位湿度 + 20 位温度，通过公式转换为实际值

### 4. RTC 封装 (`Lib/Src/kk_rtc.c`)

- **核心思路**：将 STM32 RTC 计数器当作 UNIX 时间戳（自 1970-01-01 的秒数）
- `KK_RTC_SetTime(struct tm*)` → `mktime()` 转 UNIX 时间戳 → 写入 RTC 计数器
- `KK_RTC_GetTime(struct tm*)` → 读取 RTC 计数器 → `gmtime()` 转 struct tm
- **首次上电**：默认时间 `2025-01-01 23:59:55`
- **掉电保持**：通过 BKP 寄存器写入标志 `0x2333`，复位后检测到标志则不再覆盖

### 5. 旋钮编码器驱动 (`Lib/Src/knob.c`)

- 利用 **TIM1 编码器模式** 硬件处理正交信号
- `Knob_Loop()` 轮询计数器值与中值 `32767` 比较判断旋转方向
- 支持注册回调：正转、反转、长按、短按
- 按钮带 **10ms 软件消抖**

---

## 依赖项

| 依赖               | 版本/来源                   | 用途                     |
| ------------------ | --------------------------- | ------------------------ |
| STM32 HAL F1       | Firmware v1.8.6             | 标准外设驱动库           |
| CMSIS              | ARM / ST                    | Cortex-M 核心访问层      |
| Newlib (printf)    | ARM GCC 内置                | 浮点格式化输出           |
| 波特律动 OLED 驱动 | [波特律动](https://keysking.github.io/) | CH1116 OLED 显示驱动 |
| 波特律动字模工具   | [led.baud-dance.com](https://led.baud-dance.com) | 字模/图标生成  |

---

## 项目来源

本项目改编自 **波特律动 (keysking)** 的 STM32 教学例程，在原项目基础上进行了功能扩展和结构重组。

---

## License

本项目基于 STM32 HAL 库开发，代码仅供学习参考。
