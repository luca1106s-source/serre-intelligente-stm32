/**
 * @file    temperature.c
 * @brief   Lecture de la température de la serre par le capteur TMP235.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */
#include "main.h"
#include "temperature.h"

/** @brief Nombre de mesures moyennées par moving_average(). */
#define MEASURE_COUNT 32U

/** @brief Valeur maximale de l'ADC 12 bits. */
#define ADC_MAX_VALUE 4095U

/** @brief Tension de référence de l'ADC en mV. */
#define VREF_MV 3300U

/** @brief Tension du TMP235 à 0 °C, en mV : 500 selon la datasheet, + 100 de correction mesurée sur notre montage. */
#define TMP235_OFFSET 600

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

bool temp_read(int32_t *temperature) {

    ADC_ChannelConfTypeDef config = {0};
    config.Channel = ADC_CHANNEL_0;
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
    int32_t voltage_mv = (int32_t)((filter * VREF_MV) / ADC_MAX_VALUE);

    *temperature = voltage_mv - TMP235_OFFSET;
    return true;
}
