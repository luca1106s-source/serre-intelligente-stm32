/**
 * @file    led.h
 * @brief   Commande de l'éclairage de la serre en PWM.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#ifndef INC_LED_H_
#define INC_LED_H_

#include <stdbool.h>
#include <stdint.h>

/** @brief Luminosité maximale de la LED en %. */
#define LED_BRIGHTNESS_MAX 100U

/**
 * @brief  Démarre la PWM de la LED à 0%.
 *
 * À appeler une fois au démarrage.
 */
void led_init(void);

/**
 * @brief  Règle la luminosité de la LED.
 *
 * @param[in] brightness_percent  0% LED éteinte, 100% LED allumé
 */
void led_set_brightness(uint32_t brightness_percent);

#endif /* INC_LED_H_ */