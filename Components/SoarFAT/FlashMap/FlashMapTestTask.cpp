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
#include "CubeDefines.hpp"
#include "FlashMap.hpp"

#include "FlashMX66XX.hpp"
#include "FlashMapFatFsFlash.hpp"
#include "FatFsFlashBridge.h"
#include "ff.h"
#include "diskio.h"
#include "SystemDefines.hpp"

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
    static FlashMapFatFsFlash<FlashMX66XX> fatfs(map);
    static FATFS fs;
    static FIL fil;
    FRESULT res;
    UINT bw;
    static BYTE work[FF_MAX_SS]; 
    static BYTE buff[FF_MAX_SS];

    bool format = false;
    bool read = true;
    uint16_t lba = 100;

    if (format) {
        map.Format();
    }
    else {
        FatFsFlashBridgeConfigure(&fatfs, 0);
        SOAR_PRINT("FatFs start\n");

        //static BYTE wbuf[4096], rbuf[4096];
        //for (int i = 0; i < 4096; i++) wbuf[i] = (BYTE)(i * 7 + 1);

        //DSTATUS s = disk_initialize(0);
        //SOAR_PRINT("init status=%d\n", s);
        //DRESULT w = disk_write(0, wbuf, 100, 1);
        //DRESULT r = disk_read(0, rbuf, 100, 1);
        //SOAR_PRINT("w=%d r=%d match=%d\n", w, r, memcmp(wbuf, rbuf, 4096) == 0);

        //SOAR_PRINT("first bytes: %02X %02X %02X %02X\n", rbuf[0], rbuf[1], rbuf[2], rbuf[3]);
        //int first_diff = -1;
        //for (int i = 0; i < 4096; i++) if (rbuf[i] != wbuf[i]) { first_diff = i; break; }
        //SOAR_PRINT("first_diff=%d\n", first_diff);

        res = f_mkfs("", NULL, work, FF_MAX_SS);
        if (res) SOAR_PRINT("f_mkfs err: %d\n", res);
        else SOAR_PRINT("f_mkfs done\n", res);

        res = f_mount(&fs, "", 1);
        if (res) SOAR_PRINT("f_mount err: %d\n", res);
        else SOAR_PRINT("f_mount done\n");

        res = f_open(&fil, "test.txt", FA_CREATE_NEW | FA_WRITE);
        if (res) SOAR_PRINT("f_open err: %d\n", res);
        else SOAR_PRINT("f_open done\n");

        res = f_write(&fil, "Plest\n", 6, &bw);
        if (res) SOAR_PRINT("f_write err: %d\n", res);
        else SOAR_PRINT("f_write done\n");

        f_close(&fil);
        SOAR_PRINT("f_close done\n");

        res = f_open(&fil, "test.txt", FA_READ);
        if (res) SOAR_PRINT("f_open err: %d\n", res);
        else SOAR_PRINT("f_open done\n");

        res = f_read(&fil, buff, 6, &bw);
        buff[6] = 0;
        if (res) SOAR_PRINT("f_read err: %d\n", res);
        else SOAR_PRINT("f_read done: %s\n", buff); 

        f_unmount("");
        SOAR_PRINT("f_unmount done\n");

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
