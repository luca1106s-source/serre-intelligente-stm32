/**
 * @file    button.h
 * @brief   Gestion des quatre boutons : appui court, appui long, appui maintenu.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include <stdbool.h>
#include <stdint.h>

/** @brief Durée minimale d'un appui long en ms. */
#define BUTTON_LONG_PRESS_MS 1000U

/**
 * @brief  Nom des boutons de la serre.
 *
 * Sert à choisir le bouton à interroger dans button_short_press(),
 * button_long_press() et button_still_press().
 */
typedef enum {
    BUTTON_MODE, /**< Appui court : écran suivant. Appui long : bascule auto/manuel sur l'écran de pilotage. */
    BUTTON_FAN,  /**< Ventilateur marche/arrêt en manuel sur l'écran de pilotage. ; « - » sur les seuils ; enregistre « sol sec » à l'étalonnage. */
    BUTTON_PUMP, /**< Pompe marche/arrêt en manuel sur l'écran de pilotage. ; « + » sur les seuils ; enregistre « sol mouillé » à l'étalonnage. */
    BUTTON_LED,  /**< Appui court : écran précédent. Appui long : LED marche/arrêt en manuel, sur l'écran de pilotage. */
    BUTTON_COUNT /**< Nombre de boutons (pas un vrai bouton) : taille du tableau des boutons. */
} button_id;

/**
 * @brief  Lit les quatre boutons et filtre les rebonds et les parasites.
 *
 * Un changement d'état n'est pris en compte que s'il reste identique
 * pendant DEBOUNCE_MS lectures de suite.
 *
 * @note   À appeler toutes les 1 ms, depuis SysTick_Handler().
 */
void button_tick(void);

/**
 * @brief  Indique si un appui court a eu lieu sur un bouton.
 *
 * L'appui est détecté en interruption, au relâchement du bouton,
 * quand il a duré moins de BUTTON_LONG_PRESS_MS.
 *
 * @param[in] id  Bouton à interroger.
 *
 * @retval true   Un appui court a eu lieu depuis le dernier appel.
 * @retval false  Aucun appui court.
 *
 */
bool button_short_press(button_id id);

/**
 * @brief  Indique si un appui long a eu lieu sur un bouton.
 *
 * L'appui est détecté en interruption, au relâchement du bouton,
 * quand il a duré au moins BUTTON_LONG_PRESS_MS.
 *
 * @param[in] id  Bouton à interroger.
 *
 * @retval true   Un appui long a eu lieu depuis le dernier appel.
 * @retval false  Aucun appui long.
 *
 */
bool button_long_press(button_id id);

/**
 * @brief  Donne depuis combien de temps un bouton est enfoncé.
 *
 * Utile pour réagir pendant que le bouton est encore appuyé
 * pour faire défiler un seuil en continu.
 *
 * @param[in] id  Bouton à interroger.
 *
 * @return Durée de l'appui en cours, en ms,
 *         ou 0 si le bouton est relâché.
 *
 */
uint32_t button_still_press(button_id id);

#endif /* INC_BUTTON_H_ */
