/**********************************************************
 * 
 *  uart.h
 * 
 * 
 *  DESCRIPTION:
 *      UART driver interface
 *
 */

#include "generic.h"

void uart_init(void);
void uart_send(char c);
void uart_send_uint32(uint32_t n);
uint8_t uart_recv(void);
boolean uart_is_rx_ready(void);
void uart_send_string(char *str);
boolean uart_is_init(void);

#ifdef EMBEDDED_BUILD
void uart_putc(void *p, char c);
#endif