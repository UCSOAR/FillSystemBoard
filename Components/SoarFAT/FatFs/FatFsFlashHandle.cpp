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
#include "FatFsFlashHandle.h"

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

int FatFsFlash_Init(FatFsFlash *handle) {
    return handle->Init();
}

int FatFsFlash_Write(FatFsFlash *handle, const BYTE *buff, LBA_t sector, UINT count) {
    return handle->Write(buff, sector, count);
}

int FatFsFlash_Read(FatFsFlash *handle, BYTE *buff, LBA_t sector, UINT count) {
    return handle->Read(buff, sector, count);
}

void FatFsFlash_Sync(FatFsFlash *handle) {
    handle->Sync();
}

LBA_t FatFsFlash_GetSectorCount(FatFsFlash *handle) {
    return handle->GetSectorCount();
}

WORD FatFsFlash_GetSectorSize(FatFsFlash *handle) {
    return handle->GetSectorSize();
}

DWORD FatFsFlash_GetBlockSize(FatFsFlash *handle) {
    return handle->GetBlockSize();
}

}
