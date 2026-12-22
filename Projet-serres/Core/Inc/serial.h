/**
 * @file    serial.h
 * @brief   Envoi de texte et réception de commandes sur la liaison série USART2.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#ifndef INC_SERIAL_H_
#define INC_SERIAL_H_

#include <stdbool.h>

/** @brief Taille maximale d'une commande reçue, '\0' compris. */
#define SERIAL_COMMAND_SIZE 8U

/**
 * @brief  Envoie une chaîne de caractères sur la liaison série.
 *
 * Fonction bloquante car elle attend que tout le texte soit parti.
 *
 * @param[in] text  Texte à envoyer, se termine par '\0'.
 */
void serial_print(const char *text);

/**
 * @brief  Démarre la réception des commandes, en interruption.
 * @note   À appeler une fois.
 */
void serial_init(void);

/**
 * @brief  Récupère la dernière commande reçue, si elle est complète.
 *
 * Une commande est complète quand le PC envoie un retour à la ligne.
 *
 * @param[out] command  Tableau d'au moins SERIAL_COMMAND_SIZE caractères, qui reçoit la commande.
 *
 * @retval true   Une commande a été copiée.
 * @retval false  Aucune commande (command n'est pas modifié).
 *
 * @note   Tant qu'une commande n'est pas lue, les caractères suivants sont ignorés.
 */
bool serial_read(char *command);

#endif /* INC_SERIAL_H_ */