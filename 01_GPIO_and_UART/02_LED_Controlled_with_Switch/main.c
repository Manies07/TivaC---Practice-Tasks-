#include <stdint.h>
#include "tm4c123gh6pm.h"

int main(void)
{
    // Enable Port F clock
    SYSCTL_RCGCGPIO_R |= 0x20;

    // Wait until Port F is ready
    while (!(SYSCTL_PRGPIO_R & 0x20));

    // PF1 as output (Red LED)
    GPIO_PORTF_DIR_R |= 0x02;

    // PF4 as input (SW1)
    GPIO_PORTF_DIR_R &= ~0x10;

    // Enable pull-up resistor for PF4
    GPIO_PORTF_PUR_R |= 0x10;

    // Enable digital function for PF1 and PF4
    GPIO_PORTF_DEN_R |= 0x12;

    while (1)
    {
        if ((GPIO_PORTF_DATA_R & 0x10) == 0)
        {
            // Button pressed
            GPIO_PORTF_DATA_R |= 0x02;
        }
        else
        {
            // Button released
            GPIO_PORTF_DATA_R &= ~0x02;
        }
    }
}


