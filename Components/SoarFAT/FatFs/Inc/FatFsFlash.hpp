/**
 ********************************************************************************
 * @file    FatFsFlash.hpp
 * @author  Jacob Plourde (Jacobplo)
 * @date    December 18, 2026
 * @brief   This module enables compatibility between the a flash device module
 * module and FatFs.
 ********************************************************************************
 */

#ifndef FATFS_FLASH_H
#define FATFS_FLASH_H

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

class FatFsFlash {
protected:
    size_t sector_count;
    size_t sector_size;
    size_t block_size;

    FatFsFlash(size_t sector_count, size_t sector_size, size_t block_size)
        : sector_count(sector_count), sector_size(sector_size),
          block_size(block_size) {}

public:
    virtual ~FatFsFlash() { }

    virtual int Init(void) = 0;
    virtual int Write(const BYTE *buff, LBA_t sector, UINT count) = 0;
    virtual int Read(BYTE *buff, LBA_t sector) = 0;

    size_t GetSectorCount(void) const { return sector_count; }
    size_t GetSectorSize(void) const { return sector_size; }
    size_t GetBlockSize(void) const { return block_size; }
};

/************************************
 * FUNCTION DECLARATIONS
 ************************************/

#endif /* FATFS_FLASH_H */
