/**
 ********************************************************************************
 * @file    FlashMap.ipp
 * @author  Jacob Plourde (Jacobplo)
 * @date    October 24, 2026
 ********************************************************************************
 */

/************************************
 * INCLUDES
 ************************************/

#include "FlashMap.hpp"
#include "CRC8.hpp"

#include "CubeDefines.hpp"
#include "stm32h7xx_hal.h"

#include <cstring>
#include <stdint.h>
#include <stdio.h>

/************************************
 * PRIVATE MACROS AND DEFINES
 ************************************/

/************************************
 * VARIABLES
 ************************************/

/************************************
 * FUNCTION DECLARATIONS
 ************************************/

static inline uint8_t *BufPut(uint8_t *buf, void *src, size_t n);
#define BufPush(buf, src) BufPut((buf), (void *)&(src), sizeof(src))

static inline uint8_t *BufGet(uint8_t *buf, void *dest, size_t n);
#define BufPop(buf, dest) BufGet((buf), (void *)&(dest), sizeof(dest))

/************************************
 * FUNCTION DEFINITIONS
 ************************************/

template <class F>
int FlashMap<F>::InitSpecific(void) {
    initialized = false;

    if (dev.Init() < 0) {
        SOAR_PRINT("FlashMap::InitFlash() - init failed\n");
        return -1;
    }

    // Read Sector 0 and confirm contents are as expected
    if (!IsValid()) {
      SOAR_PRINT("FlashMap::Init() - Unrecognized flash format. Call the "
                 "Format() method once before initalizing\n");
      return -1;
    };

    LoadMap();
    LoadFromLogs();

    //dev.Read(buf, LOG_SECTOR_OFFSET, 0, F::SECTOR_SIZE_BYTES);
    //PrintBuf();

    initialized = true;
    return 0;
}

template <class F>
void FlashMap<F>::Format(void) {
    if (dev.Init() < 0) {
        SOAR_PRINT("FlashMap::Format() - init failed\n");
        return;
    }

    EraseChip();

    uint8_t num_maps = static_cast<uint8_t>(MapLabel::NumMaps);

    // Write static metadata to physical sector 0 of the flash for verification.
    uint8_t *ptr = buf;
    ptr = BufPush(ptr, MAGIC_NUMBER);
    ptr = BufPush(ptr, NUM_PHYSICAL_SECTORS);
    ptr = BufPush(ptr, num_maps);
    ptr = BufPush(ptr, NUM_SECTORS_PER_MAP);
    ptr = BufPush(ptr, NUM_LOG_SECTORS);
    ptr = BufPush(ptr, NUM_DATA_SECTORS_PHYSICAL);
    ptr = BufPush(ptr, NUM_OVERPROVISIONED_SECTORS);

    uint8_t crc = CRC8(buf, ptr - buf);
    BufPush(ptr, crc);

    SOAR_PRINT("FlashMap::Format() - Writing sector 0\n");
    dev.Write(buf, 0, 0, F::SECTOR_SIZE_BYTES);
    SOAR_PRINT("FlashMap::Format() - Finished writing sector 0\n");

    // Write base metadata the the map sector
    SOAR_PRINT("FlashMap::Format() - Writing map metadata\n");
    WriteInitialMap(MapLabel::MapA);
    WriteInitialMap(MapLabel::MapB);
    SOAR_PRINT("FlashMap::Format() - Finished writing map metadata\n");
    SOAR_PRINT("FlashMap::Format() - Finished formatting\n");
}

template <class F>
bool FlashMap<F>::IsValid(void) {
    //for (size_t i = 0; i < 2 * NUM_SECTORS_PER_MAP + 1; i++) {
    //    dev.Read(buf, i, 0, F::SECTOR_SIZE_BYTES); 
    //    PrintBuf();
    //}
    dev.Read(buf, 0, 0, F::SECTOR_SIZE_BYTES);
    //PrintBuf();

    uint32_t read_magic_number = (buf[3] << 24) |
                                 (buf[2] << 16) |
                                 (buf[1] << 8)  |
                                 (buf[0]);

    uint8_t read_crc = buf[25];
    uint8_t calculated_crc = CRC8(buf, 25);

    //SOAR_PRINT("NUM_DATA_SECTORS_LOGICAL: %d\n", NUM_DATA_SECTORS_LOGICAL);
    //SOAR_PRINT("NUM_SECTORS_PER_MAP: %d\n", NUM_SECTORS_PER_MAP);
    //SOAR_PRINT("Read CRC: %02X\n", read_crc);
    //SOAR_PRINT("Calculated CRC: %02X\n", calculated_crc);

    if ((read_magic_number != MAGIC_NUMBER) || (read_crc != calculated_crc)) {
        return false;
    }

    return true;
}

template <class F>
int FlashMap<F>::WriteSingle(const uint8_t *data, size_t sector) {
    uint16_t seq_head = sector_seq.Peek();

    // If the next physical sector in sequence is not free, its data must be
    // relocated to the first free sector in queue.
    if (is_free.Get(seq_head) == 0) {
        size_t first_free_idx = FindFirstFreeSector();
        uint16_t first_free = sector_seq[first_free_idx];

        // Create the log entries before making any operations.
        LogEntry relocate_write_entry = { .type = LogType::Write };
        uint16_t logical = FindLogicalSector(seq_head);
        memcpy(&relocate_write_entry.bytes[0], &logical, 2);
        memcpy(&relocate_write_entry.bytes[2], &first_free, 2);

        LogEntry relocate_erase_entry = { .type = LogType::Erase };
        memcpy(&relocate_erase_entry.bytes[0], &seq_head, 2);

        is_free.Reset(first_free);

        // Read current sequence head into buf.
        ReadDataSector(buf, seq_head);

        // Append the log before the write to ensure all write are logged. If a
        // sector is incorrectly labelled as not free, it will just be erased
        // again, so that case is safe.
        AppendLog(&relocate_write_entry);

        // Write data to the newly found location
        WriteDataSector(buf, first_free);

        physical_sector[logical] = first_free;

        // Erase old sequence head data
        EraseDataSector(seq_head);

        // Append the erase log after the erase to ensure that the sector is
        // only labelled free after it is actually free.
        AppendLog(&relocate_erase_entry);

        is_free.Set(seq_head);
    }

    uint16_t cur_physical = physical_sector[sector];
    uint16_t new_physical = sector_seq.Peek(); 

    LogEntry entry_write = { .type = LogType::Write };
    memcpy(&entry_write.bytes[0], &sector, 2);
    memcpy(&entry_write.bytes[2], &new_physical, 2);

    // If this isn't the first time the logical sector was mapped, erase the
    // previous sector.
    LogEntry entry_erase;
    if (cur_physical != 0xFFFF) {
        entry_erase = { .type = LogType::Erase };
        memcpy(&entry_erase.bytes[0], &cur_physical, 2);
        is_stale.Set(cur_physical);
    } 

    is_free.Reset(new_physical);

    AppendLog(&entry_write);

    WriteDataSector(data, new_physical);

    physical_sector[sector] = new_physical;
    sector_seq.Enqueue(sector_seq.Dequeue());

    if (cur_physical != 0xFFFF) {
        EraseDataSector(cur_physical);

        AppendLog(&entry_erase);

        is_free.Set(cur_physical);
        is_stale.Reset(cur_physical);
    }

    return 0;
}

template <class F>
int FlashMap<F>::Write(const uint8_t *data, size_t sector, size_t count) {
    if (!initialized) return -1;
    if (sector + count >= NUM_DATA_SECTORS_LOGICAL) return -1;

    int ret = 0;

    for (size_t i = 0; i < count; i++) {
        ret = WriteSingle(data + F::SECTOR_SIZE_BYTES * i, sector + i);
        if (ret < 0) break;
    }

    return ret;
}

template <class F>
int FlashMap<F>::ReadSingle(uint8_t *data, size_t sector) {
    uint16_t physical = physical_sector[sector];

    // Returns all 1's (erased state) if the sector has not been written to
    // yet.
    if (physical == 0xFFFF) {
        memset(data, 0xFF, F::SECTOR_SIZE_BYTES);
        return 0;
    }

    ReadDataSector(data, physical);

    return 0;
}

template <class F>
int FlashMap<F>::Read(uint8_t *data, size_t sector, size_t count) {
    if (!initialized) return -1;
    if (sector + count >= NUM_DATA_SECTORS_LOGICAL) return -1;

    int ret = 0;

    for (size_t i = 0; i < count; i++) {
        ret = ReadSingle(data + F::SECTOR_SIZE_BYTES * i, sector + i);
        if (ret < 0) break;
    }

    return ret;
}

template <class F>
bool FlashMap<F>::IsBusy(void) const {
    return dev.IsBusy();
};

template <class F>
void FlashMap<F>::Sync(void) {
    while (IsBusy()) (void)0;
}

template <class F>
void FlashMap<F>::EraseChip(void) {
    SOAR_PRINT("FlashMap::EraseChip() - Chip erase started\n");
    dev.EraseChip();
    SOAR_PRINT("FlashMap::EraseChip() - Chip erase finished\n");
}

template <class F>
void FlashMap<F>::WriteInitialMap(MapLabel map) {
    size_t write_sector = MapOffset(map);

    uint16_t u16;
    uint32_t u32;
    uint8_t *ptr = buf;

// Writes the buffer to flash when it is full
#define check_and_flush_buf(size) do {                                  \
    if (static_cast<size_t>(ptr - buf) + size > F::SECTOR_SIZE_BYTES) { \
        dev.Write(buf, write_sector++, 0, F::SECTOR_SIZE_BYTES);        \
        ptr = buf;                                                      \
    }                                                                   \
} while (0)
   
    // Write initial map sequence number
    u32 = static_cast<uint32_t>(map);
    ptr = BufPush(ptr, u32);

    // Write logical to physical sector mappings to all 1's by default, meaning
    // no mapping.
    u16 = 0xFFFF;
    for (size_t i = 0; i < NUM_DATA_SECTORS_LOGICAL; i++) { 
        check_and_flush_buf(16);

        ptr = BufPush(ptr, u16);
    }

    // Mark all data sectors free
    u32 = 0xFFFFFFFF;
    for (size_t i = 0; i < is_free.BackingArraySize(); i++) {
        check_and_flush_buf(32);

        ptr = BufPush(ptr, u32);
    }

    // Mark data sectors not stale.
    u32 = 0;
    for (size_t i = 0; i < is_stale.BackingArraySize(); i++) {
        check_and_flush_buf(32);

        ptr = BufPush(ptr, u32);
    }

    // Write sector initial sector queue
    for (u16 = 0; u16 < NUM_DATA_SECTORS_PHYSICAL; u16++) {
        check_and_flush_buf(16);

        ptr = BufPush(ptr, u16);
    }

    // Write remaining data.
    if (ptr - buf > 0) {
       dev.Write(buf, write_sector++, 0, ptr - buf); 
    }

#undef check_and_flush_buf
}

template <class F>
void FlashMap<F>::CommitToMap(void) {
    // Get the sequence number of the current map.
    uint32_t cur_seq;
    dev.Read((uint8_t *)&cur_seq, MapOffset(cur_map), 0, sizeof(cur_seq));
    uint32_t new_seq = cur_seq + 1;

    // Get the new map and erase it
    cur_map = cur_map == MapLabel::MapA ? MapLabel::MapB : MapLabel::MapA;
    size_t cur_map_offset = MapOffset(cur_map);
    for (size_t i = 0; i < NUM_SECTORS_PER_MAP; i++) {
        dev.EraseSector(cur_map_offset + i);
    }

    // Erase and commit to the map not currently being used.
    size_t write_sector = MapOffset(cur_map);

    uint32_t u32;
    uint8_t *ptr = buf;

// Writes the buffer to flash when it is full
#define check_and_flush_buf(size) do {                                  \
    if (static_cast<size_t>(ptr - buf) + size > F::SECTOR_SIZE_BYTES) { \
        dev.Write(buf, write_sector++, 0, F::SECTOR_SIZE_BYTES);        \
        ptr = buf;                                                      \
    }                                                                   \
} while (0)
   
    // Write the map sequence number to all 1's initially so that it can be 
    // overwritten after the map is committed.
    u32 = 0xFFFFFFFF;
    ptr = BufPush(ptr, u32);

    // Write logical to physical sector mappings.
    for (size_t i = 0; i < NUM_DATA_SECTORS_LOGICAL; i++) { 
        check_and_flush_buf(16);

        ptr = BufPush(ptr, physical_sector[i]);
    }

    // Write free sector flags
    for (size_t i = 0; i < is_free.BackingArraySize(); i++) {
        check_and_flush_buf(32);

        u32 = is_free.BackingArrayGetByte(i);
        ptr = BufPush(ptr, u32);
    }

    // Mark stale sector flags
    for (size_t i = 0; i < is_stale.BackingArraySize(); i++) {
        check_and_flush_buf(32);

        u32 = is_stale.BackingArrayGetByte(i);
        ptr = BufPush(ptr, u32);
    }

    // Write the sector sequence queue
    for (size_t i = 0; i < NUM_DATA_SECTORS_PHYSICAL; i++) {
        check_and_flush_buf(16);

        ptr = BufPush(ptr, sector_seq[i]);
    }

    // Write remaining data.
    if (ptr - buf > 0) {
       dev.Write(buf, write_sector++, 0, ptr - buf); 
    }

    // Finally write the new sequence number
    dev.Write((uint8_t *)&new_seq, MapOffset(cur_map), 0, sizeof(new_seq));

#undef check_and_flush_buf
}

template <class F>
void FlashMap<F>::LoadMap(void) {
    uint32_t mapA_seq;
    uint32_t mapB_seq;
    dev.Read((uint8_t *)&mapA_seq, MapOffset(MapLabel::MapA), 0, sizeof(mapA_seq));
    dev.Read((uint8_t *)&mapB_seq, MapOffset(MapLabel::MapB), 0, sizeof(mapB_seq));

    // Determine which version of the metadata is active
    if (mapA_seq > mapB_seq && mapA_seq != 0xFFFFFFFF) {
        cur_map = MapLabel::MapA;
    }
    else if (mapB_seq != 0xFFFFFFFF) {
        cur_map = MapLabel::MapB;
    }
    else {
        SOAR_PRINT("FlashMap::LoadMap() - Map data corrupted.\n");
        return;
    }

    size_t read_sector = MapOffset(cur_map);

    // Read initial sector.
    dev.Read(buf, read_sector++, 0, F::SECTOR_SIZE_BYTES);

    uint16_t u16;
    uint32_t u32;
    uint8_t *ptr = buf;

// Checks if new data needs to be read from flash into the buffer.
#define check_and_populate_buf(size) do {                               \
    if (static_cast<size_t>(ptr - buf) + size > F::SECTOR_SIZE_BYTES) { \
        dev.Read(buf, read_sector++, 0, F::SECTOR_SIZE_BYTES);          \
        ptr = buf;                                                      \
    }                                                                   \
} while (0)

    // Discard the map sequence number
    ptr = BufPop(ptr, u32);

    // Read logical to physical sector mapping
    for (size_t i = 0; i < NUM_DATA_SECTORS_LOGICAL; i++) {
        check_and_populate_buf(16);

        ptr = BufPop(ptr, u16);
        physical_sector[i] = u16;
    }

    // Read free state of all physical sectors
    for (size_t i = 0; i < is_free.BackingArraySize(); i++) {
        check_and_populate_buf(32);

        ptr = BufPop(ptr, u32);
        is_free.BackingArraySetByte(i, u32);
    }

    // Read stale state of all physical sectors
    for (size_t i = 0; i < is_stale.BackingArraySize(); i++) {
        check_and_populate_buf(32);

        ptr = BufPop(ptr, u32);
        is_stale.BackingArraySetByte(i, u32);
    }

    // Read physical sector sequence queue
    for (size_t i = 0; i < NUM_DATA_SECTORS_PHYSICAL; i++) {
        check_and_populate_buf(16);

        ptr = BufPop(ptr, u16);
        sector_seq.Enqueue(u16);
    }

#undef check_and_populate_buf
}

template <class F>
void FlashMap<F>::LoadFromLogs(void) {
    size_t read_sector = LOG_SECTOR_OFFSET;
    uint8_t *ptr = buf;

// Checks if new data needs to be read from flash into the buffer.
#define check_and_populate_buf() do {                                               \
    if (static_cast<size_t>(ptr - buf) + sizeof(LogEntry) > F::SECTOR_SIZE_BYTES) { \
        dev.Read(buf, read_sector++, 0, F::SECTOR_SIZE_BYTES);                      \
        ptr = buf;                                                                  \
    }                                                                               \
} while (0)

    // Read initial sector.
    dev.Read(buf, read_sector++, 0, F::SECTOR_SIZE_BYTES);

    LogEntry entry;
    do { 
        check_and_populate_buf();

        // Checks if the log entry is in a reset state (all 1's), indicating
        // that there are no more logs.
        bool end_reached = true;
        for (size_t i = 0; i < sizeof(LogEntry); i++) {
            if (ptr[i] != 0xFF) {
                end_reached = false;
                break;
            }
        }
        if (end_reached) goto cleanup;

        memcpy(&entry, ptr, sizeof(LogEntry));

        // Check log CRC
        uint8_t calculated_crc = CRC8(ptr, sizeof(LogEntry) - 1);
        if (calculated_crc != entry.crc) {
            SOAR_PRINT("FlashMap::LoadFromLogs() - Corrupt log entry found: invalid CRC\n");
            goto cleanup;
        }

        // Perform actions with the entry
        switch (entry.type) {
            case LogType::Write: {
                uint16_t logical;
                uint16_t new_physical;
                memcpy(&logical, &entry.bytes[0], 2);
                memcpy(&new_physical, &entry.bytes[2], 2);

                uint16_t cur_physical = physical_sector[logical];

                uint16_t seq_head = sector_seq.Peek();

                // A written sector should always be the sector that appears
                // logically next in order unless that sector was full and
                // needed to be relocated.
                if (new_physical != seq_head) {
                    int32_t next_free_idx = FindFirstFreeSector();

                    // Find where the sector was relocated to.
                    if (next_free_idx >= 0) {
                        uint32_t next_free = is_free.Get(next_free_idx);

                        if (new_physical != next_free) {
                            SOAR_PRINT("FlashMap::LoadFromLogs() - Sector written out of sequence\n");
                            goto cleanup;
                        }
                        
                        is_free.Reset(next_free);
                        UpdateLogicalSectorReference(seq_head, next_free);
                    }
                    else {
                        SOAR_PRINT("FlashMap::LoadFromLogs() - Sector written when the chip was full?\n");
                        goto cleanup;
                    }
                }

                // The sector is in sequence, so this is a regular write.
                else {
                    // Check if this is the first time the logical sector has been mapped.
                    if (cur_physical != 0xFFFF) {
                        is_stale.Set(cur_physical);
                    }

                    is_free.Reset(new_physical);
                    physical_sector[logical] = new_physical;
                    sector_seq.Enqueue(sector_seq.Dequeue());
                }
 
                break;
            }

            case LogType::Erase: {
                uint16_t physical;
                memcpy(&physical, &entry.bytes[0], 2);

                is_stale.Reset(physical);
                is_free.Set(physical);
                break;
            }

            default:
                SOAR_PRINT("FlashMap::LoadFromLogs() - Corrupt log entry found: invalid log type\n");
                goto cleanup;
        }
        
        log_idx = (log_idx + 1) % (NUM_LOG_SECTORS * F::SECTOR_SIZE_BYTES / sizeof(LogEntry));
        
        ptr += sizeof(LogEntry);
    } while (1);

cleanup:;

#undef check_and_flush_buf
}

template <class F>
void FlashMap<F>::WriteDataSector(const uint8_t *data, uint16_t sector_address) {
    dev.Write(data, sector_address + DATA_SECTOR_OFFSET, 0, F::SECTOR_SIZE_BYTES);
}

template <class F>
void FlashMap<F>::ReadDataSector(uint8_t *data, uint16_t sector_address) const {
    dev.Read(data, sector_address + DATA_SECTOR_OFFSET, 0, F::SECTOR_SIZE_BYTES);
}

template <class F>
void FlashMap<F>::EraseDataSector(uint16_t sector_address) {
    dev.EraseSector(sector_address + DATA_SECTOR_OFFSET);
}

template <class F>
void FlashMap<F>::AppendLog(LogEntry *entry) { 
    size_t cur_bytes = log_idx * sizeof(LogEntry);

    size_t sector_address = LOG_SECTOR_OFFSET + cur_bytes / F::SECTOR_SIZE_BYTES;
    size_t byte_offset = cur_bytes % F::SECTOR_SIZE_BYTES;

    uint16_t next_log_idx = (log_idx + 1) % (NUM_LOG_SECTORS * F::SECTOR_SIZE_BYTES / sizeof(LogEntry));

    // Commit state to the map when the log sectors are full.
    if (log_idx == 0) {
        CommitToMap();
        
        if (!IsErasedState(LOG_SECTOR_OFFSET)) {
            dev.EraseSector(LOG_SECTOR_OFFSET);
        }
    }

    // Erase the next sector in the log
    if (byte_offset == 0 && !IsErasedState(LOG_SECTOR_OFFSET + next_log_idx)) {
        dev.EraseSector(LOG_SECTOR_OFFSET + next_log_idx);
    }

    entry->crc = CRC8((uint8_t *)entry, sizeof(LogEntry) - 1);

    dev.Write((uint8_t *)entry, sector_address, byte_offset, sizeof(LogEntry));

    log_idx = next_log_idx;
}

template <class F>
int32_t FlashMap<F>::FindFirstFreeSector(void) const {
    for (size_t i = 0; i < NUM_DATA_SECTORS_PHYSICAL; i++) {
        if (is_free.Get(sector_seq[i]) == 1) {
            return i;
        }
    }
    
    return -1;
}

template <class F>
int32_t FlashMap<F>::FindLogicalSector(uint16_t physical) const {
    for (size_t i = 0; i < NUM_DATA_SECTORS_LOGICAL; i++) {
        if (physical_sector[i] == physical) {
            return i;
        }
    }

    return -1;
}

template <class F>
void FlashMap<F>::UpdateLogicalSectorReference(uint16_t old_physical, uint16_t new_physical) {
    int32_t i = FindLogicalSector(old_physical);
    
    if (i >= 0) {
        physical_sector[i] = new_physical;
    }
}

template <class F>
bool FlashMap<F>::IsErasedState(uint16_t sector_address) {
    dev.Read(buf, sector_address, 0, F::SECTOR_SIZE_BYTES);

    return buf[0] == 0xFF && memcmp(buf, buf + 1, F::SECTOR_SIZE_BYTES - 1);
}

template <class F>
void FlashMap<F>::PrintBuf(void) const {
    size_t i = 0;
    while (i < F::SECTOR_SIZE_BYTES) {
        for (size_t j = 0; j < 32; j++) {
            SOAR_PRINT("%02X ", buf[i++]);
        }
        SOAR_PRINT("\n");
    }
}

template <class F>
constexpr size_t FlashMap<F>::MapOffset(MapLabel map) {
    return 1 + static_cast<size_t>(map) * NUM_SECTORS_PER_MAP;
}

static inline uint8_t *BufPut(uint8_t *buf, void *src, size_t n) {
    return (uint8_t *)memcpy(buf, src, n) + n;
}

static inline uint8_t *BufGet(uint8_t *buf, void *dest, size_t n) {
    memcpy(dest, buf, n);
    return buf + n;
}
