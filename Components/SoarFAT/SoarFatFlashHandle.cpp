/**
 ********************************************************************************
 * @file    SoarFatFlashBridge.cpp
 * @author  Jacob Plourde (Jacobplo)
 * @date    December 18, 2026
 ********************************************************************************
 */

/************************************
 * INCLUDES
 ************************************/

#include "SoarFatFlash.hpp"
#include "SoarFatFlashHandle.h"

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

int SoarFatFlash_Init(SoarFatFlash *handle) {
    return handle->Init();
}

bool SoarFatFlash_IsInitialized(SoarFatFlash *handle) {
    return handle->IsInitialized();
}

int SoarFatFlash_Write(SoarFatFlash *handle, const uint8_t *data, size_t sector, size_t count) {
    return handle->Write(data, sector, count);
}

int SoarFatFlash_Read(SoarFatFlash *handle, uint8_t *data, size_t sector, size_t count) {
    return handle->Read(data, sector, count);
}

void SoarFatFlash_Sync(SoarFatFlash *handle) {
    handle->Sync();
}

size_t SoarFatFlash_GetSectorCount(SoarFatFlash *handle) {
    return handle->GetSectorCount();
}

size_t SoarFatFlash_GetSectorSize(SoarFatFlash *handle) {
    return handle->GetSectorSize();
}

size_t SoarFatFlash_GetEraseSize(SoarFatFlash *handle) {
    return handle->GetEraseSize();
}

}
