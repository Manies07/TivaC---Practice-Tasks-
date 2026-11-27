#include <stdint.h>
#include "tm4c123gh6pm.h"
void delay(void)
{
    NVIC_ST_CTRL_R = 0;
    NVIC_ST_RELOAD_R = 16000000 - 1;\
    NVIC_ST_CURRENT_R = 0;
    NVIC_ST_CTRL_R = 0x05;

    while ((NVIC_ST_CTRL_R & 0x10000) == 0);

    NVIC_ST_CTRL_R = 0;
}

int main(void)
{
    SYSCTL_RCGCGPIO_R |= 0x20;

    while (!(SYSCTL_PRGPIO_R & 0x20));

    GPIO_PORTF_DIR_R |= 0x08;
    GPIO_PORTF_DEN_R |= 0x08;

    while (1)
    {
        GPIO_PORTF_DATA_R |= 0x08;
        delay();

        GPIO_PORTF_DATA_R &= ~0x08;
        delay();
    }
}
