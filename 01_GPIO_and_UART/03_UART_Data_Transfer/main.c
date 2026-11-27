#include <stdint.h>
#include "tm4c123gh6pm.h"

void UART_Init(void)
{
    // Enable UART0 and GPIO Port A clocks
    SYSCTL_RCGCUART_R |= 0x01;
    SYSCTL_RCGCGPIO_R |= 0x01;

    while (!(SYSCTL_PRGPIO_R & 0x01));
    while (!(SYSCTL_PRUART_R & 0x01));

    // Disable UART during configuration
    UART0_CTL_R = 0;

    // Baud rate: 9600 at 16 MHz
    UART0_IBRD_R = 104;
    UART0_FBRD_R = 11;

    // 8-bit data, no parity, 1 stop bit
    UART0_LCRH_R = 0x60;

    // System clock
    UART0_CC_R = 0x00;

    // Configure PA0 and PA1 for UART
    GPIO_PORTA_AFSEL_R |= 0x03;
    GPIO_PORTA_PCTL_R &= ~0xFF;
    GPIO_PORTA_PCTL_R |= 0x11;
    GPIO_PORTA_DEN_R |= 0x03;
    GPIO_PORTA_AMSEL_R &= ~0x03;

    // Enable UART, TX and RX
    UART0_CTL_R = 0x301;
}

void UART_SendChar(char data)
{
    while (UART0_FR_R & 0x20);

    UART0_DR_R = data;
}

void UART_SendString(const char *str)
{
    while (*str)
    {
        UART_SendChar(*str);
        str++;
    }
}

void SysTick_Init(void)
{
    NVIC_ST_CTRL_R = 0;
    NVIC_ST_RELOAD_R = 16000000 - 1;
    NVIC_ST_CURRENT_R = 0;
    NVIC_ST_CTRL_R = 0x05;
}

void SysTick_Delay(void)
{
    NVIC_ST_CURRENT_R = 0;
    NVIC_ST_CTRL_R = 0x05;

    while ((NVIC_ST_CTRL_R & 0x10000) == 0);

    NVIC_ST_CTRL_R = 0;
}

int main(void)
{
    UART_Init();
    SysTick_Init();

    UART_SendString("UART READY\r\n");

    while (1)
    {
        UART_SendString("Hello\r\n");

        SysTick_Delay();
    }
}
