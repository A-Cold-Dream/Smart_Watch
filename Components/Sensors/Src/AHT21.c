#include "AHT21.h"
#include "sensor_i2c.h"
#include "FreeRTOS.h"
#include "task.h"

#define AHT21_ADDRESS       0x38U
#define AHT21_BUSY          0x80U
#define AHT21_STARTUP_MASK  0x18U
#define AHT21_CALIBRATED    0x08U
#define AHT21_FRAME_SIZE    7U
#define AHT21_RAW_SCALE     (1UL << 20)

volatile AHT21_Sample_t AHT21_Sample;

static uint8_t AHT21_WriteCommand(uint8_t command, uint8_t first, uint8_t second)
{
    const uint8_t bytes[] = {command, first, second};
    return SensorI2C_WriteBytes(AHT21_ADDRESS, bytes, sizeof(bytes));
}

static uint8_t AHT21_ReadBytes(uint8_t *bytes, uint8_t count)
{
    return SensorI2C_ReadBytes(AHT21_ADDRESS, bytes, count);
}

static uint8_t AHT21_RestoreRegister(uint8_t address)
{
    uint8_t response[3];
    if (!AHT21_WriteCommand(address, 0, 0)) return 0U;
    vTaskDelay(pdMS_TO_TICKS(5U));
    if (!AHT21_ReadBytes(response, sizeof(response))) return 0U;
    vTaskDelay(pdMS_TO_TICKS(10U));
    return AHT21_WriteCommand(0xB0U | address, response[1], response[2]);
}

static AHT21_Status_t AHT21_Check(void)
{
    uint8_t status, scl, sda;
    vTaskDelay(pdMS_TO_TICKS(500U));
    if (!SensorI2C_GetLines(&scl, &sda)) return AHT21_READ_ERROR;
    if (!scl && !sda) return AHT21_BOTH_LOW;
    if (!scl) return AHT21_SCL_LOW;
    if (!sda) return AHT21_SDA_LOW;
    if (!AHT21_ReadBytes(&status, 1U)) return AHT21_ADDRESS_NACK;
    if (status & AHT21_BUSY) return AHT21_READ_ERROR;
    if ((status & AHT21_STARTUP_MASK) == AHT21_STARTUP_MASK) return AHT21_BUS_OK;

    if (!AHT21_RestoreRegister(0x1BU) || !AHT21_RestoreRegister(0x1CU) ||
        !AHT21_RestoreRegister(0x1EU)) return AHT21_READ_ERROR;
    vTaskDelay(pdMS_TO_TICKS(10U));
    if (!AHT21_ReadBytes(&status, 1U) ||
        (status & (AHT21_BUSY | AHT21_CALIBRATED)) != AHT21_CALIBRATED)
        return AHT21_READ_ERROR;
    return AHT21_BUS_OK;
}

uint8_t AHT21_Init(void)
{
    AHT21_Status_t status = AHT21_Check();
    if (status == AHT21_BUS_OK) return 1U;
    taskENTER_CRITICAL();
    AHT21_Sample.valid = 0U;
    AHT21_Sample.status = status;
    taskEXIT_CRITICAL();
    return 0U;
}

static uint8_t AHT21_ReadFrame(uint8_t *frame)
{
    if (!AHT21_WriteCommand(0xACU, 0x33U, 0U)) return 0U;
    /* 等待转换期间释放共享总线，其他传感器仍能采样。 */
    vTaskDelay(pdMS_TO_TICKS(80U));
    for (unsigned attempt = 0; attempt < 6U; ++attempt) {
        uint8_t status;
        if (attempt) vTaskDelay(pdMS_TO_TICKS(10U));
        if (!AHT21_ReadBytes(&status, 1U)) return 0U;
        if (!(status & AHT21_BUSY))
            return AHT21_ReadBytes(frame, AHT21_FRAME_SIZE) &&
                   (frame[0] & (AHT21_BUSY | AHT21_CALIBRATED)) == AHT21_CALIBRATED;
    }
    return 0U;
}

static uint8_t AHT21_Crc8(const uint8_t *bytes, uint8_t count)
{
    uint8_t crc = 0xFFU;
    for (unsigned i = 0; i < count; ++i) {
        crc ^= bytes[i];
        for (unsigned bit = 0; bit < 8U; ++bit)
            crc = (uint8_t)((crc << 1) ^ ((crc & 0x80U) ? 0x31U : 0U));
    }
    return crc;
}

uint8_t AHT21_Read(void)
{
    AHT21_Sample_t sample = {0};
    uint8_t frame[AHT21_FRAME_SIZE];
    if (AHT21_ReadFrame(frame) && AHT21_Crc8(frame, AHT21_FRAME_SIZE - 1U) == frame[6]) {
        uint32_t humidity = ((uint32_t)frame[1] << 12) | ((uint32_t)frame[2] << 4) | (frame[3] >> 4);
        uint32_t temp = ((uint32_t)(frame[3] & 0x0FU) << 16) | ((uint32_t)frame[4] << 8) | frame[5];
        sample.humidity_x10 = (humidity * 1000UL + AHT21_RAW_SCALE / 2U) / AHT21_RAW_SCALE;
        sample.temperature_x10 = (int16_t)((temp * 2000UL + AHT21_RAW_SCALE / 2U) / AHT21_RAW_SCALE) - 500;
        sample.valid = 1U;
    } else {
        sample.status = AHT21_READ_ERROR;
    }
    taskENTER_CRITICAL();
    AHT21_Sample = sample;
    taskEXIT_CRITICAL();
    return sample.valid;
}
