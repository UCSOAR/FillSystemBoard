/**
 ********************************************************************************
 * @file    SoarFatFlash.hpp
 * @author  Jacob Plourde (Jacobplo)
 * @date    December 18, 2026
 * @brief   The standard flash interface to be used with SoarFAT modules.
 ********************************************************************************
 */

#ifndef SOAR_FAT_FLASH_H
#define SOAR_FAT_FLASH_H

/************************************
 * INCLUDES
 ************************************/

#include <stdint.h>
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

class SoarFatFlash {
protected:
    size_t sector_count;
    size_t sector_size;
    size_t erase_size;

    SoarFatFlash(size_t sector_count, size_t sector_size, size_t erase_size)
        : sector_count(sector_count), sector_size(sector_size),
        erase_size(erase_size) {}

public:
    virtual ~SoarFatFlash() { }

    virtual int Init(void) = 0;
    virtual int Write(const uint8_t *data, size_t sector, size_t count) = 0;
    virtual int Read(uint8_t *data, size_t sector, size_t count) = 0;
    virtual void Sync(void) = 0;

    size_t GetSectorCount(void) const { return sector_count; }
    size_t GetSectorSize(void) const { return sector_size; }
    size_t GetEraseSize(void) const { return erase_size; }
};

/************************************
 * FUNCTION DECLARATIONS
 ************************************/

#endif /* SOAR_FAT_FLASH_H */
