#ifndef LOG_UART_H
#define LOG_UART_H

#include "gd32f4xx.h"
#include <stdint.h>

/* Default debug UART: USART0 PA9(TX)/PA10(RX), 115200-8N1. */
#ifndef LOG_UART_PERIPH
#define LOG_UART_PERIPH USART0
#endif

#ifndef LOG_UART_RCU
#define LOG_UART_RCU RCU_USART0
#endif

#ifndef LOG_UART_GPIO_PORT
#define LOG_UART_GPIO_PORT GPIOA
#endif

#ifndef LOG_UART_GPIO_RCU
#define LOG_UART_GPIO_RCU RCU_GPIOA
#endif

#ifndef LOG_UART_TX_PIN
#define LOG_UART_TX_PIN GPIO_PIN_9
#endif

#ifndef LOG_UART_RX_PIN
#define LOG_UART_RX_PIN GPIO_PIN_10
#endif

#ifndef LOG_UART_GPIO_AF
#define LOG_UART_GPIO_AF GPIO_AF_7
#endif

void log_uart_init(uint32_t baudrate);
void log_uart_write_char(char ch);
void log_uart_write_str(const char *str);
void log_uart_write_u32(uint32_t value);
void log_uart_write_line(const char *str);

#endif /* LOG_UART_H */
