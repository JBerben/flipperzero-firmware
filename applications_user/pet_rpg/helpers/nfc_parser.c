#include "nfc_parser.h"
#include <flipper_format/flipper_format.h>
#include <furi.h>
#include <string.h>

#define TAG "NfcParser"

uint32_t nfc_parser_scan_folder(Storage* storage, FuriString** filenames, uint32_t max_files) {
    furi_assert(storage);
    furi_assert(filenames);

    uint32_t count = 0;
    File* dir = storage_file_alloc(storage);

    if(!storage_dir_open(dir, NFC_FOLDER)) {
        FURI_LOG_W(TAG, "Failed to open NFC folder");
        storage_file_free(dir);
        return 0;
    }

    FileInfo file_info;
    char name[MAX_NFC_FILENAME];

    while(count < max_files && storage_dir_read(dir, &file_info, name, sizeof(name))) {
        // Skip directories
        if(file_info.flags & FSF_DIRECTORY) {
            continue;
        }

        // Only process .nfc files
        size_t name_len = strlen(name);
        if(name_len < 4 || strcmp(name + name_len - 4, ".nfc") != 0) {
            continue;
        }

        filenames[count] = furi_string_alloc();
        furi_string_printf(filenames[count], "%s/%s", NFC_FOLDER, name);
        count++;
    }

    storage_dir_close(dir);
    storage_file_free(dir);

    FURI_LOG_I(TAG, "Found %lu NFC files", count);
    return count;
}

bool nfc_parser_read_uid(Storage* storage, const char* path, NfcFileInfo* info) {
    furi_assert(storage);
    furi_assert(path);
    furi_assert(info);

    bool success = false;
    FlipperFormat* file = flipper_format_file_alloc(storage);
    FuriString* temp_str = furi_string_alloc();

    memset(info, 0, sizeof(NfcFileInfo));

    // Extract filename from path
    const char* filename = strrchr(path, '/');
    if(filename) {
        filename++; // Skip the '/'
    } else {
        filename = path;
    }
    strncpy(info->filename, filename, MAX_NFC_FILENAME - 1);

    do {
        if(!flipper_format_file_open_existing(file, path)) {
            FURI_LOG_W(TAG, "Failed to open NFC file: %s", path);
            break;
        }

        // Read header to verify it's an NFC file
        uint32_t version;
        if(!flipper_format_read_header(file, temp_str, &version)) {
            FURI_LOG_W(TAG, "Failed to read header");
            break;
        }

        // Try to read UID - different NFC protocols store it differently
        // Most common format is "UID: XX XX XX XX..."
        if(flipper_format_key_exist(file, "UID")) {
            // Get the count of UID bytes
            uint32_t uid_count = 0;
            if(!flipper_format_get_value_count(file, "UID", &uid_count)) {
                FURI_LOG_W(TAG, "Failed to get UID count");
                break;
            }

            if(uid_count > MAX_UID_LENGTH) {
                uid_count = MAX_UID_LENGTH;
            }

            if(!flipper_format_read_hex(file, "UID", info->uid, uid_count)) {
                FURI_LOG_W(TAG, "Failed to read UID bytes");
                break;
            }

            info->uid_len = uid_count;
            success = true;
        } else {
            // Try "ID" field as fallback (some formats use this)
            flipper_format_rewind(file);
            if(flipper_format_key_exist(file, "ID")) {
                uint32_t id_count = 0;
                if(!flipper_format_get_value_count(file, "ID", &id_count)) {
                    break;
                }

                if(id_count > MAX_UID_LENGTH) {
                    id_count = MAX_UID_LENGTH;
                }

                if(!flipper_format_read_hex(file, "ID", info->uid, id_count)) {
                    break;
                }

                info->uid_len = id_count;
                success = true;
            }
        }
    } while(false);

    furi_string_free(temp_str);
    flipper_format_file_close(file);
    flipper_format_free(file);

    if(success) {
        FURI_LOG_D(TAG, "Read UID from %s, length: %u", info->filename, info->uid_len);
    }

    return success;
}

void nfc_parser_free_filenames(FuriString** filenames, uint32_t count) {
    furi_assert(filenames);

    for(uint32_t i = 0; i < count; i++) {
        if(filenames[i]) {
            furi_string_free(filenames[i]);
            filenames[i] = NULL;
        }
    }
}
