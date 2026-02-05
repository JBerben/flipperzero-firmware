// croi_file.c
#include "croi_file.h"
#include <toolbox/stream/file_stream.h>
#include <toolbox/stream/buffered_file_stream.h>

#define CROI_FILETYPE "Filetype: Croissant Pattern"
#define CROI_VERSION  "Version: 1"

CroiFile* croi_file_alloc(void) {
    CroiFile* file = malloc(sizeof(CroiFile));
    file->pattern = furi_string_alloc();
    file->bpm = 120;
    file->success = false;
    file->error_msg[0] = '\0';
    return file;
}

void croi_file_free(CroiFile* file) {
    if(file) {
        furi_string_free(file->pattern);
        free(file);
    }
}

bool croi_file_load(CroiFile* file, Storage* storage, const char* path) {
    file->success = false;
    furi_string_reset(file->pattern);
    file->bpm = 120;

    Stream* stream = buffered_file_stream_alloc(storage);
    if(!buffered_file_stream_open(stream, path, FSAM_READ, FSOM_OPEN_EXISTING)) {
        strncpy(file->error_msg, "Cannot open file", sizeof(file->error_msg) - 1);
        stream_free(stream);
        return false;
    }

    FuriString* line = furi_string_alloc();
    bool in_pattern = false;

    while(stream_read_line(stream, line)) {
        furi_string_trim(line);

        // Skip empty lines and comments before separator
        if(furi_string_empty(line)) continue;
        if(furi_string_get_char(line, 0) == '#') continue;

        if(furi_string_equal_str(line, "---")) {
            in_pattern = true;
            continue;
        }

        if(in_pattern) {
            // Append to pattern (treating newlines as spaces)
            if(!furi_string_empty(file->pattern)) {
                furi_string_cat_str(file->pattern, " ");
            }
            furi_string_cat(file->pattern, line);
        } else {
            // Parse header
            if(furi_string_start_with_str(line, "BPM:")) {
                const char* val = furi_string_get_cstr(line) + 4;
                while(*val == ' ') val++;
                file->bpm = atoi(val);
                if(file->bpm < 20) file->bpm = 20;
                if(file->bpm > 300) file->bpm = 300;
            }
            // Ignore other header fields for forward compatibility
        }
    }

    furi_string_free(line);
    stream_free(stream);

    if(furi_string_empty(file->pattern)) {
        strncpy(file->error_msg, "No pattern found", sizeof(file->error_msg) - 1);
        return false;
    }

    file->success = true;
    return true;
}

bool croi_file_save(CroiFile* file, Storage* storage, const char* path) {
    Stream* stream = file_stream_alloc(storage);
    if(!file_stream_open(stream, path, FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        strncpy(file->error_msg, "Cannot create file", sizeof(file->error_msg) - 1);
        stream_free(stream);
        return false;
    }

    stream_write_format(stream, "%s\n", CROI_FILETYPE);
    stream_write_format(stream, "%s\n", CROI_VERSION);
    stream_write_format(stream, "BPM: %d\n", file->bpm);
    stream_write_format(stream, "---\n");
    stream_write_format(stream, "%s\n", furi_string_get_cstr(file->pattern));

    stream_free(stream);
    file->success = true;
    return true;
}
