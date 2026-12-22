/**
 * @file    humidity.h
 * @brief   Lecture du capteur d'humidité capacitif et conversion en pourcentage.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#ifndef INC_HUMIDITY_H_
#define INC_HUMIDITY_H_

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief  Lit la mesure brute du capteur d'humidité.
 *
 * Fait une conversion avec l'ADC et la lisse avec une moyenne glissante
 * sur 32 mesures.
 *
 * @param[out] raw  Adresse de la variable qui reçoit la mesure.
 *
 * @retval true   Mesure réussie.
 * @retval false  Erreur de l'ADC (la variable n'est pas modifiée).
 */
bool sensor_read_raw(uint16_t *raw);

/**
 * @brief  Convertit la mesure brute en pourcentage d'humidité.
 *
 * Fait une règle de trois entre les deux mesures d'étalonnage.
 *
 * @param[in] raw              Mesure brute du capteur.
 * @param[in] dry_calibration  Mesure brute enregistrée en terre sèche 0 %.
 * @param[in] wet_calibration  Mesure brute enregistrée en terre mouillée 100 %.
 *
 * @return Humidité en % entre 0 et 100.
 */
uint8_t humidity_percent(uint16_t raw, uint16_t dry_calibration, uint16_t wet_calibration);

#endif /* INC_HUMIDITY_H_ */