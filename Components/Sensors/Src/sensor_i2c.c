#include "sensor_i2c.h"
#include "iic_hal.h"
#include <stddef.h>

static iic_bus_t bus = {
    .IIC_SDA_PORT = GPIOB, .IIC_SDA_PIN = GPIO_PIN_13,
    .IIC_SCL_PORT = GPIOB, .IIC_SCL_PIN = GPIO_PIN_14,
};

static uint8_t lock_bus(void)
{
    static uint8_t initialized;
    if (!IIC_SensorBusLock()) return 0U;
    if (!initialized) {
        IICInit(&bus);
        initialized = 1U;
    }
    return 1U;
}

uint8_t SensorI2C_GetLines(uint8_t *scl, uint8_t *sda)
{
    if (!scl || !sda || !lock_bus()) return 0U;
    uint32_t levels = GPIOB->IDR;
    *scl = (levels & bus.IIC_SCL_PIN) != 0U;
    *sda = (levels & bus.IIC_SDA_PIN) != 0U;
    IIC_SensorBusUnlock();
    return 1U;
}

static uint8_t send_byte(uint8_t value)
{
    IICSendByte(&bus, value);
    /* NACK 时 BSP 的 IICWaitAck 已经发送 STOP。 */
    return IICWaitAck(&bus) == SUCCESS;
}

/* tx 和 rx 可单独使用。寄存器读默认用重复 START，EM7028 要在两段之间发 STOP。 */
static uint8_t transfer(uint8_t address, const uint8_t *tx, uint8_t tx_len,
                        uint8_t *rx, uint8_t rx_len, uint8_t stop_before_read)
{
    if (!lock_bus()) return 0U;
    uint32_t pins = bus.IIC_SCL_PIN | bus.IIC_SDA_PIN;
    uint8_t ok = (GPIOB->IDR & pins) == pins;
    if (ok && tx_len) {
        IICStart(&bus);
        ok = send_byte(address << 1);
        for (unsigned i = 0; ok && i < tx_len; ++i) ok = send_byte(tx[i]);
        if (ok && stop_before_read) IICStop(&bus);
    }
    if (ok && rx_len) {
        IICStart(&bus);
        ok = send_byte((address << 1) | 1U);
        if (ok) {
            for (unsigned i = 0; i < rx_len; ++i) {
                rx[i] = IICReceiveByte(&bus);
                if (i + 1U < rx_len) IICSendAck(&bus);
            }
            IICSendNotAck(&bus);
        }
    }
    if (ok) IICStop(&bus);
    IIC_SensorBusUnlock();
    return ok;
}

uint8_t SensorI2C_WriteBytes(uint8_t address, const uint8_t *data, uint8_t length)
{
    return data && length && transfer(address, data, length, NULL, 0U, 0U);
}

uint8_t SensorI2C_ReadBytes(uint8_t address, uint8_t *data, uint8_t length)
{
    return data && length && transfer(address, NULL, 0U, data, length, 0U);
}

uint8_t SensorI2C_Write(uint8_t address, uint8_t reg, uint8_t value)
{
    const uint8_t bytes[] = {reg, value};
    return SensorI2C_WriteBytes(address, bytes, sizeof(bytes));
}

uint8_t SensorI2C_Read(uint8_t address, uint8_t reg, uint8_t *data, uint8_t length)
{
    return data && length && transfer(address, &reg, 1U, data, length, 0U);
}

uint8_t SensorI2C_ReadByteWithStop(uint8_t address, uint8_t reg, uint8_t *value)
{
    return value && transfer(address, &reg, 1U, value, 1U, 1U);
}
