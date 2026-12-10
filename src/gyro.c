#include "gyro.h"
#include "spi.h"
#include "systime.h"
#include "stm32h7xx.h"
#define ICM_WHO_AM_I 0x47

#define ICM_REG_DEVICE_CONFIG  0x11U
#define ICM_REG_TEMP_DATA1     0x1DU
#define ICM_REG_PWR_MGMT0      0x4EU
#define ICM_REG_GYRO_CONFIG0   0x4FU
#define ICM_REG_ACCEL_CONFIG0  0x50U
#define ICM_REG_WHO_AM_I       0x75U

#define ICM_READ               0x80U
#define ICM_WHO_AM_I_VALUE     0x47U
#define ICM_MAX_READ           15U
#define ICM_NO_DATA            (-32768)

static inline void cs_low(void)  { GPIOB->BSRR = GPIO_BSRR_BR14; }
static inline void cs_high(void) { GPIOB->BSRR = GPIO_BSRR_BS14; }

static spi_status_t icm_write(uint8_t reg, uint8_t value)
{
  uint8_t tx[2] = { reg, value };
  uint8_t rx[2];
  cs_low();
  spi_status_t s = spi2_transfer(tx, rx, 2);
  cs_high();
  return s;
}

static spi_status_t icm_read(uint8_t reg, uint8_t *buf, uint8_t len)
{
  if (len == 0U || len > ICM_MAX_READ) return SPI_ERR_PARAM;

  uint8_t tx[ICM_MAX_READ + 1] = { (uint8_t)(reg | ICM_READ) };  /* rest = 0 */
  uint8_t rx[ICM_MAX_READ + 1];
  cs_low();
  spi_status_t s = spi2_transfer(tx, rx, (uint16_t)(len + 1U));
  cs_high();
  for (uint8_t i = 0; i < len; i++) buf[i] = rx[i + 1U];   /* skip address byte */
  return s;
}

gyro_status_t gyro_init(void)
{
  uint8_t id;
  spi2_init();

  if (icm_read(ICM_REG_WHO_AM_I, &id, 1) != SPI_OK) return GYRO_ERR_SPI;
  if (id != ICM_WHO_AM_I_VALUE)                     return GYRO_ERR_WHOAMI;

  if (icm_write(ICM_REG_DEVICE_CONFIG, 0x01) != SPI_OK) return GYRO_ERR_SPI; /* soft reset */
  delay_ms(2);                                                    /* DS: wait 1 ms */

  if (icm_write(ICM_REG_GYRO_CONFIG0,  0x06) != SPI_OK) return GYRO_ERR_SPI; /* ±2000 dps, 1 kHz */
  if (icm_write(ICM_REG_ACCEL_CONFIG0, 0x06) != SPI_OK) return GYRO_ERR_SPI; /* ±16 g, 1 kHz */
  if (icm_write(ICM_REG_PWR_MGMT0,     0x0F) != SPI_OK) return GYRO_ERR_SPI; /* gyro+accel LN: LAST */
  delay_ms(50);                                     /* gyro start-up 30 ms (Table 1) */

  return GYRO_OK;
}


gyro_status_t gyro_read(gyro_raw_t *out)
{
  uint8_t b[14];
  if (icm_read(ICM_REG_TEMP_DATA1, b, 14) != SPI_OK) return GYRO_ERR_SPI;

  out->temp = (int16_t)((b[0] << 8) | b[1]);
  for (int i = 0; i < 3; i++) {
    out->accel[i] = (int16_t)((b[2 + 2 * i] << 8) | b[3 + 2 * i]);
    out->gyro[i]  = (int16_t)((b[8 + 2 * i] << 8) | b[9 + 2 * i]);
  }
  if (out->gyro[0] == ICM_NO_DATA) return GYRO_ERR_NO_DATA;
  return GYRO_OK;
}
