/**
 * @file    temperature.h
 * @brief   Lecture de la température de la serre avec le capteur TMP235.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#ifndef INC_TEMPERATURE_H_
#define INC_TEMPERATURE_H_

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief  Lit la température mesurée par le capteur TMP235.
 *
 * Fait une conversion avec l'ADC et la lisse avec une moyenne glissante
 * sur 32 mesures.
 *
 * @param[out] temperature  Adresse de la variable qui reçoit la température, en dixièmes de °C.
 *
 * @retval true   Mesure réussie.
 * @retval false  Erreur de l'ADC (la variable n'est pas modifiée).
 */
bool temp_read(int32_t *temperature);

#endif /* INC_TEMPERATURE_H_ */