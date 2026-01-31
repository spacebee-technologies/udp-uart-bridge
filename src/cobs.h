#pragma once

#include <stdint.h>
#include <stddef.h>

size_t cobs_encode(const uint8_t *in, size_t in_len, uint8_t *out, size_t out_cap);
size_t cobs_decode(const uint8_t *in, size_t in_len, uint8_t *out, size_t out_cap);
