// Copyright (c) 2025 HIGH CODE LLC
//
// TentacleOS is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// TentacleOS is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with TentacleOS. If not, see <https://www.gnu.org/licenses/>.

#ifndef QM_RADIO_CORE_H
#define QM_RADIO_CORE_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define QM_LORA_BYTES       255
#define QM_LORA_HISTORY     4
#define QM_SDR_FFT          256
#define QM_SDR_BINS         64
#define QM_ADSB_FRAME_BYTES 14
#define QM_ADSB_WINDOW      240
#define QM_AIRCRAFT_COUNT   16
typedef enum {
  QM_RECEIVER_OFF,
  QM_RECEIVER_STARTING,
  QM_RECEIVER_LISTENING,
  QM_RECEIVER_ERROR
} qm_receiver_state_t;
typedef enum { QM_LORA_RAW, QM_LORA_LORAWAN, QM_LORA_MESHTASTIC } qm_lora_protocol_t;
typedef struct {
  const char *name;
  uint32_t frequency_hz;
  uint16_t bandwidth_khz, sync_word, preamble;
  uint8_t spreading_factor, coding_rate, protocol;
} qm_lora_profile_t;
typedef struct {
  uint32_t received_ms, frequency_hz, source, destination, packet_id;
  uint16_t length;
  int16_t rssi;
  int8_t snr;
  uint8_t protocol, type, bytes[QM_LORA_BYTES];
  bool header_valid;
} qm_lora_packet_t;
typedef struct {
  uint8_t state, profile, recent_count;
  uint32_t packets, malformed, errors, dropped;
  qm_lora_packet_t recent[QM_LORA_HISTORY];
  char message[64];
} qm_lora_view_t;
typedef struct {
  uint32_t icao, last_seen_ms, messages;
  char callsign[9];
  int32_t altitude_ft;
  bool has_altitude;
} qm_aircraft_t;
typedef struct {
  uint8_t kind;
  uint32_t received_ms;
  qm_lora_packet_t lora;
  qm_aircraft_t aircraft;
} qm_radio_event_t;
typedef struct {
  uint8_t state, mode;
  uint32_t frequency_hz, sample_rate, blocks, dropped, crc_errors, messages;
  float peak_dbfs;
  int32_t peak_offset_hz;
  uint8_t spectrum[QM_SDR_BINS], aircraft_count;
  qm_aircraft_t aircraft[QM_AIRCRAFT_COUNT];
  char message[64];
} qm_sdr_view_t;
typedef struct {
  float real[QM_SDR_FFT], imag[QM_SDR_FFT], magnitudes[QM_ADSB_WINDOW * 2];
  uint16_t fft_used, magnitude_used, magnitude_head;
  uint8_t iq_pending;
  bool has_iq_pending;
  uint64_t samples;
} qm_sdr_decoder_t;
const qm_lora_profile_t *qm_lora_profile(unsigned index);
unsigned qm_lora_profile_count(void);
bool qm_lora_decode(qm_lora_packet_t *packet, unsigned profile);
bool qm_lora_accept(qm_lora_view_t *view, const qm_lora_packet_t *packet);
void qm_sdr_reset(qm_sdr_decoder_t *decoder, qm_sdr_view_t *view);
void qm_sdr_iq(qm_sdr_decoder_t *decoder, qm_sdr_view_t *view, const uint8_t *iq, size_t bytes);
bool qm_adsb_frame(qm_sdr_view_t *view, const uint8_t *frame, uint32_t now_ms);
uint32_t qm_adsb_crc(const uint8_t *frame, size_t bytes);
#ifdef __cplusplus
}
#endif
#endif
