/**
 ********************************************************************************
 * @file    FatFsFlashBridge.h
 * @author  Jacob Plourde (Jacobplo)
 * @date    December 18, 2026
 * @brief   Used to bridge the FatFsFlash module with the diskio API in FatFs.
 * Provides C wrappers for the FatFsFlash C++ class for use in diskio.c
 ********************************************************************************
 */

#ifndef FATFS_FLASH_BRIDGE_H
#define FATFS_FLASH_BRIDGE_H

/************************************
 * INCLUDES
 ************************************/

#include "ff.h"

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

typedef void * FatFsFlashHandle;

int FatFsFlash_Init(FatFsFlashHandle handle);
int FatFsFlash_Write(FatFsFlashHandle handle, const BYTE *buff, LBA_t sector, UINT count);
int FatFsFlash_Read(FatFsFlashHandle handle, BYTE *buff, LBA_t sector);

size_t FatFsFlash_GetSectorCount(FatFsFlashHandle handle);
size_t FatFsFlash_GetSectorSize(FatFsFlashHandle handle);
size_t FatFsFlash_GetBlockSize(FatFsFlashHandle handle);

/**
 * Bridges flash device with the internal logical drive mapping used in FatFs.
 *
 * NOTE: Must be called before the FatFs f_mount() function.
 *
 * Returns a negative -1 on failure, or 0 on success.
 */
int FatFsFlashBridgeConfigure(FatFsFlashHandle handle, BYTE pdrv);

#ifdef __cplusplus
}
#endif

#endif /* FATFS_FLASH_BRIDGE_H */
