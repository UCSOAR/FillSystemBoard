/**
 ********************************************************************************
 * @file    FatFsFlashHandle.h
 * @author  Jacob Plourde (Jacobplo)
 * @date    December 18, 2026
 * @brief   Used to bridge the FatFsFlash module with the diskio API in FatFs.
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

int FatFsFlash_Init(FatFsFlash *handle);
int FatFsFlash_Write(FatFsFlash *handle, const BYTE *buff, LBA_t sector, UINT count);
int FatFsFlash_Read(FatFsFlash *handle, BYTE *buff, LBA_t sector, UINT count);
void FatFsFlash_Sync(FatFsFlash *handle);

LBA_t FatFsFlash_GetSectorCount(FatFsFlash *handle);
WORD FatFsFlash_GetSectorSize(FatFsFlash *handle);
DWORD FatFsFlash_GetBlockSize(FatFsFlash *handle);

#ifdef __cplusplus
}
#endif

#endif /* FATFS_FLASH_HANDLE_H */
