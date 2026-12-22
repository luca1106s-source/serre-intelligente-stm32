/**
 * @file    lcd.h
 * @brief   Pilote de l'écran LCD (contrôleur HD44780, mode 4 bits).
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#ifndef INC_LCD_H_
#define INC_LCD_H_

#include <stdint.h>

/**
 * @brief  Initialise l'écran LCD en mode 4 bits.
 *
 * Envoie la séquence de démarrage au contrôleur de l'écran.
 *
 * @note   À appeler une seule fois.
 * @return Toujours 0.
 */
int lcd_init(void);

/**
 * @brief  Remet l'écran dans un état connu, même s'il a été décalé par un parasite.
 *
 * Ne l'efface pas : le texte est simplement réécrit au rafraîchissement suivant.
 *
 * @note   Fait brièvement passer l'écran en mode 1 ligne : à ne pas appeler à chaque rafraîchissement.
 */
void lcd_resync(void);

/**
 * @brief  Affiche l'écran choisi avec les valeurs de la serre.
 *
 * Chaque écran n'utilise qu'une partie des paramètres.
 *
 * @param[in] screen                 Écran à afficher.
 * @param[in] temperature_threshold  Seuil de température en dixièmes de °C.
 * @param[in] humidity_threshold     Seuil d'humidité en %.
 * @param[in] temperature            Température mesurée en dixièmes de °C.
 * @param[in] humidity               Humidité mesurée en %.
 * @param[in] mode                   Mode de la serre.
 * @param[in] pump                   État de la pompe ON/OFF.
 * @param[in] fan                    État du ventilateur ON/OFF.
 * @param[in] light_threshold        Seuil de luminosité en %.
 * @param[in] light                  Luminosité mesurée en %.
 * @param[in] led                    État de la LED ON/OFF.
 * @param[in] wet_calibration        Mesure brute enregistrée en terre mouillée 100 %.
 * @param[in] dry_calibration        Mesure brute enregistrée en terre sèche 0 %.
 * @param[in] humidity_raw           Mesure brute du capteur d'humidité.
 */
void lcd_show_screen(uint8_t screen, uint16_t temperature_threshold, uint8_t humidity_threshold, uint16_t temperature, uint8_t humidity,
                     uint8_t mode, uint8_t pump, uint8_t fan, uint8_t light_threshold, uint8_t light, uint8_t led,
                     uint16_t wet_calibration, uint16_t dry_calibration, uint16_t humidity_raw);

#endif /* INC_LCD_H_ */
