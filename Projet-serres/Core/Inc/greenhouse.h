/**
 * @file    greenhouse.h
 * @brief   Logique de la serre, écrans, boutons, seuils, actionneurs.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#ifndef INC_GREENHOUSE_H_
#define INC_GREENHOUSE_H_

/** @brief Température maximale réglable et affichable, en dixièmes de °C (1000 = 100,0 °C). */
#define TEMPERATURE_MAX 1000U

/** @brief Humidité maximale affichable en %. */
#define HUMIDITY_MAX 100U

/** @brief Luminosité maximale réglable et affichable en %. */
#define LIGHT_MAX 100U

/**
 * @brief  Modes de fonctionnement de la serre.
 */
typedef enum {
    MODE_AUTO,  /**< La serre pilote pompe, ventilateur et LED selon les seuils. */
    MODE_MANUAL /**< L'utilisateur pilote pompe, ventilateur et LED avec les boutons ou depuis le PC. */
} greenhouse_mode_t;

/**
 * @brief  Étape du cycle d'arrosage en mode auto.
 */
typedef enum {
    PUMP_WATERING, /**< La pompe arrose pendant PUMP_WATERING_MS. */
    PUMP_SOAKING   /**< Pause de PUMP_SOAKING_MS pour que l'eau pénètre dans la terre. */
} pump_phase_t;

/**
 * @brief  Écrans affichables sur le LCD.
 *
 * @warning SCREEN_COUNT doit rester la dernière valeur de la liste.
 */
typedef enum {
    SCREEN_HOME,                  /**< Affiche température, humidité, luminosité et mode. */
    SCREEN_CONTROL,               /**< Change le mode auto/manuel ; en manuel, commande pompe, ventilateur et LED. */
    SCREEN_HUMIDITY_THRESHOLD,    /**< Affiche et règle le seuil d'humidité. */
    SCREEN_HUMIDITY_CALIBRATION,  /**< Enregistre les mesures de référence sol sec / sol mouillé. */
    SCREEN_TEMPERATURE_THRESHOLD, /**< Affiche et règle le seuil de température. */
    SCREEN_LIGHT_THRESHOLD,       /**< Affiche et règle le seuil de luminosité. */
    SCREEN_COUNT                  /**< Nombre d'écrans. */
} screen_t;

/**
 * @brief  Initialise la serre, écran LCD, moteurs, LED, réception série et réglages enregistrés en flash.
 * @note   À appeler une fois.
 */
void greenhouse_init(void);

/**
 * @brief  Exécute un tour de la logique de la serre.
 * @note   À appeler à chaque tour de la boucle while (1) du main.
 */
void greenhouse_loop(void);

#endif /* INC_GREENHOUSE_H_ */