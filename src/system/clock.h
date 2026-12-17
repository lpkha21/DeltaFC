#ifndef CLOCK_H
#define CLOCK_H

typedef enum {
  CLOCK_SOURCE_HSE = 0, /* 8 MHz crystal X2 started, PLL runs from it */
  CLOCK_SOURCE_HSI = 1  /* HSE did not start, PLL runs from HSI 64 MHz */
} clock_source_t;

/* Raise the core to 400 MHz (VOS1) from PLL1.
 * Call once, after SystemInit (i.e. at the top of main). */
clock_source_t clock_init(void);

#endif /* CLOCK_H */
