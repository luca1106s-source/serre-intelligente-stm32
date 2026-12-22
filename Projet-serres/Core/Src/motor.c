/**
 * @file    motor.c
 * @brief   Commande de la pompe et du ventilateur en PWM.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#include "main.h"
#include "motor.h"

extern TIM_HandleTypeDef htim1; /**< Timer 1 PWM de la pompe */
extern TIM_HandleTypeDef htim3; /**< Timer du ventilateur. */

/** @brief Vitesse de départ de la rampe en %. */
#define MOTOR_START_PERCENT 40U

/** @brief Temps entre deux pas de 1 % en ms. */
#define RAMP_STEP_MS 5U

static volatile uint32_t target_speed[MOTOR_COUNT] = {0}; /**< Vitesse demandée en %. */
static uint32_t current_speed[MOTOR_COUNT] = {0};         /**< Vitesse réelle en %. */

void motor_init(void) {

    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0U); // règle la puissance du PWM du timer 1 à 0%.
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);         // démarre le compteur du timer 1.

    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, 0U); // règle la puissance du PWM du timer 3 à 0%.
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);         // démarre le compteur du timer 3.
}

/** @brief  Écrit une vitesse en % dans le timer du moteur. */
static void motor_apply(motor_id id, uint32_t speed_percent) {

    TIM_HandleTypeDef *timer = (id == MOTOR_PUMP) ? &htim1 : &htim3;
    uint32_t channel = (id == MOTOR_PUMP) ? TIM_CHANNEL_1 : TIM_CHANNEL_3;
    uint32_t period = __HAL_TIM_GET_AUTORELOAD(timer) + 1U;

    __HAL_TIM_SET_COMPARE(timer, channel, (period * speed_percent) / MOTOR_SPEED_MAX);
}

void motor_set_speed(motor_id id, uint32_t speed_percent) {

    if (id >= MOTOR_COUNT) {

        return;
    }
    if (speed_percent > MOTOR_SPEED_MAX) {

        speed_percent = MOTOR_SPEED_MAX;
    }
    target_speed[id] = speed_percent;
}

void motor_tick(void) {

    static uint32_t elapsed_ms = 0;

    if (++elapsed_ms < RAMP_STEP_MS) {

        return;
    }
    elapsed_ms = 0;

    for (uint32_t i = 0; i < MOTOR_COUNT; i++) {

        uint32_t target = target_speed[i];

        if (current_speed[i] == target) {

            continue;
        }
        if (current_speed[i] > target) {

            current_speed[i] = target;

        } else if ((current_speed[i] < MOTOR_START_PERCENT) && (target > MOTOR_START_PERCENT)) {

            current_speed[i] = MOTOR_START_PERCENT;

        } else {

            current_speed[i]++;
        }
        motor_apply((motor_id)i, current_speed[i]);
    }
}
