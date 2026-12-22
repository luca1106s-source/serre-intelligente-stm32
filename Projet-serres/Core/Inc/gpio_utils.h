/**
 * @file    gpio_utils.h
 * @brief   Fonction utilitaire, sert à écrire plus simplement sur une broche GPIO.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#ifndef INC_GPIO_UTILS_H_
#define INC_GPIO_UTILS_H_

#include <stdbool.h>

#include "main.h"

/**
 * @brief  Met une broche GPIO à l'état haut ou bas.
 *
 * Raccourci de HAL_GPIO_WritePin() qui prend un booléen en paramètre.
 *
 * @param[in] port   Port de la broche.
 * @param[in] pin    Numéro de la broche.
 * @param[in] state  true = état haut, false = état bas.
 */
static inline void gpio_write(GPIO_TypeDef *port, uint16_t pin, bool state) {
    HAL_GPIO_WritePin(port, pin, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

#endif /* INC_GPIO_UTILS_H_ */
