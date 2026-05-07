# API 参考手册

---

## 1. OLED 驱动 (`oled.h`)

### 初始化与帧控制

```c
void OLED_Init(void);               // OLED 初始化
void OLED_NewFrame(void);           // 清除帧缓冲
void OLED_ShowFrame(void);          // 将帧缓冲刷入屏幕
```

### 绘图 API

```c
void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t color);
void OLED_DrawLine(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint8_t color);
void OLED_DrawRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color);
void OLED_DrawFillRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color);
void OLED_DrawCircle(uint8_t x, uint8_t y, uint8_t r, uint8_t color);
void OLED_DrawFillCircle(uint8_t x, uint8_t y, uint8_t r, uint8_t color);
void OLED_DrawTriangle(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t color);
```

### 文本与图片

```c
void OLED_PrintASCII(uint8_t x, uint8_t y, const char *str, uint8_t size, uint8_t color);
    // size: 0=8×6, 1=12×6, 2=16×8, 3=24×12

void OLED_PrintChinese(uint8_t x, uint8_t y, const char *str, uint8_t color);
    // UTF-8 编码中文

void OLED_ShowImage(uint8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *img);
```

---

## 2. AHT20 温湿度 (`AHT20.h`)

```c
uint8_t aht20_init(void);          // 初始化/校准，成功返回 0
uint8_t aht20_read(float *temp, float *humidity);
    // 触发测量，返回 0 表示成功
    // temp: 温度值 (℃)
    // humidity: 湿度值 (%RH)
```

### 读取时序

1. 发送 `0xAC 0x33 0x00` 触发测量
2. 等待至少 75ms
3. 读取 7 字节数据
4. 解析：
   - 湿度 = `(data[1]<<12 | data[2]<<4 | data[3]>>4) / 1048576.0 * 100`
   - 温度 = `((data[3]&0x0F)<<16 | data[4]<<8 | data[5]) / 1048576.0 * 200 - 50`

---

## 3. RTC 封装 (`kk_rtc.h`)

```c
void KK_RTC_Init(void);            // 初始化 RTC
void KK_RTC_SetTime(struct tm *time);  // 设置时间（通过 UNIX 时间戳）
void KK_RTC_GetTime(struct tm *time);  // 读取当前时间
```

### 实现原理

将 STM32 RTC 的 32 位计数器直接作为 **UNIX 时间戳（UTC 秒数）** 使用：

- `KK_RTC_SetTime()`: `struct tm` → `mktime()` → 写入 `RTC->CNT`
- `KK_RTC_GetTime()`: 读取 `RTC->CNT` → `gmtime()` → `struct tm`

首次上电写入默认时间 `2025-01-01 23:59:55`，通过 BKP 寄存器 `0x2333` 标记已初始化。

---

## 4. 旋钮编码器 (`knob.h`)

```c
void Knob_Init(void);              // 启用 TIM1 编码器模式
void Knob_Loop(void);              // 在主循环中轮询

// 注册回调函数
void Knob_Left_Set_Callback(void (*cb)(void));   // 左旋（减）
void Knob_Right_Set_Callback(void (*cb)(void));  // 右旋（加）
void Knob_Press_Set_Callback(void (*cb)(void));  // 按下
void Knob_LongPress_Set_Callback(void (*cb)(void)); // 长按
```

---

## 5. 主任务 (`task_main.h`)

```c
void MainTaskInit(void);           // 应用初始化
void MainTask(void);               // 主循环单帧处理
```

### 日历状态机

```c
typedef enum {
    CalendarState_Normal = 0,      // 普通显示模式
    CalendarState_Setting          // 时间设置模式
} CalendarState;
```

#### Normal 模式

每秒刷新显示：星期、日期、时间、温度、湿度

#### Setting 模式

用户按以下顺序设置时间，光标以 500ms 周期闪烁：

```
Year → Month → Day → Hour → Minute → Second
```

设置完 Second 后自动保存并返回 Normal 模式。
