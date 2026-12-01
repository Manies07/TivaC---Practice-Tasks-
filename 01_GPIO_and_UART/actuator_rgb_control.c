
#include <stdint.h>
#include "tm4c123gh6pm.h"

// RGB LED pin masks
#define RED       0x02    // PF1
#define BLUE      0x04    // PF2
#define GREEN     0x08    // PF3
#define RGB       0x0E

// Motor driver pins
#define DIR1      0x02    // PB1
#define PWM_PIN   0x40    // PB6

void UART_Init(void);
void UART_SendChar(char data);
void UART_SendString(const char *str);
char UART_ReadChar(void);

void GPIO_Init(void);
void PWM_Init(void);

void LED_Control(uint32_t color);

void Motor_Forward(void);
void Motor_Backward(void);
void Motor_Stop(void);

int main(void)
{
    char command;

    GPIO_Init();
    UART_Init();
    PWM_Init();

    Motor_Stop();
    LED_Control(RED);

    UART_SendString("\r\nACTUATOR + RGB CONTROL READY\r\n");
    UART_SendString("F = EXTEND + GREEN LED\r\n");
    UART_SendString("B = RETRACT + BLUE LED\r\n");
    UART_SendString("S = STOP + RED LED\r\n");

    while(1)
    {
        command = UART_ReadChar();

        switch(command)
        {
            case 'F':
            case 'f':

                Motor_Forward();
                LED_Control(GREEN);

                UART_SendString("EXTEND - GREEN LED ON\r\n");
                break;

            case 'B':
            case 'b':

                Motor_Backward();
                LED_Control(BLUE);

                UART_SendString("RETRACT - BLUE LED ON\r\n");
                break;

            case 'S':
            case 's':

                Motor_Stop();
                LED_Control(RED);

                UART_SendString("STOP - RED LED ON\r\n");
                break;

            case '\r':
            case '\n':
                break;

            default:
                UART_SendString("INVALID COMMAND\r\n");
                break;
        }
    }
}

// UART INITIALIZATION
void UART_Init(void)
{
    SYSCTL_RCGCUART_R |= 0x01;
    SYSCTL_RCGCGPIO_R |= 0x01;

    while(!(SYSCTL_PRGPIO_R & 0x01));
    while(!(SYSCTL_PRUART_R & 0x01));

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
    while(UART0_FR_R & 0x20);

    UART0_DR_R = data;
}

void UART_SendString(const char *str)
{
    while(*str)
    {
        UART_SendChar(*str);
        str++;
    }
}

char UART_ReadChar(void)
{
    while(UART0_FR_R & 0x10);

    return (char)(UART0_DR_R & 0xFF);
}

// GPIO INITIALIZATION
void GPIO_Init(void)
{
    SYSCTL_RCGCGPIO_R |= 0x22;

    while(!(SYSCTL_PRGPIO_R & 0x22));

    // PB1 = DIR1
    GPIO_PORTB_DIR_R |= DIR1;
    GPIO_PORTB_DEN_R |= DIR1;
    GPIO_PORTB_DATA_R &= ~DIR1;

    // PB6 = PWM output, initially GPIO LOW
    GPIO_PORTB_DIR_R |= PWM_PIN;
    GPIO_PORTB_DEN_R |= PWM_PIN;
    GPIO_PORTB_DATA_R &= ~PWM_PIN;

    // Configure PF1, PF2, PF3 as RGB outputs
    GPIO_PORTF_DIR_R |= RGB;
    GPIO_PORTF_DEN_R |= RGB;

    GPIO_PORTF_DATA_R &= ~RGB;
}

// PWM INITIALIZATION
void PWM_Init(void)
{
    SYSCTL_RCGCPWM_R |= 0x01;

    while(!(SYSCTL_PRPWM_R & 0x01));

    PWM0_0_CTL_R = 0;

    // 1 kHz PWM at 16 MHz
    PWM0_0_LOAD_R = 15999;

    // 30% duty cycle
    PWM0_0_CMPA_R = 11199;

    // PWM output configuration
    PWM0_0_GENA_R = 0x0000008C;

    // Enable PWM generator
    PWM0_0_CTL_R = 0x01;

    // Keep PWM output disabled until commanded
    PWM0_ENABLE_R &= ~0x01;

    // Select M0PWM0 function for PB6
    GPIO_PORTB_PCTL_R =
        (GPIO_PORTB_PCTL_R & ~0x0F000000)
        | 0x04000000;
}

// RGB LED CONTROL
void LED_Control(uint32_t color)
{
    GPIO_PORTF_DATA_R =
        (GPIO_PORTF_DATA_R & ~RGB) | color;
}

// MOTOR FORWARD
void Motor_Forward(void)
{
    GPIO_PORTB_DATA_R |= DIR1;

    GPIO_PORTB_AFSEL_R |= PWM_PIN;

    PWM0_ENABLE_R |= 0x01;
}

// MOTOR BACKWARD
void Motor_Backward(void)
{
    GPIO_PORTB_DATA_R &= ~DIR1;

    GPIO_PORTB_AFSEL_R |= PWM_PIN;

    PWM0_ENABLE_R |= 0x01;
}

// MOTOR STOP
void Motor_Stop(void)
{
    PWM0_ENABLE_R &= ~0x01;

    GPIO_PORTB_AFSEL_R &= ~PWM_PIN;

    GPIO_PORTB_DATA_R &= ~PWM_PIN;
}
