/**
 * @file kk_knob.c
 * @brief 旋钮编码器驱动实现文件
 */

#include "kk_knob.h"

KnobCallback onForwardCallback = NULL;
KnobCallback onBackwardCallback = NULL;
KnobCallback onPressCallback = NULL;

void Knob_SetForwardCallback(KnobCallback callback)
{
    onForwardCallback = callback;
}
void Knob_SetBackwardCallback(KnobCallback callback)
{
    onBackwardCallback = callback;
}
void Knob_SetPressedCallback(KnobCallback callback)
{
    onPressCallback = callback;
}

void Knob_Init()
{
    HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
    __HAL_TIM_SET_COUNTER(&htim1, 65535/2);
}

void Knob_Loop()
{
    uint32_t counter = __HAL_TIM_GET_COUNTER(&htim1);
    if (counter > 65535/2)
    {
        //implement foreword task
        if (onForwardCallback != NULL)
        {
            onForwardCallback();
        }
    }
    else if (counter < 65535/2)
    {
        //implement backword task
        if (onBackwardCallback != NULL)
        {
            onBackwardCallback();
        }
    }

    static uint8_t callback_state = 0;
    static uint8_t pressedtime = 0;
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_15) == GPIO_PIN_RESET)
    {
        if (pressedtime == 0)
        {
            pressedtime = HAL_GetTick();
        }
        if (callback_state == 0 && HAL_GetTick() - pressedtime > 10 && onPressCallback != NULL)
        {
            onPressCallback();
            callback_state = 1;
        }
    }
    else
    {
        callback_state = 0;
        pressedtime = 0;
    }
    __HAL_TIM_SET_COUNTER(&htim1, 65535/2);
}