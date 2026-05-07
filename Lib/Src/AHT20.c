//
// Created by xxzmz on 6/5/2026.
//

#include "AHT20.h"

#include "stm32f1xx_hal.h"

#define AHT20_ADDRESS 0x70

void aht20_init()
{
    HAL_Delay(40);
    uint8_t read = 0;
    HAL_I2C_Master_Receive(&hi2c1, AHT20_ADDRESS, &read, 1, HAL_MAX_DELAY);
    if ((read & 0x80) == 0)
    {
        uint8_t write[3] = {0xBE, 0x08, 0x00};
        HAL_I2C_Master_Transmit(&hi2c1, AHT20_ADDRESS, write, 3, HAL_MAX_DELAY);
    }
}

void aht20_read(float* temperature, float* humidity)
{
    uint8_t send[3] = {0xAC, 0x33, 0x00};
    uint8_t read[7] = {0};
    HAL_I2C_Master_Transmit(&hi2c1, AHT20_ADDRESS, send, 3, HAL_MAX_DELAY);
    HAL_Delay(75);
    HAL_I2C_Master_Receive(&hi2c1, AHT20_ADDRESS, read, 7, HAL_MAX_DELAY);
    if ((read[0]&0x80) == 0)
    {
        uint32_t data = 0;
        data = ((uint32_t)read[3] >> 4) + ((uint32_t)read[2] << 4) + ((uint32_t)read[1] << 12);
        *humidity = data * 100.0f / (1 << 20);

        data = (((uint32_t)read[3] & 0x0F) << 16) + ((uint32_t)read[4] << 8) + (uint32_t)read[5];
        *temperature = data * 200.0f / (1 << 20) - 50;
    }
}
