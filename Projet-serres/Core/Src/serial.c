/**
 * @file    serial.c
 * @brief   Envoi de texte et réception de commandes sur la liaison série USART2.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#include <string.h>

#include "main.h"
#include "serial.h"

/** @brief Temps maximal accordé à un envoi en ms. */
#define SERIAL_TIMEOUT_MS 100U

/** @brief USART2 */
extern UART_HandleTypeDef huart2;

static uint8_t rx_byte;                      /**< Dernier caractère reçu. */
static char rx_command[SERIAL_COMMAND_SIZE]; /**< Commande en cours de réception. */
static uint8_t rx_length = 0;                /**< Nombre de caractères déjà reçus. */
static volatile bool rx_ready = false;       /**< true = commande complète. */

void serial_print(const char *text) {

    (void)HAL_UART_Transmit(&huart2, (const uint8_t *)text, (uint16_t)strlen(text), SERIAL_TIMEOUT_MS);
}

void serial_init(void) {

    (void)HAL_UART_Receive_IT(&huart2, &rx_byte, 1U);
}

bool serial_read(char *command) {

    if (!rx_ready) {

        return false;
    }
    strcpy(command, rx_command);
    rx_ready = false;
    return true;
}

/**
 * @brief  Appelée par la HAL à chaque caractère reçu.
 *
 * Ajoute le caractère à la commande en cours, puis attend le suivant.
 *
 * @param[in] huart  UART concernée.
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {

    if (!rx_ready) {

        if ((rx_byte == '\r') || (rx_byte == '\n')) { // Commande finie

            rx_command[rx_length] = '\0';
            rx_ready = (rx_length > 0U);
            rx_length = 0;

        } else if (rx_length < (SERIAL_COMMAND_SIZE - 1U)) {

            rx_command[rx_length++] = (char)rx_byte;
        }
    }
    (void)HAL_UART_Receive_IT(huart, &rx_byte, 1U); // attendre le caractère suivant
}

/**
 * @brief  Appelée par la HAL en cas d'erreur de réception, elle relance la réception.
 *
 * @param[in] huart  UART concernée.
 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) {

    (void)HAL_UART_Receive_IT(huart, &rx_byte, 1U);
}

