/**
 * @file    greenhouse.c
 * @brief   Logique de la serre : écrans, boutons, seuils, actionneurs.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#include <stdlib.h>
#include <stdio.h>

#include "main.h"
#include "greenhouse.h"
#include "lcd.h"
#include "button.h"
#include "temperature.h"
#include "humidity.h"
#include "motor.h"
#include "led.h"
#include "light.h"
#include "storage.h"
#include "serial.h"

/** @brief Intervalle de répétition quand un bouton est maintenu en ms. */
#define REPEAT_INTERVAL_MS 100U

/** @brief Valeur minimale de tous les seuils. */
#define THRESHOLD_MIN 1U

/** @brief Attente à la fin de chaque tour de boucle en ms. */
#define LOOP_DELAY_MS 50U

/** @brief Vitesse d'un moteur à l'arrêt en %. */
#define MOTOR_STOP 0U

/** @brief Hystérésis de la pompe : elle s'arrête quand l'humidité dépasse le seuil de cette valeur, en %. */
#define HUMIDITY_HYSTERESIS 5U

/** @brief Seuil d'humidité maximal réglable en %, pour que seuil + hystérésis reste atteignable (moins de 100 %). */
#define HUMIDITY_THRESHOLD_MAX (HUMIDITY_MAX - HUMIDITY_HYSTERESIS - 1U)

/** @brief Hystérésis du ventilateur : il s'arrête quand la température descend sous le seuil moins cette valeur, en dixièmes de °C. */
#define TEMPERATURE_HYSTERESIS 10U

/** @brief Durée d'un arrosage en mode auto en ms. */
#define PUMP_WATERING_MS 3000U

/** @brief Pause après un arrosage le temps que la terre s'humidifie en ms. */
#define PUMP_SOAKING_MS 30000U

/** @brief Luminosité de la LED éteinte en %. */
#define LED_BRIGHTNESS_STOP 0U

/** @brief Hystérésis de l'éclairage : la LED s'éteint quand la luminosité dépasse le seuil de cette valeur, en %. */
#define LIGHT_HYSTERESIS 5U

/** @brief Intervalle entre deux envois sur la liaison série en ms. */
#define SERIAL_SEND_INTERVAL_MS 1000U

/** @brief Intervalle entre deux resynchronisations de sécurité de l'écran, en ms. */
#define LCD_RESYNC_INTERVAL_MS 5000U

/** @brief Attente entre le démarrage ou l'arrêt d'un moteur et la resynchronisation de l'écran, en ms. */
#define LCD_RESYNC_AFTER_MOTOR_MS 300U

/** @brief Intervalle entre deux resynchronisations de l'écran quand un moteur tourne, en ms. */
#define LCD_RESYNC_MOTOR_ON_MS 500U

/** @brief Watchdog. */
extern IWDG_HandleTypeDef hiwdg;

static uint32_t last_repeat_ms = 0;  /**< Moment de la dernière répétition en ms. */
static uint32_t pump_start = 0;      /**< Moment du début de l'étape d'arrosage actuelle en ms. */
static int32_t temperature = 0;      /**< Température mesurée en dixièmes de °C. */
static uint32_t last_send_ms = 0;    /**< Moment du dernier envoi sur la liaison série en ms. */
static uint32_t pump_runtime_ms = 0; /**< Temps de fonctionnement de la pompe en ms. */
static uint32_t fan_runtime_ms = 0;  /**< Temps de fonctionnement du ventilateur en ms. */
static uint32_t led_runtime_ms = 0;  /**< Temps d'allumage de la LED en ms. */
static uint32_t last_runtime_ms = 0; /**< Moment de la dernière mise à jour de ces compteurs en ms. */

static uint16_t temperature_threshold = 250; /**< Seuil de température en dixièmes de °C. */
static uint16_t humidity_threshold = 40;     /**< Seuil d'humidité en %. */
static uint16_t light_threshold = 60;        /**< Seuil de luminosité en %. */
static uint16_t humidity_raw = 0;            /**< Mesure brute du capteur d'humidité. */
static uint16_t dry_calibration = 0;         /**< Mesure brute enregistrée en terre sèche 0%. */
static uint16_t wet_calibration = 0;         /**< Mesure brute enregistrée en terre mouillée 100%. */
static uint16_t motor_pump_speed = 0;        /**< Vitesse demandée à la pompe en %. */
static uint16_t motor_fan_speed = 0;         /**< Vitesse demandée au ventilateur en %. */
static uint16_t led_brightness = 0;          /**< Luminosité demandée à la LED en %. */
static uint16_t watchdog_resets = 0;         /**< Nombre de redémarrages par watchdog. */

static uint8_t humidity = 0; /**< Humidité du sol mesurée, en %. */
static uint8_t light = 0;    /**< Luminosité mesurée en %. */

static bool need_water = false;       /**< true = la terre est trop sèche. */
static bool pump = false;             /**< true = pompe en marche. */
static bool fan = false;              /**< true = ventilateur en marche. */
static bool led = false;              /**< true = LED allumée. */
static bool watchdog_reset = false;   /**< true = la carte vient d'être redémarrée par le watchdog. */
static bool settings_changed = false; /**< true = un seuil a changé depuis la dernière sauvegarde. */

static pump_phase_t pump_phase = PUMP_WATERING; /**< Étape du cycle d'arrosage. */
static greenhouse_mode_t mode = MODE_MANUAL;    /**< Mode de fonctionnement. */
static screen_t screen = SCREEN_HOME;           /**< Écran affiché. */
static screen_t previous_screen = SCREEN_HOME;  /**< Écran affiché au tour précédent. */

static uint32_t last_lcd_resync_ms = 0;      /**< Moment de la dernière resynchronisation de l'écran en ms. */
static uint32_t motor_change_ms = 0;         /**< Moment du dernier démarrage ou arrêt d'un moteur en ms. */
static bool motor_change_pending = false;    /**< true = un moteur a démarré ou s'est arrêté, resync à faire. */
static bool pump_was_on = false;             /**< État de la pompe au tour précédent. */
static bool fan_was_on = false;              /**< État du ventilateur au tour précédent. */

/**
 * @brief  Règle un seuil avec les boutons FAN (-) et PUMP (+).
 *
 * Un appui court change la valeur de 1. Si le bouton reste enfoncé plus de
 * BUTTON_LONG_PRESS_MS, la valeur augmente ou baisse toute seule (un pas toutes les
 * REPEAT_INTERVAL_MS).
 *
 * @param[in,out] threshold  Seuil à modifier.
 * @param[in]     min        Valeur la plus basse autorisée.
 * @param[in]     max        Valeur la plus haute autorisée.
 *
 * @retval true   Le seuil a changé.
 * @retval false  Le seuil n'a pas changé.
 */
static bool adjust_threshold(uint16_t *threshold, uint16_t min, uint16_t max) {

    uint16_t before = *threshold;

    if (button_short_press(BUTTON_FAN) && *threshold > min) {

        (*threshold)--;
    }

    if (button_short_press(BUTTON_PUMP) && *threshold < max) {

        (*threshold)++;
    }

    if (HAL_GetTick() - last_repeat_ms >= REPEAT_INTERVAL_MS) {

        if ((button_still_press(BUTTON_PUMP) >= BUTTON_LONG_PRESS_MS) && (*threshold < max)) {

            (*threshold)++;
        }
        if ((button_still_press(BUTTON_FAN) >= BUTTON_LONG_PRESS_MS) && (*threshold > min)) {

            (*threshold)--;
        }
        last_repeat_ms = HAL_GetTick();
    }
    (void)button_long_press(BUTTON_PUMP);
    (void)button_long_press(BUTTON_FAN);
    (void)button_long_press(BUTTON_MODE);
    (void)button_long_press(BUTTON_LED);

    return (*threshold != before);
}

/**
 * @brief  Enregistre en flash l'étalonnage, les seuils, le compteur watchdog et les temps de fonctionnement.
 *
 * @retval true   Sauvegarde réussie.
 * @retval false  Erreur d'écriture en flash.
 */
static bool save_settings(void) {

    storage_data_t data = {
        .dry_calibration = dry_calibration,
        .wet_calibration = wet_calibration,
        .temperature_threshold = temperature_threshold,
        .humidity_threshold = humidity_threshold,
        .light_threshold = light_threshold,
        .watchdog_resets = watchdog_resets,
        .pump_runtime_ms = pump_runtime_ms,
        .fan_runtime_ms = fan_runtime_ms,
        .led_runtime_ms = led_runtime_ms,
    };

    return storage_save(&data);
}

/**
 * @brief  Ajoute le temps écoulé depuis le dernier appel aux compteurs des actionneurs en marche.
 */
static void update_runtimes(void) {

    uint32_t now = HAL_GetTick();
    uint32_t elapsed_ms = now - last_runtime_ms; // temps écoulé depuis le tour précédent

    last_runtime_ms = now;

    if (motor_pump_speed > MOTOR_STOP) {

        pump_runtime_ms += elapsed_ms;
    }
    if (motor_fan_speed > MOTOR_STOP) {

        fan_runtime_ms += elapsed_ms;
    }
    if (led_brightness > LED_BRIGHTNESS_STOP) {

        led_runtime_ms += elapsed_ms;
    }
}

/**
 * @brief  Ramène une valeur entre un minimum et un maximum.
 *
 * @param[in] value  Valeur à limiter.
 * @param[in] min    Valeur la plus basse autorisée.
 * @param[in] max    Valeur la plus haute autorisée.
 *
 * @return La valeur, ramenée à min ou max si elle dépasse.
 */
static uint16_t limit(int value, int min, int max) {

    if (value < min) {
        return (uint16_t)min;
    }
    if (value > max) {
        return (uint16_t)max;
    }
    return (uint16_t)value;
}

/**
 * @brief  Exécute une commande envoyée par le PC, une lettre puis un nombre, exemple : T250.
 *
 * Dans les deux modes :
 * - A : mode auto
 * - M : mode manuel, tout est arrêté
 * - T, H, L : seuil de température, d'humidité, de luminosité
 *
 * En mode manuel seulement :
 * - P, F, E : pompe, ventilateur, éclairage (1 = marche, 0 = arrêt)
 * - D, W : étalonnage en terre sèche, en terre mouillée
 *
 * Les seuils et l'étalonnage sont enregistrés en flash.
 *
 * @param[in] command  Commande reçue terminée par '\0'.
 */
static void process_command(const char *command) {

    int value = atoi(&command[1]); // le nombre après la lettre

    switch (command[0]) {

        case 'M':
            mode = MODE_MANUAL;
            pump = fan = led = false;
            return; // tout est arrêté
        case 'A':
            if (dry_calibration > wet_calibration) {
                mode = MODE_AUTO;
            }
            return;

        case 'T':
            temperature_threshold = limit(value, THRESHOLD_MIN, TEMPERATURE_MAX);
            break;
        case 'H':
            humidity_threshold = limit(value, THRESHOLD_MIN, HUMIDITY_THRESHOLD_MAX);
            break;
        case 'L':
            light_threshold = limit(value, THRESHOLD_MIN, LIGHT_MAX);
            break;

        default:
            if (mode != MODE_MANUAL) {
                return;
            } // Seulement en mode manuel

            switch (command[0]) {
                case 'P':
                    pump = (value != 0);
                    return;
                case 'F':
                    fan = (value != 0);
                    return;
                case 'E':
                    led = (value != 0);
                    return;
                case 'D':
                    dry_calibration = limit(value, 0, 4095);
                    break;
                case 'W':
                    wet_calibration = limit(value, 0, 4095);
                    break;
                default:
                    return; // commande inconnue
            }
    }
    (void)save_settings(); // seuils et étalonnage enregistrés en flash
}

void greenhouse_init(void) {

    watchdog_reset = __HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST);
    __HAL_RCC_CLEAR_RESET_FLAGS();

    lcd_init();

    motor_init();

    led_init();

    serial_init();

    storage_data_t saved;

    if (storage_load(&saved)) {

        dry_calibration = saved.dry_calibration;
        wet_calibration = saved.wet_calibration;
        temperature_threshold = saved.temperature_threshold;
        humidity_threshold = limit(saved.humidity_threshold, THRESHOLD_MIN, HUMIDITY_THRESHOLD_MAX);
        light_threshold = saved.light_threshold;
        watchdog_resets = saved.watchdog_resets;
        pump_runtime_ms = saved.pump_runtime_ms;
        fan_runtime_ms = saved.fan_runtime_ms;
        led_runtime_ms = saved.led_runtime_ms;
    }

    if (watchdog_reset) {

        watchdog_resets++;
        (void)save_settings();
    }
}

void greenhouse_loop(void) {

    HAL_IWDG_Refresh(&hiwdg);

    update_runtimes();

    char command[SERIAL_COMMAND_SIZE];

    if (serial_read(command)) {

        process_command(command);
    }

    (void)temp_read(&temperature);
    (void)light_read(&light);

    if (sensor_read_raw(&humidity_raw)) {

        humidity = humidity_percent(humidity_raw, dry_calibration, wet_calibration);
    }

    if (button_short_press(BUTTON_MODE)) {

        screen = (screen_t)((screen + 1) % SCREEN_COUNT);
    }
    if (button_short_press(BUTTON_LED)) {

        if (screen == SCREEN_HOME) {

            screen = (screen_t)(SCREEN_COUNT - 1);

        } else {

            screen = (screen_t)((screen - 1));
        }
    }
    if (mode == MODE_AUTO) {

        uint32_t now = HAL_GetTick();

        if (humidity < humidity_threshold) {

            need_water = true;

        } else if (humidity > humidity_threshold + HUMIDITY_HYSTERESIS) {

            need_water = false;
        }
        if (!need_water) {

            motor_pump_speed = MOTOR_STOP;
            pump_start = now;
            pump_phase = PUMP_WATERING;

        } else if (pump_phase == PUMP_WATERING) {

            motor_pump_speed = MOTOR_SPEED_MAX; // arrosage à pleine puissance

            if ((now - pump_start) >= PUMP_WATERING_MS) {

                pump_phase = PUMP_SOAKING;
                pump_start = now;
            }

        } else if (pump_phase == PUMP_SOAKING) {

            motor_pump_speed = MOTOR_STOP;

            if ((now - pump_start) >= PUMP_SOAKING_MS) {

                pump_phase = PUMP_WATERING;
                pump_start = now;
            }
        }
        if (temperature > temperature_threshold) {

            motor_fan_speed = MOTOR_SPEED_MAX;

        } else if (temperature < (int32_t)temperature_threshold - (int32_t)TEMPERATURE_HYSTERESIS) {

            motor_fan_speed = MOTOR_STOP;
        }
        // entre les deux : on garde l'état précédent (c'est l'hystérésis)
        if (light < light_threshold) {

        	led_brightness = (uint16_t)(((light_threshold - light) * 100U) / light_threshold);

        } else if (light > light_threshold + LIGHT_HYSTERESIS) {

            led_brightness = LED_BRIGHTNESS_STOP;
        }

    } else if (mode == MODE_MANUAL) {

    	pump_phase = PUMP_WATERING;
    	pump_start = HAL_GetTick();
    	need_water = false;

        if (fan) {

            motor_fan_speed = MOTOR_SPEED_MAX;

        } else {

            motor_fan_speed = MOTOR_STOP;
        }
        if (pump) {

            motor_pump_speed = MOTOR_SPEED_MAX;

        } else {

            motor_pump_speed = MOTOR_STOP;
        }
        if (led) {

            led_brightness = LED_BRIGHTNESS_MAX;

        } else {

            led_brightness = LED_BRIGHTNESS_STOP;
        }
    }
    if (screen != previous_screen) {

        if (settings_changed) {

            (void)save_settings();
            settings_changed = false;
        }
        previous_screen = screen;
    }

    led_set_brightness(led_brightness);
    motor_set_speed(MOTOR_PUMP, motor_pump_speed);
    motor_set_speed(MOTOR_FAN, motor_fan_speed);

    switch (screen) {

        case SCREEN_HOME:

            (void)button_long_press(BUTTON_MODE);
            (void)button_long_press(BUTTON_FAN);
            (void)button_long_press(BUTTON_PUMP);
            (void)button_short_press(BUTTON_PUMP);
            (void)button_short_press(BUTTON_FAN);
            (void)button_long_press(BUTTON_LED);

            break;

        case SCREEN_CONTROL:

            if (button_long_press(BUTTON_MODE)) {

                if (mode == MODE_AUTO) {

                    mode = MODE_MANUAL;
                    pump = fan = led = false; // tout est arrêté en quittant le mode auto

                } else if ((mode == MODE_MANUAL) && (dry_calibration > wet_calibration)) {

                    mode = MODE_AUTO;
                }
            }
            if (button_short_press(BUTTON_PUMP) && mode == MODE_MANUAL) {

                pump = !pump;
            }
            if (button_short_press(BUTTON_FAN) && mode == MODE_MANUAL) {

                fan = !fan;
            }
            if (button_long_press(BUTTON_LED) && mode == MODE_MANUAL) {

                led = !led;
            }
            if (mode == MODE_AUTO) {

                if (motor_fan_speed > MOTOR_STOP) {

                    fan = true;

                } else {

                    fan = false;
                }
                if (motor_pump_speed > MOTOR_STOP) {

                    pump = true;

                } else {

                    pump = false;
                }
                if (led_brightness > LED_BRIGHTNESS_STOP) {

                    led = true;
                } else {

                    led = false;
                }
            }

            (void)button_long_press(BUTTON_FAN);

            break;

        case SCREEN_HUMIDITY_THRESHOLD:

            if (adjust_threshold(&humidity_threshold, THRESHOLD_MIN, HUMIDITY_THRESHOLD_MAX)) {

                settings_changed = true;
            }
            break;

        case SCREEN_HUMIDITY_CALIBRATION:

            // étalonnage modifiable seulement en mode manuel, comme avec les commandes D et W
            if (button_short_press(BUTTON_FAN) && mode == MODE_MANUAL) {
                dry_calibration = humidity_raw;
                (void)save_settings();
            }
            if (button_short_press(BUTTON_PUMP) && mode == MODE_MANUAL) {
                wet_calibration = humidity_raw;
                (void)save_settings();
            }
            (void)button_long_press(BUTTON_MODE);
            (void)button_long_press(BUTTON_PUMP);
            (void)button_long_press(BUTTON_FAN);
            (void)button_long_press(BUTTON_LED);
            break;

        case SCREEN_TEMPERATURE_THRESHOLD:

            if (adjust_threshold(&temperature_threshold, THRESHOLD_MIN, TEMPERATURE_MAX)) {

                settings_changed = true;
            }
            break;

        case SCREEN_LIGHT_THRESHOLD:

            if (adjust_threshold(&light_threshold, THRESHOLD_MIN, LIGHT_MAX)) {

                settings_changed = true;
            }
            break;

        default:

            screen = SCREEN_HOME; // valeur imprévue retour à l'accueil
            break;
    }

    uint32_t now_ms = HAL_GetTick();
    bool pump_on = (motor_pump_speed > MOTOR_STOP);
    bool fan_on = (motor_fan_speed > MOTOR_STOP);

    if ((pump_on != pump_was_on) || (fan_on != fan_was_on)) {

        motor_change_pending = true; // un moteur vient de démarrer ou de s'arrêter
        motor_change_ms = now_ms;
        pump_was_on = pump_on;
        fan_was_on = fan_on;
    }

    uint32_t resync_interval = (pump_on || fan_on) ? LCD_RESYNC_MOTOR_ON_MS : LCD_RESYNC_INTERVAL_MS;

    if ((motor_change_pending && ((now_ms - motor_change_ms) >= LCD_RESYNC_AFTER_MOTOR_MS)) ||
        ((now_ms - last_lcd_resync_ms) >= resync_interval)) {

        lcd_resync(); // répare l'écran si un parasite l'a décalé
        last_lcd_resync_ms = now_ms;
        motor_change_pending = false;
    }

    lcd_show_screen(screen, temperature_threshold, humidity_threshold, (temperature < 0) ? 0 : temperature, humidity, mode, pump, fan,
                    light_threshold, light, led, wet_calibration, dry_calibration, humidity_raw);

    if (HAL_GetTick() - last_send_ms >= SERIAL_SEND_INTERVAL_MS) { // Envoie la trame une fois par seconde

        static char message[384];

        last_send_ms = HAL_GetTick();

        snprintf(message, sizeof(message),
                 "{\"temp\":%d,\"hum\":%u,\"light\":%u,\"pump\":%u,\"fan\":%u,\"led\":%u,\"mode\":\"%s\","
                 "\"temperature_threshold\":%u,\"humidity_threshold\":%u,\"light_threshold\":%u,"
                 "\"wet_calibration\":%u,\"dry_calibration\":%u,\"humidity_raw\":%u,\"watchdog_resets\":%u,"
                 "\"pump_runtime_s\":%lu,\"fan_runtime_s\":%lu,\"led_runtime_s\":%lu}\r\n",
                 (int)temperature, (unsigned)humidity, (unsigned)light, (unsigned)motor_pump_speed, (unsigned)motor_fan_speed,
                 (unsigned)led_brightness, mode == MODE_AUTO ? "AUTO" : "MANU", (unsigned)temperature_threshold, (unsigned)humidity_threshold,
                 (unsigned)light_threshold, (unsigned)wet_calibration, (unsigned)dry_calibration, (unsigned)humidity_raw, (unsigned)watchdog_resets,
                 (unsigned long)(pump_runtime_ms / 1000U), (unsigned long)(fan_runtime_ms / 1000U), (unsigned long)(led_runtime_ms / 1000U));

        serial_print(message);
    }

    HAL_Delay(LOOP_DELAY_MS);
}
