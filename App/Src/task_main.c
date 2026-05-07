/**
 * @file task_main.c
 * @brief 主任务文件，实现日历显示和时间设置功能
 */

#include "task_main.h"
struct tm setting_time;
char weeks[7][10] = {"Sun", "Mon", "Tues", "Wed", "Thurs", "Fri", "Sat"};
typedef enum
{
    CalendarState_Normal,
    CalendarState_Setting
}CalendarState;
CalendarState calendar_state = CalendarState_Normal;

typedef enum
{
    Year,
    Month,
    Day,
    Hour,
    Minute,
    Second
}CursorSetting;
CursorSetting cursor_setting = Year;

typedef struct
{
    uint8_t x1;
    uint8_t y1;
    uint8_t x2;
    uint8_t y2;
}CursorPosition;
CursorPosition cursorPositions[6] = {
    {0 + 0 * 8, 17, 0 + 4 * 8, 17},   // Year
    {0 + 5 * 8, 17, 0 + 7 * 8, 17},   // Month
    {0 + 8 * 8, 17, 0 + 10 * 8, 17},  // Day
    {16 + 0 * 12, 45, 16 + 2 * 12, 45}, // Hour
    {16 + 3 * 12, 45, 16 + 5 * 12, 45}, // Minute
    {16 + 6 * 12, 45, 16 + 8 * 12, 45}, // Second
};
void ShowCursor()
{
    static uint32_t startTime = 0;
    uint32_t difference = HAL_GetTick() - startTime;
    if (difference > 1000)
    {
        startTime = HAL_GetTick();
    }
    else if (difference > 500)
    {
        CursorPosition position = cursorPositions[cursor_setting];
        OLED_DrawLine(position.x1, position.y1, position.x2, position.y2,OLED_COLOR_NORMAL);
    }
}

void Knob_onForward()
{
    char message[]="It is on Forward\r\n";
    HAL_UART_Transmit(&huart2, (uint8_t*)message, sizeof(message), HAL_MAX_DELAY);
    switch (cursor_setting)
    {
    case Year:
        setting_time.tm_year++;
        break;
    case Month:
        setting_time.tm_mon++;
        if (setting_time.tm_mon > 11)
            setting_time.tm_mon = 0;
        break;
    case Day:
        setting_time.tm_mday++;
        if (setting_time.tm_mday > 31)
            setting_time.tm_mday = 1;
        break;
    case Hour:
        setting_time.tm_hour++;
        if (setting_time.tm_hour > 23)
            setting_time.tm_hour = 0;
        break;
    case Minute:
        setting_time.tm_min++;
        if (setting_time.tm_min > 59)
            setting_time.tm_min = 0;
        break;
    case Second:
        setting_time.tm_sec++;
        if (setting_time.tm_sec > 59)
            setting_time.tm_sec = 0;
        break;
    }
}

void Knob_onBackward()
{
    char message[]="It is on BackWard\r\n";
    HAL_UART_Transmit(&huart2, (uint8_t*)message, sizeof(message), HAL_MAX_DELAY);
    switch (cursor_setting)
    {
    case Year:
        setting_time.tm_year--;
        if (setting_time.tm_year < 70)
            setting_time.tm_year = 70;
        break;
    case Month:
        setting_time.tm_mon--;
        if (setting_time.tm_mon < 1)
            setting_time.tm_mon = 12;
        break;
    case Day:
        setting_time.tm_mday--;
        if (setting_time.tm_mday < 1)
            setting_time.tm_mday = 31;
        break;
    case Hour:
        setting_time.tm_hour--;
        if (setting_time.tm_hour < 0)
            setting_time.tm_hour = 23;
        break;
    case Minute:
        setting_time.tm_min--;
        if (setting_time.tm_min < 0)
            setting_time.tm_min = 59;
        break;
    case Second:
        setting_time.tm_sec--;
        if (setting_time.tm_sec < 0)
            setting_time.tm_sec = 59;
        break;
    }
}




void Knob_onPress()
{
    char message[]="It is on Press\r\n";
    HAL_UART_Transmit(&huart2, (uint8_t*)message, sizeof(message), HAL_MAX_DELAY);
    if (calendar_state == CalendarState_Normal)
    {
        cursor_setting = Year;
        calendar_state = CalendarState_Setting;
        setting_time = *KK_RTC_GetTime();
    }
    else
    {
        if (cursor_setting == Second)
        {
            KK_RTC_SetTime(&setting_time);
            calendar_state = CalendarState_Normal;
        }
        else
        {
            cursor_setting++;
        }
    }
}

void MainTaskInit()
{
    HAL_Delay(20);
    OLED_Init();
    KK_RTC_Init();
    Knob_Init();
    Knob_SetForwardCallback(Knob_onForward);
    Knob_SetBackwardCallback(Knob_onBackward);
    Knob_SetPressedCallback(Knob_onPress);
}

void ShowTime(struct tm* time)
{
    char message[50]="";

    //Show Date
    sprintf(message, "%d-%02d-%02d", (*time).tm_year + 1900, (*time).tm_mon + 1, (*time).tm_mday);
    OLED_PrintASCIIString(0, 0, message, &afont16x8, OLED_COLOR_NORMAL);

    //Show Week
    char* week = weeks[(*time).tm_wday];
    uint8_t x_week = (48 - strlen(week) * 8)/2 + 80;
    OLED_PrintASCIIString(x_week, 0, week, &afont16x8, OLED_COLOR_NORMAL);

    //Show Time
    sprintf(message, "%02d:%02d:%02d", (*time).tm_hour, (*time).tm_min, (*time).tm_sec);
    OLED_PrintASCIIString(16, 20, message, &afont24x12, OLED_COLOR_NORMAL);

    //Show Temperature
    float temperature = 0.0f;
    float humidity = 0.0f;
    aht20_read(&temperature, &humidity);
    OLED_DrawImage(0, 48, &temperatureImg, OLED_COLOR_NORMAL);
    //sprintf(message, "%.1fC %.1f%%", temperature, humidity);
    sprintf(message, "%.1fC", temperature, humidity);
    OLED_PrintASCIIString(17, 48, message, &afont16x8, OLED_COLOR_NORMAL);
    OLED_DrawImage(72, 48, &humidityImg, OLED_COLOR_NORMAL);
    sprintf(message, "%.1f%%", temperature, humidity);
    OLED_PrintASCIIString(89, 48, message, &afont16x8, OLED_COLOR_NORMAL);
}

void MainTask()
{
    OLED_NewFrame();

    Knob_Loop();
    if (calendar_state == CalendarState_Normal)
    {
        struct tm* now =  KK_RTC_GetTime();
        ShowTime(now);
    }
    else
    {
        ShowTime(&setting_time);
        ShowCursor();
    }
    OLED_ShowFrame();
}