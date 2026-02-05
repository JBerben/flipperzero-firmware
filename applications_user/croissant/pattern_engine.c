// pattern_engine.c
#include "pattern_engine.h"
#include <furi_hal.h>
#include <math.h>
#include <string.h>

#define TAG "PatternEngine"

struct PatternEngine {
    PatternNode* root;
    FuriString* source;

    PatternEvent events[PATTERN_ENGINE_MAX_EVENTS];
    size_t event_count;

    uint16_t bpm;
    uint32_t cycle_ms;
    float volume;

    bool has_error;
    char error_msg[64];
    size_t error_pos;

    bool running;
    bool stop_requested;
    FuriThread* thread;

    PatternEngineCallback callback;
    void* callback_context;
};

PatternEngine* pattern_engine_alloc(void) {
    PatternEngine* engine = malloc(sizeof(PatternEngine));
    if(!engine) return NULL;

    engine->root = NULL;
    engine->source = furi_string_alloc();
    engine->event_count = 0;
    engine->bpm = 120;
    engine->cycle_ms = 2000; // 2 beats at 120 BPM
    engine->volume = 0.75f;
    engine->has_error = false;
    engine->error_msg[0] = '\0';
    engine->error_pos = 0;
    engine->running = false;
    engine->stop_requested = false;
    engine->thread = NULL;
    engine->callback = NULL;
    engine->callback_context = NULL;

    return engine;
}

void pattern_engine_free(PatternEngine* engine) {
    if(!engine) return;

    pattern_engine_stop(engine);

    if(engine->root) {
        pattern_node_free(engine->root);
    }
    furi_string_free(engine->source);
    free(engine);
}

void pattern_engine_set_bpm(PatternEngine* engine, uint16_t bpm) {
    if(bpm < 20) bpm = 20;
    if(bpm > 300) bpm = 300;
    engine->bpm = bpm;
    // One cycle = one bar = 4 beats
    engine->cycle_ms = (60000 * 4) / bpm;
}

uint16_t pattern_engine_get_bpm(PatternEngine* engine) {
    return engine->bpm;
}

void pattern_engine_set_volume(PatternEngine* engine, float volume) {
    if(volume < 0.0f) volume = 0.0f;
    if(volume > 1.0f) volume = 1.0f;
    engine->volume = volume;
}

void pattern_engine_set_callback(
    PatternEngine* engine,
    PatternEngineCallback callback,
    void* context) {
    engine->callback = callback;
    engine->callback_context = context;
}

bool pattern_engine_has_error(PatternEngine* engine) {
    return engine->has_error;
}

const char* pattern_engine_get_error(PatternEngine* engine) {
    return engine->error_msg;
}

size_t pattern_engine_get_error_pos(PatternEngine* engine) {
    return engine->error_pos;
}

// Tree evaluation functions

typedef struct {
    PatternEvent* events;
    size_t count;
    size_t capacity;
    uint32_t cycle_ms;
} EvalContext;

static void eval_node(
    PatternNode* node,
    uint32_t start_ms,
    uint32_t duration_ms,
    EvalContext* ctx);

static void eval_sequence(
    PatternNode* node,
    uint32_t start_ms,
    uint32_t duration_ms,
    EvalContext* ctx) {

    size_t count = node->sequence.count;
    if(count == 0) return;

    uint32_t slice = duration_ms / count;
    uint32_t pos = start_ms;

    for(size_t i = 0; i < count; i++) {
        eval_node(node->sequence.children[i], pos, slice, ctx);
        pos += slice;
    }
}

static void eval_node(
    PatternNode* node,
    uint32_t start_ms,
    uint32_t duration_ms,
    EvalContext* ctx) {

    if(!node || ctx->count >= ctx->capacity) return;

    switch(node->type) {
    case PatternNodeType_Note:
        ctx->events[ctx->count].start_ms = start_ms;
        ctx->events[ctx->count].duration_ms = duration_ms;
        ctx->events[ctx->count].semitone = node->note.semitone;
        ctx->count++;
        break;

    case PatternNodeType_Sequence:
        eval_sequence(node, start_ms, duration_ms, ctx);
        break;

    case PatternNodeType_Group:
        eval_node(node->modifier.child, start_ms, duration_ms, ctx);
        break;

    case PatternNodeType_Repeat: {
        uint8_t times = node->modifier.times;
        uint32_t slice = duration_ms / times;
        for(uint8_t i = 0; i < times; i++) {
            eval_node(node->modifier.child, start_ms + i * slice, slice, ctx);
        }
        break;
    }

    case PatternNodeType_Subdivide: {
        uint8_t times = node->modifier.times;
        uint32_t slice = duration_ms / times;
        for(uint8_t i = 0; i < times; i++) {
            eval_node(node->modifier.child, start_ms + i * slice, slice, ctx);
        }
        break;
    }
    }
}

static void pattern_engine_evaluate(PatternEngine* engine) {
    EvalContext ctx = {
        .events = engine->events,
        .count = 0,
        .capacity = PATTERN_ENGINE_MAX_EVENTS,
        .cycle_ms = engine->cycle_ms,
    };

    if(engine->root) {
        eval_node(engine->root, 0, engine->cycle_ms, &ctx);
    }

    engine->event_count = ctx.count;
}

bool pattern_engine_load_string(PatternEngine* engine, const char* pattern_str) {
    // Clear previous error
    engine->has_error = false;
    engine->error_msg[0] = '\0';
    engine->error_pos = 0;

    // Parse
    ParseResult result = pattern_parse(pattern_str);

    if(!result.success) {
        engine->has_error = true;
        engine->error_pos = result.error_pos;
        strncpy(engine->error_msg, result.error_msg, sizeof(engine->error_msg) - 1);
        return false;
    }

    // Replace old tree
    if(engine->root) {
        pattern_node_free(engine->root);
    }
    engine->root = result.root;
    furi_string_set(engine->source, pattern_str);

    // Re-evaluate
    pattern_engine_evaluate(engine);

    return true;
}

static int32_t pattern_engine_thread(void* context) {
    PatternEngine* engine = context;

    // Acquire speaker
    if(!furi_hal_speaker_acquire(1000)) {
        FURI_LOG_E(TAG, "Failed to acquire speaker");
        engine->running = false;
        return -1;
    }

    while(!engine->stop_requested) {
        uint32_t cycle_start = furi_get_tick();

        for(size_t i = 0; i < engine->event_count && !engine->stop_requested; i++) {
            PatternEvent* event = &engine->events[i];

            // Wait until event start time
            uint32_t now = furi_get_tick() - cycle_start;
            uint32_t target = event->start_ms * furi_kernel_get_tick_frequency() / 1000;
            if(now < target) {
                furi_delay_ms((target - now) * 1000 / furi_kernel_get_tick_frequency());
            }

            // Callback
            if(engine->callback) {
                engine->callback(
                    event->semitone,
                    i,
                    engine->event_count,
                    engine->callback_context);
            }

            // Play note
            if(event->semitone != PATTERN_REST_SEMITONE) {
                float freq = 261.63f * powf(1.059463094359f, event->semitone - 48);
                furi_hal_speaker_start(freq, engine->volume);

                // Hold for duration with decay
                uint32_t dur_ticks = event->duration_ms * furi_kernel_get_tick_frequency() / 1000;
                uint32_t step = furi_kernel_get_tick_frequency() / 500; // 2ms steps
                float vol = engine->volume;

                for(uint32_t t = 0; t < dur_ticks && !engine->stop_requested; t += step) {
                    furi_delay_tick(step);
                    vol *= 0.9945679f;
                    furi_hal_speaker_set_volume(vol);
                }

                furi_hal_speaker_stop();
            } else {
                // Rest - just wait
                furi_delay_ms(event->duration_ms);
            }
        }

        // Wait for cycle end
        uint32_t elapsed = furi_get_tick() - cycle_start;
        uint32_t cycle_ticks = engine->cycle_ms * furi_kernel_get_tick_frequency() / 1000;
        if(elapsed < cycle_ticks) {
            furi_delay_tick(cycle_ticks - elapsed);
        }
    }

    furi_hal_speaker_release();
    engine->running = false;
    return 0;
}

void pattern_engine_start(PatternEngine* engine) {
    if(engine->running) return;
    if(engine->event_count == 0) return;

    engine->running = true;
    engine->stop_requested = false;

    engine->thread = furi_thread_alloc_ex("PatternEngine", 2048, pattern_engine_thread, engine);
    furi_thread_start(engine->thread);
}

void pattern_engine_stop(PatternEngine* engine) {
    if(!engine->running) return;

    engine->stop_requested = true;
    furi_thread_join(engine->thread);
    furi_thread_free(engine->thread);
    engine->thread = NULL;
}

bool pattern_engine_is_playing(PatternEngine* engine) {
    return engine->running;
}
