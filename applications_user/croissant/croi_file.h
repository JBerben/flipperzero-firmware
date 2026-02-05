// croi_file.h
#pragma once

#include <furi.h>
#include <storage/storage.h>

typedef struct {
    FuriString* pattern;
    uint16_t bpm;
    bool success;
    char error_msg[64];
} CroiFile;

CroiFile* croi_file_alloc(void);
void croi_file_free(CroiFile* file);

bool croi_file_load(CroiFile* file, Storage* storage, const char* path);
bool croi_file_save(CroiFile* file, Storage* storage, const char* path);
