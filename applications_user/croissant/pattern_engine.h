// pattern_engine.h
#pragma once

#include <furi.h>
#include <music_worker/music_worker.h>
#include "pattern_parser.h"

#define PATTERN_ENGINE_MAX_EVENTS 256

typedef struct {
    uint32_t start_ms;
    uint32_t duration_ms;
    int8_t semitone;
} PatternEvent;

typedef struct PatternEngine PatternEngine;

typedef void (*PatternEngineCallback)(
    int8_t semitone,
    uint8_t event_index,
    uint8_t event_count,
    void* context);

PatternEngine* pattern_engine_alloc(void);
void pattern_engine_free(PatternEngine* engine);

bool pattern_engine_load_string(PatternEngine* engine, const char* pattern_str);
bool pattern_engine_has_error(PatternEngine* engine);
const char* pattern_engine_get_error(PatternEngine* engine);
size_t pattern_engine_get_error_pos(PatternEngine* engine);

void pattern_engine_set_bpm(PatternEngine* engine, uint16_t bpm);
uint16_t pattern_engine_get_bpm(PatternEngine* engine);

void pattern_engine_set_volume(PatternEngine* engine, float volume);

void pattern_engine_set_callback(
    PatternEngine* engine,
    PatternEngineCallback callback,
    void* context);

void pattern_engine_start(PatternEngine* engine);
void pattern_engine_stop(PatternEngine* engine);
bool pattern_engine_is_playing(PatternEngine* engine);
