/**
 ********************************************************************************
 * @file    FatFsFlashBridge.cpp
 * @author  Jacob Plourde (Jacobplo)
 * @date    December 18, 2026
 ********************************************************************************
 */

/************************************
 * INCLUDES
 ************************************/

#include "ff.h"
#include "FatFsFlash.hpp"
#include "FatFsFlashBridge.h"

#include <stddef.h>

/************************************
 * PRIVATE MACROS AND DEFINES
 ************************************/

/************************************
 * VARIABLES
 ************************************/

/************************************
 * FUNCTION DECLARATIONS
 ************************************/

/************************************
 * FUNCTION DEFINITIONS
 ************************************/

extern "C" {

int FatFsFlash_Init(FatFsFlashHandle handle) {
    return ((FatFsFlash *)handle)->Init();
}

int FatFsFlash_Write(FatFsFlashHandle handle, const BYTE *buff, LBA_t sector, UINT count) {
    return ((FatFsFlash *)handle)->Write(buff, sector, count);
}

int FatFsFlash_Read(FatFsFlashHandle handle, BYTE *buff, LBA_t sector) {
    return ((FatFsFlash *)handle)->Read(buff, sector);
}

size_t FatFsFlash_GetSectorCount(FatFsFlashHandle handle) {
    return ((FatFsFlash *)handle)->GetSectorCount();
}

size_t FatFsFlash_GetSectorSize(FatFsFlashHandle handle) {
    return ((FatFsFlash *)handle)->GetSectorSize();
}

size_t FatFsFlash_GetBlockSize(FatFsFlashHandle handle) {
    return ((FatFsFlash *)handle)->GetBlockSize();
}

}
