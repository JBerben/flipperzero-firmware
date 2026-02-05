// pattern_parser.h
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define PATTERN_REST_SEMITONE (-1)
#define PATTERN_MAX_CHILDREN  64
#define PATTERN_MAX_DEPTH     16

typedef enum {
    PatternNodeType_Note,
    PatternNodeType_Sequence,
    PatternNodeType_Group,
    PatternNodeType_Repeat,
    PatternNodeType_Subdivide,
} PatternNodeType;

typedef struct PatternNode PatternNode;

struct PatternNode {
    PatternNodeType type;
    union {
        struct {
            int8_t semitone; // 0-127 or PATTERN_REST_SEMITONE
        } note;
        struct {
            PatternNode** children;
            size_t count;
            size_t capacity;
        } sequence;
        struct {
            PatternNode* child;
            uint8_t times;
        } modifier;
    };
};

typedef struct {
    PatternNode* root;
    bool success;
    size_t error_pos;
    char error_msg[64];
} ParseResult;

// Memory management
PatternNode* pattern_node_alloc_note(int8_t semitone);
PatternNode* pattern_node_alloc_sequence(void);
PatternNode* pattern_node_alloc_group(PatternNode* child);
PatternNode* pattern_node_alloc_repeat(PatternNode* child, uint8_t times);
PatternNode* pattern_node_alloc_subdivide(PatternNode* child, uint8_t times);
void pattern_node_free(PatternNode* node);
bool pattern_sequence_add_child(PatternNode* seq, PatternNode* child);

// Parsing
ParseResult pattern_parse(const char* input);
void parse_result_free(ParseResult* result);

// Note conversion helpers
int8_t note_name_to_semitone(char note, bool sharp, bool flat, uint8_t octave);
