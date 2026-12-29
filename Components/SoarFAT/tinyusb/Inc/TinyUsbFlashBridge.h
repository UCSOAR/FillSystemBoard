/**
 ********************************************************************************
 * @file    TinyUsbFlashBridge.h
 * @author  Jacob Plourde (Jacobplo)
 * @date    December 28, 2026
 * @brief   Used to bridge the SoarFatFlash interface with the tinyusb USB MSC
 *          API.
 ********************************************************************************
 */

#ifndef TINYUSB_FLASH_BRIDGE_H
#define TINYUSB_FLASH_BRIDGE_H

/************************************
 * INCLUDES
 ************************************/

#include "SoarFatFlashHandle.h"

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

/************************************
 * FUNCTION DECLARATIONS
 ************************************/

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Bridges flash device with the tinyusb USB MSC module. Initializes the device
 * if it has not yet been initialized.
 *
 * NOTE: Must be called before any tinyusb functions.
 *
 * Returns a negative -1 on failure, or 0 on success.
 */
int TinyUsbFlashBridgeConfigure(SoarFatFlash* device);

#ifdef __cplusplus
}
#endif

#endif /* TINYUSB_FLASH_BRIDGE_H */
