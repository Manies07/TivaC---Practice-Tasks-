
#include <stdint.h>
#include "tm4c123gh6pm.h"

// Clock frequency
#define SYSTEM_CLOCK 16000000UL

// RGB LED masks
#define RED     0x02
#define BLUE    0x04
#define GREEN   0x08
#define RGB     0x0E

// Motor control pins
#define DIR1     0x02       // PB1
#define PWM_PIN  0x40       // PB6

void Clock_Init(void)
{
    // Use internal precision oscillator (PIOSC), 16 MHz
    SYSCTL_RCC2_R |= 0x80000000;
    SYSCTL_RCC2_R &= ~0x00000070;
    SYSCTL_RCC_R &= ~0x000007C0;
    SYSCTL_RCC2_R &= ~0x00000800;
}

void UART_Init(void)
{
    SYSCTL_RCGCUART_R |= 0x01;
    SYSCTL_RCGCGPIO_R |= 0x01;

    while ((SYSCTL_PRGPIO_R & 0x01) == 0) {}

    UART0_CTL_R &= ~0x01;

    UART0_IBRD_R = 104;
    UART0_FBRD_R = 11;
    UART0_LCRH_R = 0x70;
    UART0_CTL_R = 0x301;

    GPIO_PORTA_AFSEL_R |= 0x03;
    GPIO_PORTA_PCTL_R =
        (GPIO_PORTA_PCTL_R & ~0x000000FF) | 0x00000011;
    GPIO_PORTA_DEN_R |= 0x03;
}

void UART_SendChar(char c)
{
    while ((UART0_FR_R & 0x20) != 0) {}
    UART0_DR_R = c;
}

void UART_SendString(char *str)
{
    while (*str)
    {
        UART_SendChar(*str++);
    }
}

char UART_ReadChar(void)
{
    while ((UART0_FR_R & 0x10) != 0) {}
    return (char)(UART0_DR_R & 0xFF);
}

void GPIO_Init(void)
{
    SYSCTL_RCGCGPIO_R |= 0x22;  // Port B and Port F

    while ((SYSCTL_PRGPIO_R & 0x22) != 0x22) {}

    // PB1 and PB6
    GPIO_PORTB_DIR_R |= DIR1 | PWM_PIN;
    GPIO_PORTB_DEN_R |= DIR1 | PWM_PIN;
    GPIO_PORTB_AFSEL_R &= ~PWM_PIN;
    GPIO_PORTB_DATA_R &= ~(DIR1 | PWM_PIN);

    // RGB LED
    GPIO_PORTF_DIR_R |= RGB;
    GPIO_PORTF_DEN_R |= RGB;
    GPIO_PORTF_DATA_R &= ~RGB;
}

void PWM_Init(void)
{
    SYSCTL_RCGCPWM_R |= 0x01;
    SYSCTL_RCGCGPIO_R |= 0x02;

    while ((SYSCTL_PRPWM_R & 0x01) == 0) {}

    // PWM clock = system clock = 16 MHz
    SYSCTL_RCC_R &= ~0x00100000;

    // Disable PWM generator 0
    PWM0_0_CTL_R = 0x00;

    // 1 kHz PWM
    PWM0_0_LOAD_R = 15999;

    // 30% duty cycle
    PWM0_0_CMPA_R = 11199;

    // Configure PWM output
    PWM0_0_GENA_R = 0x0000008C;

    PWM0_0_CTL_R = 0x01;

    // PB6 -> M0PWM0
    GPIO_PORTB_AFSEL_R |= PWM_PIN;
    GPIO_PORTB_PCTL_R =
        (GPIO_PORTB_PCTL_R & ~0x0F000000) | 0x04000000;
    GPIO_PORTB_DEN_R |= PWM_PIN;

    // Keep PWM output disabled initially
    PWM0_ENABLE_R &= ~0x01;
}

void Motor_Forward(void)
{
    GPIO_PORTB_DATA_R |= DIR1;
    PWM0_ENABLE_R |= 0x01;

    GPIO_PORTF_DATA_R = GREEN;
    UART_SendString("\r\nFORWARD - GREEN LED ON\r\n");
}

void Motor_Backward(void)
{
    GPIO_PORTB_DATA_R &= ~DIR1;
    PWM0_ENABLE_R |= 0x01;

    GPIO_PORTF_DATA_R = BLUE;
    UART_SendString("\r\nBACKWARD - BLUE LED ON\r\n");
}

void Motor_Stop(void)
{
    PWM0_ENABLE_R &= ~0x01;
    GPIO_PORTB_DATA_R &= ~DIR1;

    GPIO_PORTF_DATA_R = RED;
    UART_SendString("\r\nSTOP - RED LED ON\r\n");
}

int main(void)
{
    char command;

    Clock_Init();
    GPIO_Init();
    UART_Init();
    PWM_Init();

    Motor_Stop();

    UART_SendString("\r\nTIVA C LINEAR ACTUATOR CONTROL\r\n");
    UART_SendString("F - Forward\r\n");
    UART_SendString("B - Backward\r\n");
    UART_SendString("S - Stop\r\n");

    while (1)
    {
        command = UART_ReadChar();

        switch (command)
        {
            case 'F':
            case 'f':
                Motor_Forward();
                break;

            case 'B':
            case 'b':
                Motor_Backward();
                break;

            case 'S':
            case 's':
                Motor_Stop();
                break;

            default:
                break;
        }
    }
}
