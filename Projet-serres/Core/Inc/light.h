/**
 * @file    light.h
 * @brief   Lecture de la luminosité de la serre avec le capteur.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#ifndef INC_LIGHT_H_
#define INC_LIGHT_H_

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief  Lit la luminosité mesurée par le capteur.
 *
 * Fait une conversion avec l'ADC et la lisse avec une moyenne glissante
 * sur 32 mesures.
 *
 * @param[out] light  Adresse de la variable qui reçoit la luminosité en %.
 *
 * @retval true   Mesure réussie.
 * @retval false  Erreur de l'ADC (la variable n'est pas modifiée).
 */
bool light_read(uint8_t *light);

#endif /* INC_LIGHT_H_ */