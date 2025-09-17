#include "xil_printf.h"
#include "stdint.h"

#define DELAY_UNIT 81
#define BUTTONS (* (unsigned volatile *) 0x40000000)
#define ANODES (* (unsigned volatile *) 0x40020008)
#define SEG (* (unsigned volatile *) 0x40020000)
#define LEDS (* (unsigned volatile *) 0x40005000)
#define JXADC_CH6 (*(uint16_t volatile *)0x44a20258)
#define JXADC_CH14 (*(uint16_t volatile *)0x44a20278)
#define BTN (*(volatile unsigned *)0x40030000) // GPIO-3 4-bit

void delay_ms(unsigned t)
{
    unsigned cntr1, cntr2;
    while (t--)
    {
        for (cntr1 = 0; cntr1 < 100; cntr1++)
        {
            for (cntr2 = 0; cntr2 < DELAY_UNIT; cntr2++) {}
        }
    }
}

_Bool up_button_press()
{
    static unsigned char prevState = 0;
    unsigned char currentState = BTN & 0x1;

    if (currentState && !prevState) {
        prevState = currentState;
        return 1;
    } else {
        prevState = currentState;
        return 0;
    }
}

_Bool mid_button_press()
{
    static unsigned char prevState = 0;
    unsigned char currentState = BTN & 0x2;

    if (currentState && !prevState) {
        prevState = currentState;
        return 1;
    } else {
        prevState = currentState;
        return 0;
    }
}

int measure_voltage_swing_coil0()
{
    int samples = 1000;
    uint16_t min_val = 0xFFFF;
    uint16_t max_val = 0x0000;

    for (int i = 0; i < samples; i++)
    {
        uint16_t reading = (JXADC_CH6 >> 4);  // 12-bit ADC value (0-4095)
        if (reading > max_val) max_val = reading;
        if (reading < min_val) min_val = reading;
    }

    // Convert ADC delta to mV (Vref = 3300 mV)
    return ((max_val - min_val) * 3300) / 4095;
}


int measure_voltage_swing_coil1()
{
    int samples = 1000;
    uint16_t min_val = 0xFFFF;
    uint16_t max_val = 0x0000;

    for (int i = 0; i < samples; i++)
    {
        uint16_t reading = (JXADC_CH14 >> 4);  // 12-bit value
        if (reading > max_val) max_val = reading;
        if (reading < min_val) min_val = reading;
    }

    return ((max_val - min_val) * 3300) / 4095;
}

void display_location(unsigned left_ctr, unsigned mid_ctr, unsigned right_ctr, unsigned pos)
{
    unsigned data[4];
    unsigned pos_lut[4] = { 0x00, 0b11000111, 0b11000110, 0b10101111 };
    static const uint8_t sevenSegLUT[18] = {
        0b11000000, 0b11111001, 0b10100100, 0b10110000,
        0b10011001, 0b10010010, 0b10000010, 0b11111000,
        0b10000000, 0b10010000, 0b10001000, 0b10000011,
        0b11000110, 0b10100001, 0b10000110, 0b10001110
    };

    data[0] = pos;
    data[1] = right_ctr;
    data[2] = mid_ctr;
    data[3] = left_ctr;

    static uint8_t state = 0;
    ANODES = ~(1 << state);

    switch(state)
    {
    case 0:
        SEG = sevenSegLUT[data[1]];
        break;
    case 1:
        SEG = sevenSegLUT[data[2]];
        break;
    case 2:
        SEG = sevenSegLUT[data[3]];
        break;
    case 3:
        SEG = pos_lut[data[0]];
        break;
    }

    state = (state + 1) % 4;
}

int main()
{
    uint8_t left_ctr = 0, mid_ctr = 0, right_ctr = 0, pos = 0;
    print("Start here! \n");

    while (1)
    {
        delay_ms(1);
        // Temporarily flip channel reads to test hardware:
        uint16_t coil0_vpp = (((JXADC_CH6 >> 4)*240)/1000); // for Coil 0 RIGHT
        uint16_t coil1_vpp = (((JXADC_CH14 >> 4)*240)/1000); // for Coil 1 LEFT

        //xil_printf("Raw ADC Left = %u\n", reading);

        xil_printf("Coil Left Vpp = %d mV\n    ", coil0_vpp);
        xil_printf("Coil Right Vpp = %d mV\n", coil1_vpp);
        //xil_printf("Coil left Vpp = %d mV\n", coil0_vpp);

        if (mid_button_press())
        {
            left_ctr = 0;
            mid_ctr = 0;
            right_ctr = 0;
            pos = 0;
        }

        // Inverted LED logic: lower voltage => more LEDs ON
        if (coil0_vpp <  860 || coil1_vpp <= 840)
            LEDS = 0xFFFF;
        else if (coil0_vpp <= 870 || coil1_vpp <= 847)
            LEDS = 0x3FFF;
        else if (coil0_vpp <= 880 || coil1_vpp <= 854)
            LEDS = 0x07FF;
        else if (coil0_vpp <= 890 || coil1_vpp <= 861)
            LEDS = 0x007F;
        else if (coil0_vpp <= 900 || coil1_vpp <= 868)
            LEDS = 0x000F;
        else if (coil0_vpp <= 910 || coil1_vpp <= 875)
            LEDS = 0x0007;
        else if (coil0_vpp <= 920 || coil1_vpp <= 882)
            LEDS = 0x0003;
        else
            LEDS = 0x0000;

        display_location(left_ctr, mid_ctr, right_ctr, pos);

        if (up_button_press())
        {
            if (coil0_vpp <= 855)// && coil1_vpp >= 900)
            {
                ++left_ctr;
                pos = 1;
            }

            else if (coil0_vpp <= 895  && coil1_vpp <= 855 )
            {
                ++mid_ctr;
                pos = 2;
            }
            else if (coil0_vpp <= 940 && coil1_vpp <= 835)
            {
                ++right_ctr;
                pos = 3;
            }
        }

        delay_ms(1);
    }
}
