/**
 * @file    humidity.c
 * @brief   Lecture du capteur d'humidité capacitif par l'ADC et conversion en pourcentage.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */
#include "main.h"
#include "humidity.h"

/** @brief Nombre de mesures moyennées par moving_average(). */
#define MEAS_COUNT 32U

/** @brief ADC1, lecture des entrées analogiques. */
extern ADC_HandleTypeDef hadc1;

/**
 * @brief  Lisse les mesures en faisant la moyenne des 32 dernières valeurs.
 *
 * Au démarrage, tant qu'il y a moins de 32 mesures, la moyenne porte sur celles déjà reçues.
 *
 * @param[in] new_meas  Nouvelle mesure brute de l'ADC.
 *
 * @return Moyenne des dernières mesures.
 */
static uint32_t moving_average(uint32_t new_meas) {

    static uint32_t meas[MEAS_COUNT] = {0};
    static uint32_t sum = 0;
    static uint32_t position = 0;
    static uint32_t number = 0;

    sum -= meas[position];
    meas[position] = new_meas;
    sum += new_meas;

    position = (position + 1U) % MEAS_COUNT;

    if (number < MEAS_COUNT) {
        number++;
    }

    return sum / number;
}

bool sensor_read_raw(uint16_t *raw) {

    ADC_ChannelConfTypeDef config = {0};
    config.Channel = ADC_CHANNEL_1;
    config.Rank = ADC_REGULAR_RANK_1;
    config.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;

    if (HAL_ADC_ConfigChannel(&hadc1, &config) != HAL_OK) {
        return false;
    }
    if (HAL_ADC_Start(&hadc1) != HAL_OK) {
        return false;
    }
    if (HAL_ADC_PollForConversion(&hadc1, 10U) != HAL_OK) {
        HAL_ADC_Stop(&hadc1);
        return false;
    }
    uint32_t measure = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);

    *raw = (uint16_t)moving_average(measure);
    return true;
}

uint8_t humidity_percent(uint16_t raw, uint16_t dry_calibration, uint16_t wet_calibration) {

    if (dry_calibration <= wet_calibration) {
        return 0; // pas encore étalonné
    } 
    if (raw >= dry_calibration) {
        return 0; // plus sec que la référence
    } 
    if (raw <= wet_calibration) {
        return 100; // plus mouillé que la référence
    } 

    return (uint8_t)(((uint32_t)(dry_calibration - raw) * 100U) / (dry_calibration - wet_calibration)); // retourne la valeur en pourcentage.
}
