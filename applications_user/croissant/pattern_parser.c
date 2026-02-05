// pattern_parser.c
#include "pattern_parser.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Parser state structure
typedef struct {
    const char* input;
    size_t pos;
    size_t len;
    char error_msg[64];
    size_t error_pos;
    bool has_error;
} ParserState;

static void parser_init(ParserState* state, const char* input) {
    state->input = input;
    state->pos = 0;
    state->len = strlen(input);
    state->error_msg[0] = '\0';
    state->error_pos = 0;
    state->has_error = false;
}

static void parser_error(ParserState* state, const char* msg) {
    if(!state->has_error) {
        state->has_error = true;
        state->error_pos = state->pos;
        strncpy(state->error_msg, msg, sizeof(state->error_msg) - 1);
        state->error_msg[sizeof(state->error_msg) - 1] = '\0';
    }
}

static char parser_peek(ParserState* state) {
    if(state->pos >= state->len) return '\0';
    return state->input[state->pos];
}

static char parser_advance(ParserState* state) {
    if(state->pos >= state->len) return '\0';
    return state->input[state->pos++];
}

static void parser_skip_whitespace(ParserState* state) {
    while(state->pos < state->len) {
        char c = state->input[state->pos];
        if(c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            state->pos++;
        } else if(c == '#') {
            // Skip comments until end of line
            while(state->pos < state->len && state->input[state->pos] != '\n') {
                state->pos++;
            }
        } else {
            break;
        }
    }
}

// Forward declarations
static PatternNode* parser_parse_atom(ParserState* state);
static PatternNode* parser_parse_modified(ParserState* state);
static PatternNode* parser_parse_sequence(ParserState* state, char terminator);

PatternNode* pattern_node_alloc_note(int8_t semitone) {
    PatternNode* node = malloc(sizeof(PatternNode));
    if(!node) return NULL;
    node->type = PatternNodeType_Note;
    node->note.semitone = semitone;
    return node;
}

PatternNode* pattern_node_alloc_sequence(void) {
    PatternNode* node = malloc(sizeof(PatternNode));
    if(!node) return NULL;
    node->type = PatternNodeType_Sequence;
    node->sequence.children = malloc(sizeof(PatternNode*) * 8);
    if(!node->sequence.children) {
        free(node);
        return NULL;
    }
    node->sequence.count = 0;
    node->sequence.capacity = 8;
    return node;
}

PatternNode* pattern_node_alloc_group(PatternNode* child) {
    PatternNode* node = malloc(sizeof(PatternNode));
    if(!node) return NULL;
    node->type = PatternNodeType_Group;
    node->modifier.child = child;
    node->modifier.times = 1;
    return node;
}

PatternNode* pattern_node_alloc_repeat(PatternNode* child, uint8_t times) {
    PatternNode* node = malloc(sizeof(PatternNode));
    if(!node) return NULL;
    node->type = PatternNodeType_Repeat;
    node->modifier.child = child;
    node->modifier.times = times;
    return node;
}

PatternNode* pattern_node_alloc_subdivide(PatternNode* child, uint8_t times) {
    PatternNode* node = malloc(sizeof(PatternNode));
    if(!node) return NULL;
    node->type = PatternNodeType_Subdivide;
    node->modifier.child = child;
    node->modifier.times = times;
    return node;
}

bool pattern_sequence_add_child(PatternNode* seq, PatternNode* child) {
    if(seq->type != PatternNodeType_Sequence) return false;
    if(seq->sequence.count >= PATTERN_MAX_CHILDREN) return false;

    if(seq->sequence.count >= seq->sequence.capacity) {
        size_t new_cap = seq->sequence.capacity * 2;
        PatternNode** new_children = realloc(
            seq->sequence.children, sizeof(PatternNode*) * new_cap);
        if(!new_children) return false;
        seq->sequence.children = new_children;
        seq->sequence.capacity = new_cap;
    }

    seq->sequence.children[seq->sequence.count++] = child;
    return true;
}

void pattern_node_free(PatternNode* node) {
    if(!node) return;

    switch(node->type) {
    case PatternNodeType_Note:
        break;
    case PatternNodeType_Sequence:
        for(size_t i = 0; i < node->sequence.count; i++) {
            pattern_node_free(node->sequence.children[i]);
        }
        free(node->sequence.children);
        break;
    case PatternNodeType_Group:
    case PatternNodeType_Repeat:
    case PatternNodeType_Subdivide:
        pattern_node_free(node->modifier.child);
        break;
    }
    free(node);
}

void parse_result_free(ParseResult* result) {
    if(result && result->root) {
        pattern_node_free(result->root);
        result->root = NULL;
    }
}

int8_t note_name_to_semitone(char note, bool sharp, bool flat, uint8_t octave) {
    // Base semitones: C=0, D=2, E=4, F=5, G=7, A=9, B=11
    static const int8_t base_semitones[] = {
        9,  // a
        11, // b
        0,  // c
        2,  // d
        4,  // e
        5,  // f
        7,  // g
    };

    char lower = tolower((unsigned char)note);
    if(lower < 'a' || lower > 'g') return PATTERN_REST_SEMITONE;

    int8_t semitone = base_semitones[lower - 'a'];
    if(sharp) semitone++;
    if(flat) semitone--;

    // Handle wrapping (e.g., Cb = B, B# = C)
    if(semitone < 0) semitone += 12;
    if(semitone >= 12) semitone -= 12;

    // Calculate absolute semitone (octave 4 = middle C = 48)
    return (int8_t)(octave * 12 + semitone);
}

// Parse a single note or rest: c4, ds3, bf5, ~
static PatternNode* parser_parse_note(ParserState* state) {
    char c = parser_peek(state);

    // Rest
    if(c == '~') {
        parser_advance(state);
        return pattern_node_alloc_note(PATTERN_REST_SEMITONE);
    }

    // Note name
    if(!isalpha((unsigned char)c)) {
        parser_error(state, "expected note name");
        return NULL;
    }

    char note = parser_advance(state);
    if(tolower((unsigned char)note) < 'a' || tolower((unsigned char)note) > 'g') {
        parser_error(state, "invalid note name");
        return NULL;
    }

    // Check for sharp (s) or flat (f)
    bool sharp = false;
    bool flat = false;
    c = parser_peek(state);
    if(c == 's') {
        sharp = true;
        parser_advance(state);
    } else if(c == 'f' && tolower((unsigned char)note) != 'f') {
        // 'f' after note is flat, but 'ff' would be F-flat
        flat = true;
        parser_advance(state);
    }

    // Octave (required)
    c = parser_peek(state);
    if(!isdigit((unsigned char)c)) {
        parser_error(state, "expected octave number");
        return NULL;
    }

    uint8_t octave = 0;
    while(isdigit((unsigned char)parser_peek(state))) {
        octave = octave * 10 + (parser_advance(state) - '0');
        if(octave > 9) {
            parser_error(state, "octave too high");
            return NULL;
        }
    }

    int8_t semitone = note_name_to_semitone(note, sharp, flat, octave);
    return pattern_node_alloc_note(semitone);
}

// Parse atom: note, rest, or group
static PatternNode* parser_parse_atom(ParserState* state) {
    parser_skip_whitespace(state);
    char c = parser_peek(state);

    if(c == '\0' || c == ']') {
        return NULL;
    }

    if(c == '[') {
        // Group
        parser_advance(state); // consume '['
        PatternNode* inner = parser_parse_sequence(state, ']');
        if(state->has_error) return NULL;

        if(parser_peek(state) != ']') {
            parser_error(state, "expected ']'");
            pattern_node_free(inner);
            return NULL;
        }
        parser_advance(state); // consume ']'

        return pattern_node_alloc_group(inner);
    }

    // Note or rest
    return parser_parse_note(state);
}

// Parse atom with optional modifiers: *n or !n
static PatternNode* parser_parse_modified(ParserState* state) {
    PatternNode* node = parser_parse_atom(state);
    if(!node || state->has_error) return node;

    parser_skip_whitespace(state);
    char c = parser_peek(state);

    while(c == '*' || c == '!') {
        char mod = parser_advance(state);

        // Parse number
        if(!isdigit((unsigned char)parser_peek(state))) {
            parser_error(state, "expected number after modifier");
            pattern_node_free(node);
            return NULL;
        }

        uint8_t times = 0;
        while(isdigit((unsigned char)parser_peek(state))) {
            times = times * 10 + (parser_advance(state) - '0');
            if(times > 16) {
                parser_error(state, "modifier value too large");
                pattern_node_free(node);
                return NULL;
            }
        }

        if(times == 0) {
            parser_error(state, "modifier cannot be zero");
            pattern_node_free(node);
            return NULL;
        }

        if(mod == '*') {
            node = pattern_node_alloc_repeat(node, times);
        } else {
            node = pattern_node_alloc_subdivide(node, times);
        }

        parser_skip_whitespace(state);
        c = parser_peek(state);
    }

    return node;
}

// Parse sequence of space-separated elements until terminator
static PatternNode* parser_parse_sequence(ParserState* state, char terminator) {
    PatternNode* seq = pattern_node_alloc_sequence();
    if(!seq) {
        parser_error(state, "out of memory");
        return NULL;
    }

    while(!state->has_error) {
        parser_skip_whitespace(state);
        char c = parser_peek(state);

        if(c == '\0' || c == terminator) {
            break;
        }

        PatternNode* child = parser_parse_modified(state);
        if(!child) {
            if(!state->has_error) {
                parser_error(state, "unexpected character");
            }
            pattern_node_free(seq);
            return NULL;
        }

        if(!pattern_sequence_add_child(seq, child)) {
            parser_error(state, "too many elements");
            pattern_node_free(child);
            pattern_node_free(seq);
            return NULL;
        }
    }

    if(seq->sequence.count == 0) {
        parser_error(state, "empty pattern");
        pattern_node_free(seq);
        return NULL;
    }

    // Unwrap single-element sequence
    if(seq->sequence.count == 1) {
        PatternNode* child = seq->sequence.children[0];
        seq->sequence.children[0] = NULL;
        seq->sequence.count = 0;
        pattern_node_free(seq);
        return child;
    }

    return seq;
}

ParseResult pattern_parse(const char* input) {
    ParseResult result = {0};

    if(!input || !*input) {
        result.success = false;
        strncpy(result.error_msg, "empty input", sizeof(result.error_msg) - 1);
        return result;
    }

    ParserState state;
    parser_init(&state, input);

    result.root = parser_parse_sequence(&state, '\0');

    if(state.has_error) {
        result.success = false;
        result.error_pos = state.error_pos;
        strncpy(result.error_msg, state.error_msg, sizeof(result.error_msg) - 1);
        if(result.root) {
            pattern_node_free(result.root);
            result.root = NULL;
        }
    } else {
        result.success = true;
    }

    return result;
}
