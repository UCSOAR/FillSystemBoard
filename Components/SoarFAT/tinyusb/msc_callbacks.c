#include "tusb.h"
#include "TinyUsbFlashBridge.h"
#include "SoarFatFlashHandle.h"

#include "main.h"
#include "stm32h7xx_hal_cortex.h"

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>


static SoarFatFlash *handle;
static bool ejected = false;

int TinyUsbFlashBridgeConfigure(SoarFatFlash* device) {
    handle = device;

    HAL_NVIC_SetPriority(OTG_FS_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(OTG_FS_IRQn);

    RCC_PeriphCLKInitTypeDef usb_clk = {0};
    usb_clk.PeriphClockSelection = RCC_PERIPHCLK_USB;
    usb_clk.UsbClockSelection    = RCC_USBCLKSOURCE_HSI48;
    if (HAL_RCCEx_PeriphCLKConfig(&usb_clk) != HAL_OK) {
        Error_Handler();
    }

    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin       = GPIO_PIN_11 | GPIO_PIN_12;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF10_OTG1_FS;
    HAL_GPIO_Init(GPIOA, &gpio);

    // USB regulator / voltage detector
    HAL_PWREx_EnableUSBVoltageDetector();

    // Bus clock for the OTG_FS core
    __HAL_RCC_USB_OTG_FS_CLK_ENABLE();

    int ret = 0;

    if (!SoarFatFlash_IsInitialized(handle)) {
        ret = SoarFatFlash_Init(handle);
    }

    if (CFG_TUD_MSC_EP_BUFSIZE != SoarFatFlash_GetSectorSize(handle)) {
        return -1;
    }

    return ret;
}

// Invoked when received SCSI_CMD_INQUIRY, v2 with full inquiry response
// Some inquiry_resp's fields are already filled with default values, application can update them
// Return length of inquiry response, typically sizeof(scsi_inquiry_resp_t) (36 bytes), can be longer if included vendor data.
uint32_t tud_msc_inquiry2_cb(uint8_t lun, scsi_inquiry_resp_t* inquiry_resp, uint32_t bufsize) {
    (void) lun;
    (void) bufsize;
    const char vid[] = "TinyUSB";
    const char pid[] = "Mass Storage";
    const char rev[] = "1.0";

    strncpy((char*) inquiry_resp->vendor_id, vid, 8);
    strncpy((char*) inquiry_resp->product_id, pid, 16);
    strncpy((char*) inquiry_resp->product_rev, rev, 4);

    return sizeof(scsi_inquiry_resp_t);
}

// Invoked when received Test Unit Ready command.
// return true allowing host to read/write this LUN e.g SD card inserted
bool tud_msc_test_unit_ready_cb(uint8_t lun) {
    (void) lun;

    // RAM disk is ready until ejected
    if (ejected) {
        // Additional Sense 3A-00 is MEDIUM NOT PRESENT
        tud_msc_set_sense(lun, SCSI_SENSE_NOT_READY, SCSI_ASC_MEDIUM_NOT_PRESENT, SCSI_ASCQ_MEDIUM_NOT_PRESENT);
        return false;
    }

    return true;
}

// Invoked when received SCSI_CMD_READ_CAPACITY_10 and SCSI_CMD_READ_FORMAT_CAPACITY to determine the disk size
// Application update block count and block size
void tud_msc_capacity_cb(uint8_t lun, uint32_t* block_count, uint16_t* block_size) {
    (void) lun;
    *block_count = SoarFatFlash_GetSectorCount(handle);
    *block_size  = SoarFatFlash_GetSectorSize(handle);
}

// Invoked when received Start Stop Unit command
// - Start = 0 : stopped power mode, if load_eject = 1 : unload disk storage
// - Start = 1 : active mode, if load_eject = 1 : load disk storage
bool tud_msc_start_stop_cb(uint8_t lun, uint8_t power_condition, bool start, bool load_eject) {
    (void) lun;
    (void) power_condition;

    if (load_eject) {
        if (start) {
            // load disk storage
        } else {
            // unload disk storage
            ejected = true;
        }
    }

    return true;
}

// Callback invoked when received READ10 command.
// Copy disk's data to buffer (up to bufsize) and return number of copied bytes.
int32_t tud_msc_read10_cb(uint8_t lun, uint32_t lba, uint32_t offset, void* buffer, uint32_t bufsize) {
    (void) lun;

    int32_t ret;

    // out of ramdisk
    if (lba >= SoarFatFlash_GetSectorCount(handle)) {
        return TUD_MSC_RET_ERROR;
    }

    // Check for overflow of offset + bufsize
    if (lba * SoarFatFlash_GetSectorSize(handle) + offset + bufsize > SoarFatFlash_GetSectorCount(handle) * SoarFatFlash_GetSectorSize(handle)) {
        return TUD_MSC_RET_ERROR;
    }

    int res = SoarFatFlash_Read(handle, buffer, lba, 1);

    if (res < 0) {
        ret = TUD_MSC_RET_ERROR;
    }
    else {
        ret = bufsize;
    }

    return ret;
}

bool tud_msc_is_writable_cb (uint8_t lun) {
    (void) lun;

#ifdef CFG_EXAMPLE_MSC_READONLY
    return false;
#else
    return true;
#endif
}

// Callback invoked when received WRITE10 command.
// Process data in buffer to disk's storage and return number of written bytes
int32_t tud_msc_write10_cb(uint8_t lun, uint32_t lba, uint32_t offset, uint8_t* buffer, uint32_t bufsize) {
    int32_t ret;

    // out of ramdisk
    if (lba >= SoarFatFlash_GetSectorCount(handle)) {
        return TUD_MSC_RET_ERROR;
    }

    // Check for overflow of offset + bufsize
    if (lba * SoarFatFlash_GetSectorSize(handle) + offset + bufsize > SoarFatFlash_GetSectorCount(handle) * SoarFatFlash_GetSectorSize(handle)) {
        return TUD_MSC_RET_ERROR;
    }

#ifdef CFG_EXAMPLE_MSC_READONLY
    (void) lun;
    (void) buffer;
    return bufsize;
#else
    int32_t res = SoarFatFlash_Write(handle, buffer, lba, 1);

    if (res < 0) {
        ret = TUD_MSC_RET_ERROR;
    }
    else {
        ret = bufsize;
    }

    return ret;
#endif
}

// Callback invoked when received an SCSI command not in built-in list below
// - READ_CAPACITY10, READ_FORMAT_CAPACITY, INQUIRY, MODE_SENSE6, REQUEST_SENSE
// - READ10 and WRITE10 has their own callbacks
int32_t tud_msc_scsi_cb (uint8_t lun, uint8_t const scsi_cmd[16], void* buffer, uint16_t bufsize) {
    (void) lun;
    (void) scsi_cmd;
    (void) buffer;
    (void) bufsize;

    // currently no other commands are supported

    // Set Sense = Invalid Command Operation
    (void) tud_msc_set_sense(lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x20, 0x00);

    return -1; // stall/failed command request;
}
