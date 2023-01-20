/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Coding of the tokens of the general model. Each decision has its own
** probability, chosen by what came just before (the state): after a match,
** a literal or another match are not equally likely.
*/

#include "lz_tokens.h"
#include "match_finder.h"

#define LENGTH_LOW 8
#define LENGTH_MID 8

enum lz_state_e {
    AFTER_LITERALS,
    LITERAL_AFTER_MATCH,
    AFTER_MATCH,
    AFTER_REP
};

static void init_length(length_model_t *model)
{
    model->choice = RC_PROB_INIT;
    model->choice2 = RC_PROB_INIT;
    rc_probs_init(model->low, LENGTH_LOW);
    rc_probs_init(model->mid, LENGTH_MID);
    rc_probs_init(model->high, LENGTH_SYMBOLS - LENGTH_LOW - LENGTH_MID);
}

void lz_tokens_init(lz_tokens_t *tokens)
{
    tokens->state = AFTER_LITERALS;
    tokens->rep = 0;
    rc_probs_init(tokens->is_match, LZ_STATES);
    rc_probs_init(tokens->is_rep, LZ_STATES);
    for (size_t i = 0; i < (1 << LITERAL_CONTEXT_BITS); i++)
        rc_probs_init(tokens->literal[i], 0x100);
    init_length(&tokens->match_length);
    init_length(&tokens->rep_length);
    for (size_t i = 0; i < DISTANCE_LENGTH_STATES; i++)
        rc_probs_init(tokens->slot[i], 1 << DISTANCE_SLOT_BITS);
    for (size_t i = 0; i < DISTANCE_MODELED_SLOTS; i++)
        rc_probs_init(tokens->footer[i], 1 << 5);
    rc_probs_init(tokens->align, 1 << ALIGN_BITS);
}

static rc_prob_t *literal_probs(lz_tokens_t *tokens, uint8_t previous)
{
    return tokens->literal[previous >> (8 - LITERAL_CONTEXT_BITS)];
}

static void put_length(range_encoder_t *rc, length_model_t *model,
    uint32_t value)
{
    if (value < LENGTH_LOW) {
        rc_encode_bit(rc, &model->choice, 0);
        rc_encode_tree(rc, model->low, 3, value);
        return;
    }
    rc_encode_bit(rc, &model->choice, 1);
    if (value < LENGTH_LOW + LENGTH_MID) {
        rc_encode_bit(rc, &model->choice2, 0);
        rc_encode_tree(rc, model->mid, 3, value - LENGTH_LOW);
        return;
    }
    rc_encode_bit(rc, &model->choice2, 1);
    rc_encode_tree(rc, model->high, 8, value - LENGTH_LOW - LENGTH_MID);
}

static uint32_t get_length(range_decoder_t *rc, length_model_t *model)
{
    if (rc_decode_bit(rc, &model->choice) == 0)
        return rc_decode_tree(rc, model->low, 3);
    if (rc_decode_bit(rc, &model->choice2) == 0)
        return LENGTH_LOW + rc_decode_tree(rc, model->mid, 3);
    return LENGTH_LOW + LENGTH_MID + rc_decode_tree(rc, model->high, 8);
}

/*
** A distance is sent as a slot (its number of bits and the bit after the
** leading one), then the remaining bits: modelled for short distances,
** plain for the middle bits of long ones, modelled again for the last four.
*/
static unsigned distance_slot(uint32_t value)
{
    unsigned top = 0;

    if (value < 4)
        return value;
    while ((value >> top) > 1)
        top++;
    return 2 * top + ((value >> (top - 1)) & 1u);
}

static void put_distance(range_encoder_t *rc, lz_tokens_t *tokens,
    uint32_t value, unsigned length_state)
{
    unsigned slot = distance_slot(value);
    unsigned footer_bits = 0;
    uint32_t rest = 0;

    rc_encode_tree(rc, tokens->slot[length_state], DISTANCE_SLOT_BITS, slot);
    if (slot < 4)
        return;
    footer_bits = (slot >> 1) - 1;
    rest = value - ((2u | (slot & 1u)) << footer_bits);
    if (slot < DISTANCE_MODELED_SLOTS) {
        rc_encode_tree(rc, tokens->footer[slot], footer_bits, rest);
        return;
    }
    rc_encode_direct(rc, rest >> ALIGN_BITS, footer_bits - ALIGN_BITS);
    rc_encode_tree(rc, tokens->align, ALIGN_BITS,
        rest & ((1u << ALIGN_BITS) - 1));
}

static uint32_t get_distance(range_decoder_t *rc, lz_tokens_t *tokens,
    unsigned length_state)
{
    unsigned slot = rc_decode_tree(rc, tokens->slot[length_state],
        DISTANCE_SLOT_BITS);
    unsigned footer_bits = 0;
    uint32_t base = 0;
    uint32_t rest = 0;

    if (slot < 4)
        return slot;
    footer_bits = (slot >> 1) - 1;
    base = (2u | (slot & 1u)) << footer_bits;
    if (slot < DISTANCE_MODELED_SLOTS)
        return base + rc_decode_tree(rc, tokens->footer[slot], footer_bits);
    rest = rc_decode_direct(rc, footer_bits - ALIGN_BITS) << ALIGN_BITS;
    return base + (rest | rc_decode_tree(rc, tokens->align, ALIGN_BITS));
}

static unsigned length_state(size_t length)
{
    size_t state = length - MATCH_MIN;

    return state < DISTANCE_LENGTH_STATES - 1
        ? (unsigned)state : DISTANCE_LENGTH_STATES - 1;
}

void lz_put_literal(range_encoder_t *rc, lz_tokens_t *tokens, uint8_t byte,
    uint8_t previous)
{
    rc_encode_bit(rc, &tokens->is_match[tokens->state], 0);
    rc_encode_tree(rc, literal_probs(tokens, previous), 8, byte);
    tokens->state = tokens->state >= AFTER_MATCH
        ? LITERAL_AFTER_MATCH : AFTER_LITERALS;
}

void lz_put_match(range_encoder_t *rc, lz_tokens_t *tokens, size_t length,
    size_t distance)
{
    rc_encode_bit(rc, &tokens->is_match[tokens->state], 1);
    rc_encode_bit(rc, &tokens->is_rep[tokens->state], 0);
    put_length(rc, &tokens->match_length, (uint32_t)(length - MATCH_MIN));
    put_distance(rc, tokens, (uint32_t)(distance - 1), length_state(length));
    tokens->rep = distance;
    tokens->state = AFTER_MATCH;
}

void lz_put_rep(range_encoder_t *rc, lz_tokens_t *tokens, size_t length)
{
    rc_encode_bit(rc, &tokens->is_match[tokens->state], 1);
    rc_encode_bit(rc, &tokens->is_rep[tokens->state], 1);
    put_length(rc, &tokens->rep_length, (uint32_t)(length - REP_MIN));
    tokens->state = AFTER_REP;
}

/* A repeat before any match comes back with a distance of 0: invalid. */
lz_token_t lz_get_token(range_decoder_t *rc, lz_tokens_t *tokens,
    uint8_t previous)
{
    lz_token_t token = {TOKEN_LITERAL, 0, 1, 0};
    unsigned state = tokens->state;

    if (rc_decode_bit(rc, &tokens->is_match[state]) == 0) {
        token.byte = (uint8_t)rc_decode_tree(rc,
            literal_probs(tokens, previous), 8);
        tokens->state = state >= AFTER_MATCH
            ? LITERAL_AFTER_MATCH : AFTER_LITERALS;
        return token;
    }
    if (rc_decode_bit(rc, &tokens->is_rep[state]) == 1) {
        token = (lz_token_t){TOKEN_REP, 0,
            REP_MIN + get_length(rc, &tokens->rep_length), tokens->rep};
        tokens->state = AFTER_REP;
        return token;
    }
    token.kind = TOKEN_MATCH;
    token.length = MATCH_MIN + get_length(rc, &tokens->match_length);
    token.distance = (size_t)get_distance(rc, tokens,
        length_state(token.length)) + 1;
    tokens->rep = token.distance;
    tokens->state = AFTER_MATCH;
    return token;
}
