#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// Encodes and appends delimiter 0x00. Returns total encoded length (including delimiter) or 0.
size_t build_encoded_frame(uint8_t chan, const uint8_t *payload, size_t len,
                           uint8_t *tx_enc, size_t tx_enc_cap,
                           uint8_t *scratch_dec, size_t scratch_cap);

// Parses decoded frame (not COBS) -> (chan, payload ptr+len). Returns true if ok.
bool parse_decoded_frame(const uint8_t *dec, size_t dec_len, uint8_t *out_chan,
                         const uint8_t **out_payload, size_t *out_len);
