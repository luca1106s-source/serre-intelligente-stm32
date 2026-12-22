/**
 * @file    motor.h
 * @brief   Commande de la pompe et du ventilateur en PWM.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#ifndef INC_MOTOR_H_
#define INC_MOTOR_H_

#include <stdbool.h>
#include <stdint.h>

/** @brief Vitesse maximale d'un moteur en %. */
#define MOTOR_SPEED_MAX 100U

/** @brief Nom des moteurs de la serre. */
typedef enum {
    MOTOR_PUMP, /**< Pompe d'arrosage : PA8, TIM1 canal 1. */
    MOTOR_FAN,  /**< Ventilateur : PB0, TIM3 canal 3. */
    MOTOR_COUNT /**< Nombre de moteurs. */
} motor_id;

/** @brief Démarre la PWM des deux moteurs à 0%. */
void motor_init(void);

/**
 * @brief  Règle la vitesse d'un moteur.
 * @param[in] id             Moteur à commander.
 * @param[in] speed_percent  0% éteint, 100% allumé.
 */
void motor_set_speed(motor_id id, uint32_t speed_percent);

/**
 * @brief  Fait avancer la rampe de démarrage des moteurs.
 * @note   À appeler toutes les 1 ms, depuis SysTick_Handler().
 */
void motor_tick(void);

#endif /* INC_MOTOR_H_ */
