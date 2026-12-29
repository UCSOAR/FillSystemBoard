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
#include "SoarFatFlash.hpp"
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

int FatFsFlash_Init(SoarFatFlash *handle) {
    return handle->Init();
}

bool FatFsFlash_IsInitialized(SoarFatFlash *handle) {
    return handle->IsInitialized();
}

int FatFsFlash_Write(SoarFatFlash *handle, const BYTE *buff, LBA_t sector, UINT count) {
    return handle->Write(buff, sector, count);
}

int FatFsFlash_Read(SoarFatFlash *handle, BYTE *buff, LBA_t sector, UINT count) {
    return handle->Read(buff, sector, count);
}

void FatFsFlash_Sync(SoarFatFlash *handle) {
    handle->Sync();
}

LBA_t FatFsFlash_GetSectorCount(SoarFatFlash *handle) {
    return handle->GetSectorCount();
}

WORD FatFsFlash_GetSectorSize(SoarFatFlash *handle) {
    return handle->GetSectorSize();
}

DWORD FatFsFlash_GetBlockSize(SoarFatFlash *handle) {
    return handle->GetEraseSize();
}

}
