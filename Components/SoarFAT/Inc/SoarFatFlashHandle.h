/**
 ********************************************************************************
 * @file    SoarFatFlashHandle.h
 * @author  Jacob Plourde (Jacobplo)
 * @date    December 18, 2026
 * @brief   Used to bridge the SoarFatFlash interface with the C APIs.
 ********************************************************************************
 */

#ifndef FATFS_FLASH_HANDLE_H
#define FATFS_FLASH_HANDLE_H

/************************************
 * INCLUDES
 ************************************/

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/************************************
 * MACROS AND DEFINES
 ************************************/

/************************************
 * TYPEDEFS
 ************************************/

/************************************
 * CLASS DEFINITIONS
 ************************************/

/************************************
 * FUNCTION DECLARATIONS
 ************************************/

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SoarFatFlash SoarFatFlash;

int SoarFatFlash_Init(SoarFatFlash *handle);
int SoarFatFlash_Write(SoarFatFlash *handle, const uint8_t *data, size_t sector, size_t count);
int SoarFatFlash_Read(SoarFatFlash *handle, uint8_t *buff, size_t sector, size_t count);
void SoarFatFlash_Sync(SoarFatFlash *handle);

size_t SoarFatFlash_GetSectorCount(SoarFatFlash *handle);
size_t SoarFatFlash_GetSectorSize(SoarFatFlash *handle);
size_t SoarFatFlash_GetEraseSize(SoarFatFlash *handle);
bool SoarFatFlash_IsInitialized(SoarFatFlash *handle);

#ifdef __cplusplus
}
#endif

#endif /* FATFS_FLASH_HANDLE_H */
