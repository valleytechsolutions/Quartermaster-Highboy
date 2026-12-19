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

#ifndef QM_UI_H
#define QM_UI_H
#include "qm_core.h"
#include "lvgl.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { QM_KEY_LEFT, QM_KEY_RIGHT, QM_KEY_UP, QM_KEY_DOWN, QM_KEY_OK, QM_KEY_BACK } qm_key_t;
typedef enum {
  QM_ACTION_START,
  QM_ACTION_STOP,
  QM_ACTION_PAUSE,
  QM_ACTION_QUIET,
  QM_ACTION_BAUD,
  QM_ACTION_LORA,
  QM_ACTION_LORA_PROFILE,
  QM_ACTION_SDR,
  QM_ACTION_SDR_MODE,
  QM_ACTION_SDR_TUNE
} qm_action_t;
typedef void (*qm_ui_action_cb_t)(qm_action_t action);
typedef struct {
  uint32_t background, surface, accent, text, muted, rule, warning;
} qm_ui_palette_t;
void qm_ui_configure(const qm_ui_palette_t *palette, unsigned pages);
void qm_ui_deinit(void);
void qm_ui_retheme(const qm_ui_palette_t *palette);
bool qm_ui_healthy(void);
bool qm_ui_confirming(void);
void qm_ui_init(qm_ui_action_cb_t action, bool simulated);
void qm_ui_update(const qm_snapshot_t *snapshot, uint32_t now_ms);
void qm_ui_key(qm_key_t key);
bool qm_ui_is_booting(void);
unsigned qm_ui_page(void);
#ifdef __cplusplus
}
#endif
#endif
