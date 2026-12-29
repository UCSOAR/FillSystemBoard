/**
 ********************************************************************************
 * @file    FlashMapTestTask.cpp
 * @author  Jacob Plourde (Jacobplo)
 * @date    November 7, 2027
 ********************************************************************************
 */

/************************************
 * INCLUDES
 ************************************/

#include "FlashMapTestTask.hpp"
#include "FlashMap.hpp"
#include "CubeDefines.hpp"
#include "SystemDefines.hpp"
#include "FlashMX66XX.hpp"
#include "FatFsFlashBridge.h"
#include "TinyUsbFlashBridge.h"

#include "tusb.h"
#include "ff.h"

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

/**
 * @brief Constructor for FlashMapTestTask
 */
FlashMapTestTask::FlashMapTestTask() : Task(TASK_FLASH_QUEUE_DEPTH_OBJS)
{
}

/**
 * @brief Initialize the FlashMapTestTask
 *        Do not modify this function aside from adding the task name
 */
void FlashMapTestTask::InitTask()
{
    // Make sure the task is not already initialized
    SOAR_ASSERT(rtTaskHandle == nullptr, "Cannot initialize watchdog task twice");

    BaseType_t rtValue =
        xTaskCreate((TaskFunction_t)FlashMapTestTask::RunTask,
            (const char*)"FlashMapTestTask",
            (uint16_t)TASK_FLASH_STACK_DEPTH_WORDS,
            (void*)this,
            (UBaseType_t)TASK_FLASH_TASK_PRIORITY,
            (TaskHandle_t*)&rtTaskHandle);

                SOAR_ASSERT(rtValue == pdPASS, "FlashMapTestTask::InitTask() - xTaskCreate() failed");
}

/**
 * @brief Instance Run loop for the Task, runs on scheduler start as long as the task is initialized.
 * @param pvParams RTOS Passed void parameters, contains a pointer to the object instance, should not be used
 */

void FlashMapTestTask::Run(void * pvParams)
{
    static FlashMX66XX& flash = FlashMX66XX::Inst();
    static FlashMap<FlashMX66XX> map(flash);

    static FATFS fs;
    static FIL fil;
    UINT bw;
    static BYTE work[FF_MAX_SS]; 
    static BYTE buf[128];

    bool format = false;
    bool read = true;
    uint16_t lba = 100;

    if (format) {
        map.Format();
    }
    else {
        //FatFsFlashBridgeConfigure(&map, 0);

        ////SOAR_PRINT("f_mkfs: %d\n", f_mkfs("", NULL, work, FF_MAX_SS));

        //SOAR_PRINT("f_mount: %d\n", f_mount(&fs, "", 1));
 
        //SOAR_PRINT("f_open: %d\n", f_open(&fil, "test2.txt", FA_CREATE_ALWAYS | FA_WRITE)); 
        //SOAR_PRINT("f_write: %d\n", f_write(&fil, "test2\n", 6, &bw));
        //SOAR_PRINT("f_printf: %d\n", f_printf(&fil, "%d * %d = %d\n", 5, 5, 5 * 5));
        //SOAR_PRINT("f_close: %d\n", f_close(&fil));
        //
        //SOAR_PRINT("f_open: %d\n", f_open(&fil, "test3.txt", FA_READ));
        //SOAR_PRINT("f_read: %d\n", f_read(&fil, buf, 128, &bw));
        //buf[bw] = 0;
        //SOAR_PRINT((char *)buf);   
        //SOAR_PRINT("f_close: %d\n", f_close(&fil));

        //SOAR_PRINT("f_unmount: %d\n", f_unmount(""));
       


        SOAR_PRINT("TinyUsbFlashBridgeConfigure: %d\n", TinyUsbFlashBridgeConfigure(&map));

        tusb_rhport_init_t dev_init = {
            .role = TUSB_ROLE_DEVICE,
            .speed = TUSB_SPEED_AUTO
        };
        SOAR_PRINT("tusb_init: %d\n", tusb_init(BOARD_TUD_RHPORT, &dev_init));

        while (1) {
            tud_task();

            tud_cdc_write_flush();
        }



        //map.Init();

        //constexpr size_t n = map.GetSectorSizeBytes();

        //static uint8_t data[n];

        //if (read) {
        //    map.Read(data, lba);

        //    size_t i = 0;
        //    while (i < n) {
        //        for (size_t j = 0; j < 32; j++) {
        //            SOAR_PRINT("%02X ", data[i++]);
        //        }
        //        SOAR_PRINT("\n");
        //    }
        //}
        //else {
        //    for (size_t i = 0; i < n; i++) {
        //        data[i] = i % 256;
        //    }
        //    map.Write(data, lba);
        //    SOAR_PRINT("Done writing\n");
        //}
    }

    while (1) {
        /* Process commands in blocking mode */
        Command cm;
        bool res = qEvtQueue->ReceiveWait(cm);
        if(res) {
            HandleCommand(cm);
        }
    }
}

/**
 * @brief Handles a command
 * @param cm Command reference to handle
 */
void FlashMapTestTask::HandleCommand(Command& cm)
{
    switch (cm.GetCommand()) {

    default:
        SOAR_PRINT("FlashMapTestTask - Received Unsupported Command {%d}\n", cm.GetCommand());
        break;
    }

    //No matter what we happens, we must reset allocated data
    cm.Reset();
}
