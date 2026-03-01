#include "log_uart.h"

void log_uart_init(uint32_t baudrate)
{
    rcu_periph_clock_enable(LOG_UART_GPIO_RCU);
    rcu_periph_clock_enable(LOG_UART_RCU);

    gpio_mode_set(LOG_UART_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_PULLUP, LOG_UART_TX_PIN | LOG_UART_RX_PIN);
    gpio_output_options_set(LOG_UART_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, LOG_UART_TX_PIN | LOG_UART_RX_PIN);
    gpio_af_set(LOG_UART_GPIO_PORT, LOG_UART_GPIO_AF, LOG_UART_TX_PIN);
    gpio_af_set(LOG_UART_GPIO_PORT, LOG_UART_GPIO_AF, LOG_UART_RX_PIN);

    usart_deinit(LOG_UART_PERIPH);
    usart_baudrate_set(LOG_UART_PERIPH, baudrate);
    usart_word_length_set(LOG_UART_PERIPH, USART_WL_8BIT);
    usart_stop_bit_set(LOG_UART_PERIPH, USART_STB_1BIT);
    usart_parity_config(LOG_UART_PERIPH, USART_PM_NONE);
    usart_transmit_config(LOG_UART_PERIPH, USART_TRANSMIT_ENABLE);
    usart_receive_config(LOG_UART_PERIPH, USART_RECEIVE_ENABLE);
    usart_enable(LOG_UART_PERIPH);
}

void log_uart_write_char(char ch)
{
    uint32_t timeout = 0x1FFFFU;

    while((RESET == usart_flag_get(LOG_UART_PERIPH, USART_FLAG_TBE)) && (timeout > 0U)) {
        timeout--;
    }
    if(0U == timeout) {
        return;
    }
    usart_data_transmit(LOG_UART_PERIPH, (uint16_t)(uint8_t)ch);
}

void log_uart_write_str(const char *str)
{
    if(NULL == str) {
        return;
    }

    while(*str != '\0') {
        if(*str == '\n') {
            log_uart_write_char('\r');
        }
        log_uart_write_char(*str);
        str++;
    }
}

void log_uart_write_u32(uint32_t value)
{
    char buf[11];
    uint32_t idx = 0U;

    if(0U == value) {
        log_uart_write_char('0');
        return;
    }

    while((value > 0U) && (idx < (uint32_t)(sizeof(buf) - 1U))) {
        buf[idx++] = (char)('0' + (value % 10U));
        value /= 10U;
    }

    while(idx > 0U) {
        idx--;
        log_uart_write_char(buf[idx]);
    }
}

void log_uart_write_line(const char *str)
{
    log_uart_write_str(str);
    log_uart_write_str("\r\n");
}
