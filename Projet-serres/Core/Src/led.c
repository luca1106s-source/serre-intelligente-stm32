/**
 * @file    led.c
 * @brief   Commande de l'éclairage de la serre en PWM.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */
#include "main.h"
#include "led.h"

/** @brief Timer 3 PWM de la LED */
extern TIM_HandleTypeDef htim3;

void led_init(void) {

    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0U); // règle la puissance du PWM du timer 3 à 0%.
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);         // démarre le compteur du timer 3.
}

void led_set_brightness(uint32_t brightness_percent) {

    if (brightness_percent > LED_BRIGHTNESS_MAX) {

        brightness_percent = LED_BRIGHTNESS_MAX;
    }

    uint32_t period = __HAL_TIM_GET_AUTORELOAD(&htim3) + 1U; // règle la période de comptage du timer 3, à 1000.

    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1,
                          (period * brightness_percent) /
                              LED_BRIGHTNESS_MAX); // règle la puissance du PWM du timer 3 à x% en fonction de ce qui est demandé dans greenhouse.c.
}
