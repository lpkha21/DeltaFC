#include "crsf.h"
#include "platform.h"

/*
 * CRSF frame as sent by the receiver to the flight controller:
 *
 *   [0xC8] [len] [type] [payload ...] [crc]
 *    sync   |    \_______ len bytes _______/
 *           len = type + payload + crc  (2..62)
 *
 * crc = CRC8 DVB-S2 (poly 0xD5) over type + payload.
 * RC channels frame: type 0x16, 22-byte payload = 16 channels x 11 bit, LSB first.
 */

#define CRSF_SYNC_FC          0xC8U   /* address byte of frames sent to the FC */
#define CRSF_LEN_MIN          2U      /* type + crc */
#define CRSF_LEN_MAX          62U     /* 64-byte max frame - sync - len */
#define CRSF_TYPE_RC_CHANNELS 0x16U
#define CRSF_RC_PAYLOAD_LEN   22U     /* 16 x 11 bit = 176 bit = 22 byte */

typedef enum {
  CRSF_WAIT_SYNC = 0,
  CRSF_WAIT_LEN,
  CRSF_READ_DATA,
} crsf_state_t;

/* Parser state: kept between calls, so a frame may arrive over several task runs */
static FAST_DATA_ZERO_INIT crsf_state_t state;
static FAST_DATA_ZERO_INIT uint8_t      frame[CRSF_LEN_MAX];   /* type + payload + crc */
static FAST_DATA_ZERO_INIT uint8_t      len;                   /* bytes expected after len */
static FAST_DATA_ZERO_INIT uint8_t      pos;                   /* bytes stored so far */
static FAST_DATA_ZERO_INIT uint8_t      crc;                   /* running CRC of type + payload */

/* Debug counters (read them in GDB) */
FAST_DATA_ZERO_INIT volatile uint32_t crsf_frames_ok;     /* valid RC channel frames */
FAST_DATA_ZERO_INIT volatile uint32_t crsf_crc_errors;    /* complete frame, wrong CRC */
FAST_DATA_ZERO_INIT volatile uint32_t crsf_len_errors;    /* length byte out of range */
FAST_DATA_ZERO_INIT volatile uint32_t crsf_other_frames;  /* valid, but not RC channels (link stats, ...) */

static uint8_t crc8_dvb_s2(uint8_t c, uint8_t b)
{
  c ^= b;
  for (uint32_t i = 0; i < 8U; i++) {
    c = (c & 0x80U) ? (uint8_t)((c << 1) ^ 0xD5U) : (uint8_t)(c << 1);
  }
  return c;
}

/* 22 payload bytes are one little-endian bit stream: channel i = bits 11*i .. 11*i+10 */
static void unpack_channels(const uint8_t *p, uint16_t ch[CRSF_NUM_CHANNELS])
{
  uint32_t acc  = 0;   /* bits not yet assigned to a channel */
  uint32_t bits = 0;   /* how many bits are in acc (never more than 18) */
  uint32_t n    = 0;

  for (uint32_t i = 0; i < CRSF_RC_PAYLOAD_LEN; i++) {
    acc  |= (uint32_t)p[i] << bits;
    bits += 8U;
    while (bits >= 11U && n < CRSF_NUM_CHANNELS) {
      ch[n++] = (uint16_t)(acc & 0x7FFU);
      acc   >>= 11;
      bits   -= 11U;
    }
  }
}

/*
 * Feed one byte. Returns true when a valid RC channels frame has just been
 * completed; only then ch[] is written (raw values, 172..1811, 992 = center).
 */
bool crsf_parse_byte(uint8_t b, uint16_t ch[CRSF_NUM_CHANNELS])
{
  switch (state) {
  case CRSF_WAIT_SYNC:
    if (b == CRSF_SYNC_FC) {
      state = CRSF_WAIT_LEN;
    }
    return false;

  case CRSF_WAIT_LEN:
    if (b < CRSF_LEN_MIN || b > CRSF_LEN_MAX) {
      crsf_len_errors++;            /* not a real frame start: look for the next sync */
      state = CRSF_WAIT_SYNC;
      return false;
    }
    len   = b;
    pos   = 0;
    crc   = 0;
    state = CRSF_READ_DATA;
    return false;

  case CRSF_READ_DATA:
  default:
    frame[pos++] = b;
    if (pos < len) {
      crc = crc8_dvb_s2(crc, b);    /* type + payload go into the CRC */
      return false;
    }
    break;                          /* b is the CRC byte: frame complete */
  }

  state = CRSF_WAIT_SYNC;           /* whatever happens next, start over */

  if (b != crc) {
    crsf_crc_errors++;
    return false;
  }
  if (frame[0] != CRSF_TYPE_RC_CHANNELS || len != CRSF_RC_PAYLOAD_LEN + 2U) {
    crsf_other_frames++;
    return false;
  }

  unpack_channels(&frame[1], ch);
  crsf_frames_ok++;
  return true;
}
