#include "ff.h"
#include "diskio.h"

#include "FatFsFlashBridge.h"
#include "SoarFatFlashHandle.h"

#include <stdbool.h>

typedef struct FatFsDevice {
    SoarFatFlash *handle;
    bool configured;
    bool initialized;
} FatFsDevice;

static FatFsDevice devs[FF_VOLUMES];

int FatFsFlashBridgeConfigure(SoarFatFlash *handle, BYTE pdrv) {
    if (pdrv >= FF_VOLUMES) return -1;

    devs[pdrv].handle = handle;
    devs[pdrv].configured = true;
    devs[pdrv].initialized = 0;

    return 0;
}

DSTATUS disk_status(BYTE pdrv) {
    if (pdrv >= FF_VOLUMES) return STA_NOINIT;

    DSTATUS ret = 0x00;

    if (!devs[pdrv].initialized) {
        ret |= STA_NOINIT;
    }

    return ret;
}

DSTATUS disk_initialize(BYTE pdrv) {
    if (pdrv >= FF_VOLUMES) return STA_NOINIT;
    if (devs[pdrv].initialized) return disk_status(pdrv);

    int result = 0;

    FatFsDevice *dev = &devs[pdrv];

    if (!dev->configured) {
        result = -1;
    }

    if (result >= 0) {
        // Only initialize if the flash device hasn't already been initialized 
        // by another source.
        if (!SoarFatFlash_IsInitialized(dev->handle)) {
            result = SoarFatFlash_Init(dev->handle);
        }
    }

    if (result >= 0) {
        dev->initialized = true;
    }

    return disk_status(pdrv); 
}

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count) {
    if (pdrv >= FF_VOLUMES) return RES_PARERR;

    DRESULT ret = RES_OK;
    int result;

    FatFsDevice *dev = &devs[pdrv];  

    if (disk_status(pdrv) & STA_NOINIT) {
        ret = RES_NOTRDY;
    } 

    if (ret == RES_OK) {
        // Check the provided sector and count work
        LBA_t sector_count;
        disk_ioctl(pdrv, GET_SECTOR_COUNT, &sector_count);
        if (sector + count > sector_count) {
            ret = RES_PARERR;
        }
    }

    if (ret == RES_OK) {
        if (count == 0) {
            ret = RES_PARERR;
        }
        else {
            result = SoarFatFlash_Read(dev->handle, buff, sector, count);

            if (result < 0) {
                ret = RES_ERROR;
            }
        }
    }

    return ret;
}

#if FF_FS_READONLY == 0

DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count) {
    if (pdrv >= FF_VOLUMES) return RES_PARERR;

    DRESULT ret = RES_OK;
    int result;

    FatFsDevice *dev = &devs[pdrv];  

    if (disk_status(pdrv) & STA_NOINIT) {
        ret = RES_NOTRDY;
    } 

    if (ret == RES_OK) {
        // Check the provided sector and count work
        LBA_t sector_count;
        disk_ioctl(pdrv, GET_SECTOR_COUNT, &sector_count);
        if (sector + count > sector_count) {
            ret = RES_PARERR;
        }
    }

    if (ret == RES_OK) {
        if (count == 0) {
            ret = RES_PARERR;
        }
        else {
            result = SoarFatFlash_Write(dev->handle, (BYTE *)buff, sector, count);

            if (result < 0) {
                ret = RES_ERROR;
            }
        }
    }

    return ret;
}

#endif

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff) { 
    if (pdrv >= FF_VOLUMES) return RES_PARERR;

    DRESULT ret = RES_OK;

    FatFsDevice *dev = &devs[pdrv];

    if (disk_status(pdrv) & STA_NOINIT) {
        ret = RES_NOTRDY;
    }

    if (ret == RES_OK) {
        switch (cmd) {
            case CTRL_SYNC:
                SoarFatFlash_Sync(dev->handle);
                break;

            case GET_SECTOR_COUNT:
                *(LBA_t *)buff = SoarFatFlash_GetSectorCount(dev->handle);
                break;

            case GET_SECTOR_SIZE:
                *(WORD *)buff = SoarFatFlash_GetSectorSize(dev->handle);
                break;

            case GET_BLOCK_SIZE:
                *(DWORD *)buff = SoarFatFlash_GetEraseSize(dev->handle);
                break;

            case CTRL_TRIM:
                // Do nothing, because it is not supported.
                break;

            default:
                ret = RES_PARERR;
                break;
        }
    }

    return ret;
}
