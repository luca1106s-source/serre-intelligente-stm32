/**
 * @file    storage.c
 * @brief   Sauvegarde des réglages de la serre dans la mémoire flash.
 * @author  Lucas Olivet et son binôme
 * @date    07/12/2026
 */

#include <string.h>

#include "main.h"
#include "storage.h"

/** @brief Numéro de la page de flash réservée (la dernière des 32 pages de 2 Ko). */
#define STORAGE_PAGE 31U

/** @brief Adresse du début de cette page : 0x08000000 + 31 × 2048. */
#define STORAGE_ADDRESS 0x0800F800U

/** @brief Signature d'un enregistrement valide ("SER3" en ASCII). */
#define STORAGE_MAGIC 0x53455233U

/** @brief Nombre de blocs de 64 bits écrits en flash (4 × 8 = 32 octets). */
#define STORAGE_DOUBLEWORDS 4U

/**
 * @brief  Enregistrement tel qu'il est rangé en flash.
 *
 * Union : les mêmes octets vus soit comme des champs,
 * soit comme des blocs de 64 bits.
 */
typedef union {
    struct {
        uint32_t magic;      /**< Signature STORAGE_MAGIC. */
        uint32_t checksum;   /**< Somme de contrôle des données. */
        storage_data_t data; /**< Les réglages. */
    } fields; /**< Les mêmes octets, vus comme des champs. */
    uint64_t doublewords[STORAGE_DOUBLEWORDS]; /**< Les mêmes octets, par blocs de 64 bits. */
} storage_record_t;

/* Vérifié à la compilation : si storage_data_t grandit trop, erreur claire au lieu d'un bug */
_Static_assert(sizeof(((storage_record_t *)0)->fields) <= sizeof(((storage_record_t *)0)->doublewords),
               "storage_data_t trop grand : augmenter STORAGE_DOUBLEWORDS");

/**
 * @brief  Calcule une somme de contrôle des réglages.
 *
 * @param[in] data  Réglages.
 *
 * @return Somme de contrôle.
 */
static uint32_t compute_checksum(const storage_data_t *data) {

    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t sum = 0;

    for (uint32_t i = 0; i < sizeof(storage_data_t); i++) {

        sum = (sum * 31U) + bytes[i];
    }
    return sum;
}

bool storage_save(const storage_data_t *data) {

    storage_record_t record;
    FLASH_EraseInitTypeDef erase = {0};
    uint32_t page_error = 0;
    bool ok = false;

    memset(&record, 0xFF, sizeof(record)); // octets inutilisés = 0xFF, comme une flash effacée
    record.fields.magic = STORAGE_MAGIC;
    record.fields.data = *data;
    record.fields.checksum = compute_checksum(data);

    HAL_FLASH_Unlock();
    FLASH->SR = FLASH_SR_ERRORS; // efface d'anciennes erreurs qui bloqueraient l'opération

    erase.TypeErase = FLASH_TYPEERASE_PAGES;
    erase.Banks = FLASH_BANK_1;
    erase.Page = STORAGE_PAGE;
    erase.NbPages = 1U;

    if (HAL_FLASHEx_Erase(&erase, &page_error) == HAL_OK) {

        ok = true;

        for (uint32_t i = 0; (i < STORAGE_DOUBLEWORDS) && ok; i++) {

            ok = (HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, STORAGE_ADDRESS + (i * 8U), record.doublewords[i]) == HAL_OK);
        }
    }

    HAL_FLASH_Lock();
    return ok;
}

bool storage_load(storage_data_t *data) {

    storage_record_t record;

    memcpy(&record, (const void *)STORAGE_ADDRESS, sizeof(record)); // la flash se lit comme de la RAM

    if (record.fields.magic != STORAGE_MAGIC) {

        return false; // page vide ou ancien format, rien d'enregistré
    }
    if (record.fields.checksum != compute_checksum(&record.fields.data)) {

        return false; // données abîmées.
    }

    *data = record.fields.data;
    return true;
}