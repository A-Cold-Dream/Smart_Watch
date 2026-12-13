#include "MPU6050.h"
#include "FreeRTOS.h"
#include "task.h"
#include "sensor_i2c.h"

#define MPU6050_ADDRESS       0x68U
#define MPU6050_WHO_AM_I      0x75U
#define MPU6050_PWR_MGMT_1    0x6BU
#define MPU6050_PWR_MGMT_2    0x6CU
#define MPU6050_CONFIG        0x1AU
#define MPU6050_GYRO_CONFIG   0x1BU
#define MPU6050_ACCEL_CONFIG  0x1CU
#define MPU6050_ACCEL_XOUT_H  0x3BU

volatile MPU6050_Sample_t MPU6050_Sample;
static uint8_t initialized;

static uint8_t MPU6050_Init(void)
{
    uint8_t identity;
    if (!SensorI2C_Read(MPU6050_ADDRESS, MPU6050_WHO_AM_I, &identity, 1U) || identity != 0x68U)
    {
        return 0U;
    }
    if (!SensorI2C_Write(MPU6050_ADDRESS, MPU6050_PWR_MGMT_1, 0x01U) ||
        !SensorI2C_Write(MPU6050_ADDRESS, MPU6050_PWR_MGMT_2, 0x00U) ||
        !SensorI2C_Write(MPU6050_ADDRESS, MPU6050_GYRO_CONFIG, 0x00U) ||
        !SensorI2C_Write(MPU6050_ADDRESS, MPU6050_ACCEL_CONFIG, 0x00U) ||
        !SensorI2C_Write(MPU6050_ADDRESS, MPU6050_CONFIG, 0x03U))
    {
        return 0U;
    }
    vTaskDelay(pdMS_TO_TICKS(100U));
    return 1U;
}

static int16_t DecodeAxis(const uint8_t *bytes)
{
    return (int16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
}

void MPU6050_Sleep(void)
{
    SensorI2C_Write(MPU6050_ADDRESS, MPU6050_PWR_MGMT_1, 0x41U); /* SLEEP */
    initialized = 0U;
    MPU6050_Sample.valid = 0U;
}

void MPU6050_Read(void)
{
    MPU6050_Sample_t sample = {0};
    uint8_t frame[14];
    uint8_t axis;

    if (!initialized)
    {
        initialized = MPU6050_Init();
    }
    if (initialized && SensorI2C_Read(MPU6050_ADDRESS, MPU6050_ACCEL_XOUT_H, frame, sizeof(frame)))
    {
        for (axis = 0U; axis < 3U; axis++)
        {
            sample.accel[axis] = DecodeAxis(&frame[2U * axis]);
            sample.gyro[axis] = DecodeAxis(&frame[8U + 2U * axis]);
        }
        sample.valid = 1U;
    }
    initialized = sample.valid;

    taskENTER_CRITICAL();
    MPU6050_Sample = sample;
    taskEXIT_CRITICAL();
}
