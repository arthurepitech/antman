/*
** EPITECH PROJECT, 2023
** antman
** File description:
** The three tokens of the general model and their adaptive probabilities:
** a literal byte, a match (length and distance), a repeat of the last
** distance (length only)
*/

#ifndef LZ_TOKENS_H_
    #define LZ_TOKENS_H_

    #include <stddef.h>
    #include <stdint.h>
    #include "range_coder.h"

    #define LITERAL_CONTEXT_BITS 3
    #define LZ_STATES 4
    #define REP_MIN 2
    #define LENGTH_SYMBOLS 272
    #define REP_MAX (REP_MIN + LENGTH_SYMBOLS - 1)
    #define DISTANCE_LENGTH_STATES 4
    #define DISTANCE_SLOT_BITS 6
    #define DISTANCE_MODELED_SLOTS 14
    #define ALIGN_BITS 4

typedef struct length_model_s {
    rc_prob_t choice;
    rc_prob_t choice2;
    rc_prob_t low[1 << 3];
    rc_prob_t mid[1 << 3];
    rc_prob_t high[1 << 8];
} length_model_t;

typedef struct lz_tokens_s {
    unsigned state;
    size_t rep;
    rc_prob_t is_match[LZ_STATES];
    rc_prob_t is_rep[LZ_STATES];
    rc_prob_t literal[1 << LITERAL_CONTEXT_BITS][0x100];
    length_model_t match_length;
    length_model_t rep_length;
    rc_prob_t slot[DISTANCE_LENGTH_STATES][1 << DISTANCE_SLOT_BITS];
    rc_prob_t footer[DISTANCE_MODELED_SLOTS][1 << 5];
    rc_prob_t align[1 << ALIGN_BITS];
} lz_tokens_t;

typedef enum lz_token_kind_e {
    TOKEN_LITERAL,
    TOKEN_MATCH,
    TOKEN_REP
} lz_token_kind_t;

typedef struct lz_token_s {
    lz_token_kind_t kind;
    uint8_t byte;
    size_t length;
    size_t distance;
} lz_token_t;

void lz_tokens_init(lz_tokens_t *tokens);
void lz_put_literal(range_encoder_t *rc, lz_tokens_t *tokens, uint8_t byte,
    uint8_t previous);
void lz_put_match(range_encoder_t *rc, lz_tokens_t *tokens, size_t length,
    size_t distance);
void lz_put_rep(range_encoder_t *rc, lz_tokens_t *tokens, size_t length);
lz_token_t lz_get_token(range_decoder_t *rc, lz_tokens_t *tokens,
    uint8_t previous);

#endif /* !LZ_TOKENS_H_ */
