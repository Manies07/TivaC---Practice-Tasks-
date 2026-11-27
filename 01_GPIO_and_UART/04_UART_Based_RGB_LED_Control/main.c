#include <stdint.h>
#include "tm4c123gh6pm.h"

// RGB LED pin masks
#define RED     0x02    // PF1
#define BLUE    0x04    // PF2
#define GREEN   0x08    // PF3
#define RGB     0x0E

void UART_Init(void)
{
    SYSCTL_RCGCUART_R |= 0x01;
    SYSCTL_RCGCGPIO_R |= 0x01;

    while (!(SYSCTL_PRGPIO_R & 0x01));
    while (!(SYSCTL_PRUART_R & 0x01));

    UART0_CTL_R = 0;

    // 9600 baud at 16 MHz
    UART0_IBRD_R = 104;
    UART0_FBRD_R = 11;

    UART0_LCRH_R = 0x60;
    UART0_CC_R = 0x00;

    GPIO_PORTA_AFSEL_R |= 0x03;
    GPIO_PORTA_PCTL_R &= ~0xFF;
    GPIO_PORTA_PCTL_R |= 0x11;
    GPIO_PORTA_DEN_R |= 0x03;
    GPIO_PORTA_AMSEL_R &= ~0x03;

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

void SysTick_Delay(void)
{
    NVIC_ST_CTRL_R = 0;
    NVIC_ST_RELOAD_R = 8000000 - 1;
    NVIC_ST_CURRENT_R = 0;
    NVIC_ST_CTRL_R = 0x05;

    while ((NVIC_ST_CTRL_R & 0x10000) == 0);

    NVIC_ST_CTRL_R = 0;
}

int main(void)
{
    char command;
    uint32_t activeLED = 0;
    uint8_t ledState = 0;

    // Enable GPIO Port F clock
    SYSCTL_RCGCGPIO_R |= 0x20;

    while (!(SYSCTL_PRGPIO_R & 0x20));

    // Configure PF1, PF2 and PF3 as outputs
    GPIO_PORTF_DIR_R |= RGB;
    GPIO_PORTF_DEN_R |= RGB;

    // Initially turn OFF all LEDs
    GPIO_PORTF_DATA_R &= ~RGB;

    // Initialize UART
    UART_Init();

    UART_SendString("RGB CONTROL READY\r\n");
    UART_SendString("F = Green, B = Blue, s = Red\r\n");

    while (1)
    {
        // Check whether UART has received data
        if (!(UART0_FR_R & 0x10))
        {
            command = (char)(UART0_DR_R & 0xFF);

            switch (command)
            {
                case 'F':
                    activeLED = GREEN;
                    ledState = 0;
                    UART_SendString("F received - GREEN\r\n");
                    break;

                case 'B':
                    activeLED = BLUE;
                    ledState = 0;
                    UART_SendString("B received - BLUE\r\n");
                    break;

                case 's':
                    activeLED = RED;
                    ledState = 0;
                    UART_SendString("s received - RED\r\n");
                    break;

                case '\r':
                case '\n':
                    break;

                default:
                    UART_SendString("Invalid Command\r\n");
                    break;
            }
        }

        // Blink the selected LED
        if (activeLED != 0)
        {
            if (ledState == 0)
            {
                GPIO_PORTF_DATA_R =
                    (GPIO_PORTF_DATA_R & ~RGB) | activeLED;

                ledState = 1;
            }
            else
            {
                GPIO_PORTF_DATA_R &= ~RGB;
                ledState = 0;
            }

            SysTick_Delay();
        }
    }
}
