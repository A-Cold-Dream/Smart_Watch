#ifndef WATCH_SENSOR_I2C_H
#define WATCH_SENSOR_I2C_H

#include <stdint.h>

/* 地址统一用 7 位。每笔事务独立加锁，成功返回 1。 */
uint8_t SensorI2C_GetLines(uint8_t *scl, uint8_t *sda);
uint8_t SensorI2C_Write(uint8_t address, uint8_t reg, uint8_t value);
uint8_t SensorI2C_Read(uint8_t address, uint8_t reg, uint8_t *data, uint8_t length);
uint8_t SensorI2C_ReadByteWithStop(uint8_t address, uint8_t reg, uint8_t *value);
uint8_t SensorI2C_WriteBytes(uint8_t address, const uint8_t *data, uint8_t length);
uint8_t SensorI2C_ReadBytes(uint8_t address, uint8_t *data, uint8_t length);

#endif
