/**
 * @file    storage.h
 * @brief   Sauvegarde des réglages de la serre dans la mémoire flash
 *          (étalonnage, seuils, compteur de redémarrages par watchdog, temps de fonctionnement, etc).
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#ifndef INC_STORAGE_H_
#define INC_STORAGE_H_

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief  Réglages enregistrés en flash.
 */
typedef struct {
    uint16_t dry_calibration;       /**< Mesure brute du capteur d'humidité en terre sèche. */
    uint16_t wet_calibration;       /**< Mesure brute du capteur d'humidité en terre mouillée. */
    uint16_t temperature_threshold; /**< Seuil de température en dixièmes de °C. */
    uint16_t humidity_threshold;    /**< Seuil d'humidité en %. */
    uint16_t light_threshold;       /**< Seuil de luminosité en %. */
    uint16_t watchdog_resets;       /**< Nombre de redémarrages provoqués par le watchdog. */
    uint32_t pump_runtime_ms;       /**< Temps de fonctionnement de la pompe en ms. */
    uint32_t fan_runtime_ms;        /**< Temps de fonctionnement du ventilateur en ms. */
    uint32_t led_runtime_ms;        /**< Temps d'allumage de la LED en ms. */

} storage_data_t;

/**
 * @brief  Enregistre les réglages dans la flash.
 *
 * Efface la dernière page de la flash puis y écrit les réglages.
 *
 * @param[in] data  Réglages à enregistrer.
 *
 * @retval true   Écriture réussie.
 * @retval false  Erreur pendant l'effacement ou l'écriture.
 */
bool storage_save(const storage_data_t *data);

/**
 * @brief  Relit les réglages enregistrés dans la flash.
 *
 * @param[out] data  Reçoit les réglages.
 *
 * @retval true   Réglages valides trouvés.
 * @retval false  Rien d'enregistré, ou données abîmées (data n'est pas modifié).
 */
bool storage_load(storage_data_t *data);

#endif /* INC_STORAGE_H_ */