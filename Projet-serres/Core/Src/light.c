/**
 * @file    light.c
 * @brief   Lecture de la luminosité de la serre par l'ADC.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#include "main.h"
#include "light.h"

/** @brief Nombre de mesures moyennées par moving_average(). */
#define MEASURE_COUNT 32U

/** @brief Valeur maximale de l'ADC 12 bits. */
#define ADC_MAX_VALUE 4095U

/** @brief Luminosité maximale en %. */
#define LIGHT_PERCENT_MAX 100U

/** @brief ADC1, lecture des entrées analogiques. */
extern ADC_HandleTypeDef hadc1;

/**
 * @brief  Lisse les mesures en faisant la moyenne des 32 dernières valeurs.
 *
 * @param[in] new_meas  Nouvelle mesure brute de l'ADC.
 *
 * @return Moyenne des dernières mesures.
 */
static uint32_t moving_average(uint32_t new_meas) {

    static uint32_t measure[MEASURE_COUNT] = {0};
    static uint32_t sum = 0;
    static uint32_t position = 0;
    static uint32_t number = 0;

    sum -= measure[position];
    measure[position] = new_meas;
    sum += new_meas;

    position = (position + 1U) % MEASURE_COUNT;

    if (number < MEASURE_COUNT) {
        number++;
    }

    return sum / number;
}

bool light_read(uint8_t *light) {

    ADC_ChannelConfTypeDef config = {0};
    config.Channel = ADC_CHANNEL_4; // PA4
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

    uint32_t raw = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);

    uint32_t filter = moving_average(raw);

    *light = (uint8_t)((filter * LIGHT_PERCENT_MAX) / ADC_MAX_VALUE);
    return true;
}
