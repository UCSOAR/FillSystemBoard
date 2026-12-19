/**
 ********************************************************************************
 * @file    FlashMapFatFsBridge.hpp
 * @author  Jacob Plourde (Jacobplo)
 * @date    December 18, 2026
 * @brief   This module enables compatibility between the FlashMap NOR flash
 * module and FatFs.
 ********************************************************************************
 */

#ifndef FLASH_MAP_FATFS_FLASH_H
#define FLASH_MAP_FATFS_FLASH_H

/************************************
 * INCLUDES
 ************************************/

#include "FlashMap.hpp"
#include "FatFsFlash.hpp"
#include "ff.h"

/************************************
 * MACROS AND DEFINES
 ************************************/

/************************************
 * TYPEDEFS
 ************************************/

/************************************
 * CLASS DEFINITIONS
 ************************************/

template <class F>
class FlashMapFatFsFlash: public FatFsFlash {
private:
    FlashMap<F>& dev;
public:
    FlashMapFatFsFlash(FlashMap<F> &dev)
        : FatFsFlash(dev.GetSectorCount(), dev.GetSectorSizeBytes(),
                     dev.GetSectorSizeBytes()),
        dev(dev) {}

    int Init(void) {
        dev.Init();

        return 0;
    };

    int Write(const BYTE *buff, LBA_t sector, UINT count) {
        return dev.Write(buff, sector);
    };

    int Read(BYTE *buff, LBA_t sector) {
        return dev.Read(buff, sector);
    };
};

/************************************
 * FUNCTION DECLARATIONS
 ************************************/


#endif /* FLASH_MAP_FATFS_FLASH_H */
