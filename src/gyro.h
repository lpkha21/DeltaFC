#pragma once
#include <stdint.h>


typedef enum {
  GYRO_OK = 0,
  GYRO_ERR_SPI,
  GYRO_ERR_WHOAMI,
  GYRO_ERR_NO_DATA
} gyro_status_t;

typedef struct {
  int16_t temp;
  int16_t accel[3];   /* X, Y, Z; 2048 counts = 1 g (±16 g)      */
  int16_t gyro[3];    /* X, Y, Z; 16.4 counts = 1 dps (±2000 dps) */
} gyro_raw_t;

gyro_status_t gyro_init(void);
gyro_status_t gyro_read(gyro_raw_t *out);
