#pragma once

#include <storage/storage.h>
#include <stdint.h>
#include <stdbool.h>

#define NFC_FOLDER       EXT_PATH("nfc")
#define MAX_UID_LENGTH   10
#define MAX_NFC_FILENAME 128

typedef struct {
    uint8_t uid[MAX_UID_LENGTH];
    size_t uid_len;
    char filename[MAX_NFC_FILENAME];
} NfcFileInfo;

// Scan NFC folder and return list of NFC files
// Returns number of files found, fills filenames array
uint32_t nfc_parser_scan_folder(Storage* storage, FuriString** filenames, uint32_t max_files);

// Parse an NFC file and extract UID
bool nfc_parser_read_uid(Storage* storage, const char* path, NfcFileInfo* info);

// Free filenames array allocated by scan_folder
void nfc_parser_free_filenames(FuriString** filenames, uint32_t count);
