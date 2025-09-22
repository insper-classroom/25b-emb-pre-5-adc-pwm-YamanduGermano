/**
 * Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/timer.h"
#include "hardware/adc.h"

const int PIN_LED_B = 4;
const int SLIDER_PIN = 28;

volatile int slider_flag = 0;
volatile int blink_flag = 0;

const float conversion_factor = 3.3f / (1 << 12);

/**
 * 0..1.0V: Desligado
 * 1..2.0V: 150 ms
 * 2..3.3V: 400 ms
 */


bool timer_adc_callback(repeating_timer_t *rt) {
    slider_flag = 1;
    return true; // keep repeating
}


bool timer_led_callback(repeating_timer_t *rt) {
    blink_flag = 1;
    return true; // keep repeating
}



int main(){
    stdio_init_all();
    
    // GPIO
    gpio_init(PIN_LED_B);
    gpio_set_dir(PIN_LED_B, GPIO_OUT);
    
    gpio_init(SLIDER_PIN);
    gpio_set_dir(SLIDER_PIN, GPIO_IN);

    // ADC
    adc_init();
    adc_gpio_init(SLIDER_PIN);

    // Timers
    repeating_timer_t timer_adc;
    repeating_timer_t timer_led;

    add_repeating_timer_ms(10, timer_adc_callback ,NULL, &timer_adc);
    
    int delay = 0;
    int led_flag = 0;
    int led_state = 0;
    while (1){
        if (led_flag){
            led_flag = 0;
            cancel_repeating_timer(&timer_led);
            if (delay>0){
                add_repeating_timer_ms(delay, timer_led_callback ,NULL, &timer_led);
            } else gpio_put(PIN_LED_B,0);
        }

        if (slider_flag){
            slider_flag = 0;
            adc_select_input(2); // Select ADC input 2 (GPIO28)
            float value = adc_read() * conversion_factor;
            // printf("tension: %f\n",value);

            int delay_antigo = delay;
            if (value<=1 && delay != 0){
                // printf("state 0\n");
                delay = 0;
                
            } else if (1 < value && value<=2 && delay != 300){
                // printf("state 1\n");
                delay = 300;
                
            } else if (value>2 && delay != 500){
                // printf("state 2\n");
                delay = 500;
                
            }

            if (delay_antigo!=delay) led_flag = 1;
        }

        if (blink_flag){
            // printf("blink\n");
            blink_flag = 0;
            led_state = !led_state;
            gpio_put(PIN_LED_B,led_state);
        }
    }
}
