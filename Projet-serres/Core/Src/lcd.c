/**
 * @file    lcd.c
 * @brief   Pilote de l'écran LCD de la serre intelligente.
 * @author  Lucas Olivet, Axel Guilly
 * @date    07/12/2026
 */

#include <stdio.h>
#include <stdint.h>
#include "main.h"
#include "gpio_utils.h"
#include "greenhouse.h"
#include "lcd.h"

/** @brief Nombre de tours de la boucle d'attente de l'impulsion d'enable. */
#define LCD_PULSE_DELAY_LOOPS 200U

/** @brief Nombre de caractères par ligne de l'écran. */
#define LCD_COLUMNS 16U

/** @brief Taille du texte par ligne, 16 caractères affichés + une marge + le '\0' de fin. */
#define LINE_BUFFER_SIZE 24U

/** @brief Diviseur pour passer des dixièmes de °C aux °C. */
#define TENTHS_PER_DEGREE 10

/** @brief Attente après la mise sous tension de l'écran en ms. */
#define LCD_POWER_ON_DELAY_MS 100U

/** @brief Attente après la première commande d'initialisation en ms. */
#define LCD_INIT_DELAY_MS 5U

/** @brief Attente après un effacement de l'écran en ms. */
#define LCD_CLEAR_DELAY_MS 2U

/** @brief Attente après une commande ordinaire. */
#define LCD_COMMAND_DELAY_MS 1U

/**
 * @brief  Envoie une impulsion sur la broche enable pour que l'écran lise D4 à D7.
 *
 * L'écran lit les données au moment où enable repasse à l'état bas.
 */
static void lcd_pulse_enable(void) {

    for (volatile uint8_t en_pulse_count = 0; en_pulse_count < LCD_PULSE_DELAY_LOOPS; en_pulse_count++) {
    }
    gpio_write(LCD_E_GPIO_Port, LCD_E_Pin, true);
    for (volatile uint8_t en_pulse_count = 0; en_pulse_count < LCD_PULSE_DELAY_LOOPS; en_pulse_count++) {
    }
    gpio_write(LCD_E_GPIO_Port, LCD_E_Pin, false);
    for (volatile uint8_t en_pulse_count = 0; en_pulse_count < LCD_PULSE_DELAY_LOOPS; en_pulse_count++) {
    }
}

/**
 * @brief  Envoie 4 bits à l'écran sur les broches D4 à D7.
 *
 * @param[in] send_4  Valeur à envoyer (les 4 bits de poids faible).
 */
static void lcd_send_4(uint8_t send_4) {

    gpio_write(LCD_D4_GPIO_Port, LCD_D4_Pin, send_4 & 1);
    gpio_write(LCD_D5_GPIO_Port, LCD_D5_Pin, (send_4 >> 1) & 1);
    gpio_write(LCD_D6_GPIO_Port, LCD_D6_Pin, (send_4 >> 2) & 1);
    gpio_write(LCD_D7_GPIO_Port, LCD_D7_Pin, (send_4 >> 3) & 1);

    lcd_pulse_enable();
}

/**
 * @brief  Envoie un octet à l'écran, en deux fois 4 bits avec les 4 bits de poids fort d'abord.
 *
 * @param[in] send_8  Octet à envoyer.
 * @param[in] rs      0 = commande, 1 = Affichage des caractères.
 */
static void lcd_send_8(uint8_t send_8, uint8_t rs) {

    gpio_write(LCD_RS_GPIO_Port, LCD_RS_Pin, rs);

    lcd_send_4(send_8 >> 4);
    lcd_send_4(send_8 & 0x0F);
    HAL_Delay(1);
}

/**
 * @brief  Place le curseur sur l'écran.
 *
 * @param[in] line    Ligne 0 en haut, 1 en bas.
 * @param[in] column  Colonne de 0 à 15.
 */
static void lcd_set_cursor(uint8_t line, uint8_t column) {
    uint8_t address = (line == 0) ? 0x00 : 0x40;
    address = address + column;
    lcd_send_8(0x80 | address, 0);
}

/**
 * @brief  Défini les plafond pour que les mesures pour qu'elles tiennent sur l'afficheur.
 *
 * @param[in,out] hum    Humidité en %.
 * @param[in,out] temp   Température en °C.
 * @param[in,out] light  Luminosité en %.
 */
static void lcd_clamp(uint8_t *hum, uint16_t *temp, uint8_t *light) {

    if (*hum > HUMIDITY_MAX) {

        *hum = HUMIDITY_MAX;
    }
    if (*temp > TEMPERATURE_MAX) {

        *temp = TEMPERATURE_MAX;
    }
    if (*light > LIGHT_MAX) {

        *light = LIGHT_MAX;
    }
}

void lcd_resync(void) {

    gpio_write(LCD_RS_GPIO_Port, LCD_RS_Pin, false);

    lcd_send_4(0b00000011);
    HAL_Delay(LCD_COMMAND_DELAY_MS);

    lcd_send_4(0b00000011);
    HAL_Delay(LCD_COMMAND_DELAY_MS);

    lcd_send_4(0b00000011);
    HAL_Delay(LCD_COMMAND_DELAY_MS);

    lcd_send_4(0b00000010);
    HAL_Delay(LCD_COMMAND_DELAY_MS);

    lcd_send_8(0b00101000, 0);
    lcd_send_8(0b00001100, 0);
    lcd_send_8(0b00000110, 0);
    lcd_send_8(0b00000010, 0);
    HAL_Delay(LCD_CLEAR_DELAY_MS);
}

/**
 * @brief  Écrit une ligne entière sur l'écran.
 *
 * Si le texte fait moins de 16 caractères la fin de la ligne est complétée
 * par des espaces pour effacer l'ancienne ligne.
 *
 * @param[in] line  Ligne 0 en haut, 1 en bas.
 * @param[in] txt  Texte à afficher.
 */
static void lcd_write_line(uint8_t line, const char *txt) {
    lcd_set_cursor(line, 0);
    for (uint8_t i = 0; i < LCD_COLUMNS; i++) {
        if (*txt)
            lcd_send_8(*txt++, 1);
        else
            lcd_send_8(' ', 1);
    }
}

void lcd_show_screen(uint8_t screen, uint16_t temperature_threshold, uint8_t humidity_threshold, uint16_t temperature, uint8_t humidity, uint8_t mode,
                     uint8_t pump, uint8_t fan, uint8_t light_threshold, uint8_t light, uint8_t led, uint16_t wet_calibration,
                     uint16_t dry_calibration, uint16_t humidity_raw) {

    char line_1[LINE_BUFFER_SIZE];
    char line_2[LINE_BUFFER_SIZE];

    if (screen == 0) { // ecran principal, visibilité des variables

        lcd_clamp(&humidity, &temperature, &light);

        snprintf(line_1, sizeof(line_1), "T:%2d.%dC  H:%3d%%", temperature / TENTHS_PER_DEGREE, temperature % TENTHS_PER_DEGREE, humidity);
        snprintf(line_2, sizeof(line_2), "L:%3d%%      %s", light, mode == MODE_AUTO ? "AUTO" : "MANU");

    } else if (screen == 1) { // ecran de controle ventilo, pompe, mode de fonctionnement, led

        snprintf(line_1, sizeof(line_1), "%s       L:%s", mode == MODE_AUTO ? "AUTO" : "MANU", led ? "ON" : "OFF");
        snprintf(line_2, sizeof(line_2), "P:%s      V:%s ", pump ? "ON" : "OFF", fan ? "ON" : "OFF");
    } else if (screen == 2) { // ecran de controle seuil humidite

        snprintf(line_1, sizeof(line_1), " Seuil humidite ");
        snprintf(line_2, sizeof(line_2), "  Hum : %3d%%    ", humidity_threshold);

    } else if (screen == 3) { // ecran de controle etalonnage humidité

        snprintf(line_1, sizeof(line_1), "Etal. brut:%4d", humidity_raw);
        snprintf(line_2, sizeof(line_2), "S:%4d  H:%4d", dry_calibration, wet_calibration);

    } else if (screen == 4) { // ecran de controle seuil temperature

        snprintf(line_1, sizeof(line_1), "   Seuil temp   ");
        snprintf(line_2, sizeof(line_2), "  Temp : %2d.%dC  ", temperature_threshold / TENTHS_PER_DEGREE, temperature_threshold % TENTHS_PER_DEGREE);

    } else if (screen == 5) { // ecran de controle seuil luminosite

        snprintf(line_1, sizeof(line_1), "Seuil luminosite");
        snprintf(line_2, sizeof(line_2), "  Lum : %3d%%    ", light_threshold);

    } else { // erreur de l'ecran

        snprintf(line_1, sizeof(line_1), "ERREUR ECRAN");
        snprintf(line_2, sizeof(line_2), " ");
    }

    lcd_write_line(0, line_1);
    lcd_write_line(1, line_2);
}

int lcd_init(void) {

	HAL_Delay(LCD_POWER_ON_DELAY_MS);
	gpio_write(LCD_RS_GPIO_Port, LCD_RS_Pin, false);
	lcd_send_4(0b00000011);
	HAL_Delay(LCD_INIT_DELAY_MS);
    lcd_resync();
    lcd_send_8(0b00000001, 0);
    HAL_Delay(LCD_CLEAR_DELAY_MS);


    return 0;
}
