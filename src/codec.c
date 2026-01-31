#include "codec.h"

#include <string.h>

#include "cobs.h"

// ---------------- CRC16/CCITT-FALSE ----------------
static uint16_t crc16_ccitt_false(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= ((uint16_t)data[i]) << 8;
    for (int b = 0; b < 8; b++) {
      if (crc & 0x8000) crc = (uint16_t)((crc << 1) ^ 0x1021);
      else              crc = (uint16_t)(crc << 1);
    }
  }
  return crc;
}

// ---------------- Frame build/parse ----------------
static void le16_write(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v & 0xFF); p[1] = (uint8_t)(v >> 8); }
static uint16_t le16_read(const uint8_t *p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }

size_t build_encoded_frame(uint8_t chan, const uint8_t *payload, size_t len,
                           uint8_t *tx_enc, size_t tx_enc_cap,
                           uint8_t *scratch_dec, size_t scratch_cap) {
  if (len > 0xFFFF) return 0;
  size_t dec_len = 1 + 2 + len + 2;
  if (dec_len > scratch_cap) return 0;

  scratch_dec[0] = chan;
  le16_write(&scratch_dec[1], (uint16_t)len);
  if (len > 0 && payload) memcpy(&scratch_dec[3], payload, len);
  uint16_t crc = crc16_ccitt_false(scratch_dec, 3 + len);
  le16_write(&scratch_dec[3 + len], crc);

  size_t enc_len = cobs_encode(scratch_dec, dec_len, tx_enc, tx_enc_cap - 1);
  if (enc_len == 0) return 0;
  tx_enc[enc_len] = 0x00;  // delimiter
  return enc_len + 1;
}

bool parse_decoded_frame(const uint8_t *dec, size_t dec_len, uint8_t *out_chan,
                         const uint8_t **out_payload, size_t *out_len) {
  if (dec_len < 5) return false;
  uint8_t chan = dec[0];
  if (chan > 2) return false;

  uint16_t len = le16_read(&dec[1]);
  size_t expected = 1 + 2 + (size_t)len + 2;
  if (dec_len != expected) return false;

  const uint8_t *payload = &dec[3];
  uint16_t crc_rx = le16_read(&dec[3 + len]);
  uint16_t crc_calc = crc16_ccitt_false(dec, 3 + len);
  if (crc_calc != crc_rx) return false;

  *out_chan = chan;
  *out_payload = payload;
  *out_len = len;
  return true;
}
