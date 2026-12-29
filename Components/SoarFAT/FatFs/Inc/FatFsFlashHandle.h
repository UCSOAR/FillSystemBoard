/**
 ********************************************************************************
 * @file    FatFsFlashHandle.h
 * @author  Jacob Plourde (Jacobplo)
 * @date    December 18, 2026
 * @brief   Used to bridge the SoarFatFlash interface with the diskio API in FatFs.
 ********************************************************************************
 */

#ifndef FATFS_FLASH_HANDLE_H
#define FATFS_FLASH_HANDLE_H

/************************************
 * INCLUDES
 ************************************/

#include "ff.h"
#include "FatFsFlashBridge.h"

#include <stddef.h>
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

int FatFsFlash_Init(SoarFatFlash *handle);
int FatFsFlash_Write(SoarFatFlash *handle, const BYTE *buff, LBA_t sector, UINT count);
int FatFsFlash_Read(SoarFatFlash *handle, BYTE *buff, LBA_t sector, UINT count);
void FatFsFlash_Sync(SoarFatFlash *handle);

LBA_t FatFsFlash_GetSectorCount(SoarFatFlash *handle);
WORD FatFsFlash_GetSectorSize(SoarFatFlash *handle);
DWORD FatFsFlash_GetBlockSize(SoarFatFlash *handle);
bool FatFsFlash_IsInitialized(SoarFatFlash *handle);

#ifdef __cplusplus
}
#endif

#endif /* FATFS_FLASH_HANDLE_H */
