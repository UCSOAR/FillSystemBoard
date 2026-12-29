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
    /**
     * The number of readable/writable sectors on the flash device.
     */
    size_t sector_count;

    /**
     * The size of a (logical) sector on the flash device, in bytes.
     */
    size_t sector_size;

    /**
     * The number of sectors that are erased at a time when an erase operation
     * occurs.
     */
    size_t erase_size;

    /**
     * Stores the initialization state of the device.
     */
    bool initialized;

    SoarFatFlash(size_t sector_count, size_t sector_size, size_t erase_size)
        : sector_count(sector_count), sector_size(sector_size),
        erase_size(erase_size), initialized(false) {}

public:
    virtual ~SoarFatFlash() { }

    /**
     * Initializes the flash device. Expects InitSpecfic to be 
     *
     * Returns -1 on failure, or 0 on success.
     */
    int Init(void) {
        if (initialized) return -1;

        int ret = InitSpecific();
        if (ret >= 0) initialized = true;

        return ret;
    };

    /**
     * Writes the contents of data to the given (logical) sectors. It is expected that data
     * has a size equal to the return value of GetSectorSize() times count
     *
     * Returns 0 on success, or -1 on failure.
     */
    virtual int Write(const uint8_t *data, size_t sector, size_t count) = 0;

    /**
     * Reads the contents of the given (logical) sectors into data. It is expected that data
     * has a size equal to the return value of GetSectorSize() times count.
     *
     * Returns 0 on success, or -1 on failure.
     */
    virtual int Read(uint8_t *data, size_t sector, size_t count) = 0;

    /**
     * Busy-waits until the flash device has finished a write/erase operation
     * and can be issued another write/erase.
     */
    virtual void Sync(void) = 0;

    size_t GetSectorCount(void) const { return sector_count; }
    size_t GetSectorSize(void) const { return sector_size; }
    size_t GetEraseSize(void) const { return erase_size; }
    bool IsInitialized(void) const { return initialized; }

private:
    /**
     * This is the initialization code specific to the flash device.
     *
     * Returns 0 on success, or -1 on failure.
     */
    virtual int InitSpecific(void) = 0;
};

/************************************
 * FUNCTION DECLARATIONS
 ************************************/

#endif /* SOAR_FAT_FLASH_H */
