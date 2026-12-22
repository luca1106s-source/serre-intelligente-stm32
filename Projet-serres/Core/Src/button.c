/**
 * @file    button.c
 * @brief   Lecture des quatre boutons toutes les ms : anti-rebond, appui court, appui long, appui maintenu.
 * @author  Lucas Olivet et son binôme
 * @date    14/12/2026
 */

#include <stdbool.h>
#include <stdint.h>

#include "button.h"
#include "main.h"

/** @brief Durée pendant laquelle la lecture doit rester identique pour valider un changement, en ms. */
#define DEBOUNCE_MS 20U

/**
 * @brief  État d'un bouton, mis à jour toutes les ms par button_tick().
 */
typedef struct {
    GPIO_TypeDef *port;   /**< Port du bouton BTN_xxx_GPIO_Port. */
    uint16_t pin;         /**< Broche du bouton BTN_xxx_Pin. */
    uint8_t count;        /**< Nombre de ms consécutives où la lecture diffère de l'état validé. */
    bool pressed;         /**< État validé : true = bouton enfoncé. */
    uint32_t start_press; /**< Moment du début de l'appui en cours en ms. */
    bool short_press;     /**< true = un appui court attend d'être lu. */
    bool long_press;      /**< true = un appui long attend d'être lu. */
} button_t;

/** @brief État des quatre boutons, rangés comme dans button_id, partagés entre SysTick et la boucle principale. */
static volatile button_t button[BUTTON_COUNT] = {

    [BUTTON_MODE] = {.port = BTN_MODE_GPIO_Port, .pin = BTN_MODE_Pin},
    [BUTTON_FAN] = {.port = BTN_FAN_GPIO_Port, .pin = BTN_FAN_Pin},
    [BUTTON_PUMP] = {.port = BTN_PUMP_GPIO_Port, .pin = BTN_PUMP_Pin},
    [BUTTON_LED] = {.port = BTN_LED_GPIO_Port, .pin = BTN_LED_Pin},
};

void button_tick(void) {

    uint32_t now = HAL_GetTick();

    for (uint8_t i = 0; i < BUTTON_COUNT; i++) {

        volatile button_t *b = &button[i];

        bool read = (HAL_GPIO_ReadPin(b->port, b->pin) == GPIO_PIN_RESET);

        if (read == b->pressed) {

            b->count = 0;
            continue;
        }
        if (++b->count < DEBOUNCE_MS) {

            continue;
        }
        b->count = 0;
        b->pressed = read;

        if (read) {

            b->start_press = now;

        } else if ((now - b->start_press) >= BUTTON_LONG_PRESS_MS) {

            b->long_press = true;

        } else {

            b->short_press = true;
        }
    }
}

bool button_short_press(button_id id) {

    if (button[id].short_press) {

        button[id].short_press = false;

        return true;
    }
    return false;
}

bool button_long_press(button_id id) {

    if (button[id].long_press) {

        button[id].long_press = false;

        return true;
    }
    return false;
}

uint32_t button_still_press(button_id id) {

    if (!button[id].pressed) {

        return 0;
    }
    return HAL_GetTick() - button[id].start_press;
}
