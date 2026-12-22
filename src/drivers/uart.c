#include "uart.h"
#include "platform.h"
#include "stm32h7xx.h"
#include "systime.h"

#define UART1_KERNEL_HZ 100000000U
#define UART1_IRQ_PRIO  5U
#define UART1_RX_SIZE   128U


static FAST_DATA_ZERO_INIT volatile uint8_t  rx_buf[UART1_RX_SIZE];
static FAST_DATA_ZERO_INIT volatile uint32_t rx_head;   /* written only by the ISR  */
static FAST_DATA_ZERO_INIT volatile uint32_t rx_tail;   /* written only by the task */

FAST_DATA_ZERO_INIT volatile uint32_t uart1_errors;
FAST_DATA_ZERO_INIT volatile uint32_t uart1_dropped;
FAST_DATA_ZERO_INIT volatile uint32_t uart1_isr_max_cycles;


void uart1_init(void)
{
  RCC->AHB4ENR |= RCC_AHB4ENR_GPIOBEN;
  RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
  (void)RCC->APB2ENR;

  GPIOB->MODER = (GPIOB->MODER & ~(GPIO_MODER_MODE6 | GPIO_MODER_MODE7))
                | (GPIO_MODER_MODE6_1 | GPIO_MODER_MODE7_1);
  
  GPIOB->AFR[0] = (GPIOB->AFR[0] & ~(GPIO_AFRL_AFSEL6 | GPIO_AFRL_AFSEL7))
                | (7U << GPIO_AFRL_AFSEL6_Pos) | (7U << GPIO_AFRL_AFSEL7_Pos);

  GPIOB->PUPDR  = (GPIOB->PUPDR & ~GPIO_PUPDR_PUPD7) | GPIO_PUPDR_PUPD7_0; 
  USART1->CR1 = 0;                                                  /* UE = 0 while configuring */
  USART1->BRR = (UART1_KERNEL_HZ + UART1_BAUD / 2U) / UART1_BAUD;   /* = 238 */
  USART1->CR1 = USART_CR1_UE;
  USART1->CR1 |= USART_CR1_RE | USART_CR1_TE | USART_CR1_RXNEIE_RXFNEIE;

  /* 4. Clear anything latched, then enable the interrupt */
  USART1->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
  NVIC_SetPriority(USART1_IRQn, UART1_IRQ_PRIO);
  NVIC_EnableIRQ(USART1_IRQn);
}

void USART1_IRQHandler(void)
{
  const uint32_t t0  = cycles();
  const uint32_t isr = USART1->ISR;

  if (isr & USART_ISR_RXNE_RXFNE) {
    const uint8_t  b    = (uint8_t)USART1->RDR;
    const uint32_t next = (rx_head + 1U) & (UART1_RX_SIZE - 1U);
    if (next != rx_tail) {
      rx_buf[rx_head] = b;
      rx_head = next;
    } else {
      uart1_dropped++;
    }
  }
  
  if (isr & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE | USART_ISR_PE)) {
    USART1->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
    uart1_errors++;
  }
  
  const uint32_t dt = cycles() - t0;
  if (dt > uart1_isr_max_cycles) {
    uart1_isr_max_cycles = dt;
  }

}

bool uart1_read(uint8_t *b)
{
  const uint32_t tail = rx_tail;
  if (tail == rx_head) return false;                        
  *b = rx_buf[tail];                                        
  rx_tail = (tail + 1U) & (UART1_RX_SIZE - 1U);             
  return true;
}
