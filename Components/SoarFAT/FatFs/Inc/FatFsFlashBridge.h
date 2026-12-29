/**
 ********************************************************************************
 * @file    FatFsFlashBridge.h
 * @author  Jacob Plourde (Jacobplo)
 * @date    December 18, 2026
 * @brief   Provides C wrappers for the FatFsFlash C++ class for use in diskio.c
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

typedef struct SoarFatFlash SoarFatFlash;

/**
 * Bridges flash device with the internal logical drive mapping used in FatFs.
 *
 * NOTE: Must be called before the FatFs f_mount() function.
 *
 * Returns a negative -1 on failure, or 0 on success.
 */
int FatFsFlashBridgeConfigure(SoarFatFlash* device, BYTE pdrv);

#ifdef __cplusplus
}
#endif

#endif /* FATFS_FLASH_BRIDGE_H */
