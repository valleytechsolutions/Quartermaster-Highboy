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

#include "qm_ui.h"
#include "qm_assets.h"
#include <stdio.h>
#include <string.h>
#define QM_UI_WIDTH         240
#define QM_UI_HEIGHT        320
#define QM_UI_PAGES         7
#define QM_UI_BACKGROUND    s_palette.background
#define QM_UI_SURFACE       s_palette.surface
#define QM_UI_GOLD          s_palette.accent
#define QM_UI_CREAM         s_palette.text
#define QM_UI_MUTED         s_palette.muted
#define QM_UI_RULE          s_palette.rule
#define QM_UI_WARNING       s_palette.warning
#define QM_UI_HEADER_HEIGHT 49
#define QM_UI_STATUS_Y      50
#define QM_UI_BODY_Y        99
#define QM_UI_FOOTER_Y      284
#define QM_UI_BODY_HEIGHT   176
static qm_ui_palette_t s_palette = {
    0x080808, 0x191814, 0xf5b301, 0xf7edce, 0xb6b3a9, 0x4b4030, 0xff8c42};
static unsigned s_page_count = QM_UI_PAGES;
static bool s_failed;
static lv_obj_t *s_screen, *s_body, *s_page_title, *s_footer, *s_boot, *s_sound;
static lv_obj_t *s_status[4];
static lv_obj_t *s_rows[10], *s_bars[QM_SDR_BINS];
static qm_snapshot_t s_view;
static qm_ui_action_cb_t s_action;
static uint32_t s_boot_started, s_selected_alert_id;
static unsigned s_page, s_selection;
static bool s_booting, s_simulated, s_confirm;
static const char *PAGE_NAMES[] = {
    "DRIVE", "DEVICES", "ALERTS", "GPS", "SETTINGS", "LORA", "RTL-SDR"};

static lv_obj_t *
label(lv_obj_t *parent, int x, int y, int width, const lv_font_t *font, uint32_t color) {
  lv_obj_t *object = lv_label_create(parent);
  if (object == NULL) {
    s_failed = true;
    return NULL;
  }
  lv_obj_set_pos(object, x, y);
  lv_obj_set_width(object, width);
  lv_obj_set_height(object, font->line_height);
  lv_label_set_long_mode(object, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_font(object, font, 0);
  lv_obj_set_style_text_color(object, lv_color_hex(color), 0);
  lv_label_set_text(object, "");
  return object;
}
static lv_obj_t *box(lv_obj_t *parent, int x, int y, int width, int height, uint32_t color) {
  lv_obj_t *object = lv_obj_create(parent);
  if (object == NULL) {
    s_failed = true;
    return NULL;
  }
  lv_obj_remove_style_all(object);
  lv_obj_set_pos(object, x, y);
  lv_obj_set_size(object, width, height);
  lv_obj_set_style_bg_color(object, lv_color_hex(color), 0);
  lv_obj_set_style_bg_opa(object, LV_OPA_COVER, 0);
  lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE);
  return object;
}
static void text(lv_obj_t *object, const char *value) {
  if (object == NULL)
    return;
  if (strcmp(lv_label_get_text(object), value) != 0)
    lv_label_set_text(object, value);
}
static void build_page(void) {
  if (s_body != NULL)
    lv_obj_delete(s_body);
  memset(s_rows, 0, sizeof(s_rows));
  memset(s_bars, 0, sizeof(s_bars));
  s_body = box(s_screen, 0, QM_UI_BODY_Y, QM_UI_WIDTH, QM_UI_BODY_HEIGHT, QM_UI_BACKGROUND);
  if (s_body == NULL)
    return;
  if (s_page == 0 && !s_confirm) {
    s_rows[0] = label(s_body, 12, 0, 216, &lv_font_montserrat_12, QM_UI_CREAM);
    for (unsigned i = 0; i < 2; i++) {
      lv_obj_t *card = box(s_body, 12 + i * 112, 22, 104, 60, QM_UI_SURFACE);
      if (card == NULL)
        return;
      if (card == NULL)
        return;
      lv_obj_set_style_radius(card, 6, 0);
      lv_obj_set_style_border_width(card, 1, 0);
      lv_obj_set_style_border_color(card, lv_color_hex(QM_UI_RULE), 0);
    }
    s_rows[1] = label(s_body, 22, 26, 84, &lv_font_montserrat_24, QM_UI_GOLD);
    s_rows[2] = label(s_body, 134, 26, 84, &lv_font_montserrat_24, QM_UI_CREAM);
    s_rows[3] = label(s_body, 22, 58, 84, &lv_font_montserrat_12, QM_UI_MUTED);
    s_rows[4] = label(s_body, 134, 58, 84, &lv_font_montserrat_12, QM_UI_MUTED);
    s_rows[5] = label(s_body, 12, 89, 216, &lv_font_montserrat_12, QM_UI_CREAM);
    lv_obj_t *card = box(s_body, 12, 110, 216, 65, QM_UI_SURFACE);
    if (card == NULL)
      return;
    lv_obj_set_style_radius(card, 6, 0);
    box(s_body, 12, 116, 3, 53, QM_UI_GOLD);
    s_rows[6] = label(s_body, 23, 117, 194, &lv_font_montserrat_14, QM_UI_GOLD);
    s_rows[7] = label(s_body, 23, 139, 194, &lv_font_montserrat_12, QM_UI_CREAM);
    s_rows[8] = label(s_body, 23, 156, 194, &lv_font_montserrat_12, QM_UI_MUTED);
  } else {
    for (unsigned i = 0; i < 8; i++)
      s_rows[i] = label(s_body,
                        12,
                        (int)i * 22,
                        216,
                        &lv_font_montserrat_14,
                        i % 2 == 0 ? QM_UI_CREAM : QM_UI_MUTED);
    if (s_failed)
      return;
    if (s_page == 5 && !s_confirm) {
      for (unsigned i = 1; i < 8; i++)
        lv_obj_set_style_text_font(s_rows[i], &lv_font_montserrat_12, 0);
    }
    if (s_page == 6 && !s_confirm) {
      for (unsigned i = 0; i < QM_SDR_BINS; i++)
        s_bars[i] = box(s_body, 24 + i * 3, 115, 2, 1, QM_UI_GOLD);
      for (unsigned i = 1; i < 8; i++)
        lv_obj_set_style_text_font(s_rows[i], &lv_font_montserrat_12, 0);
    }
    if (s_page == 2 && !s_confirm) {
      const int positions[] = {0, 25, 47, 69, 119, 141, 160, 160};
      for (unsigned i = 0; i < 8; i++) {
        lv_obj_set_y(s_rows[i], positions[i]);
        lv_obj_set_height(s_rows[i], i == 0 ? 18 : i == 1 ? 14 : 12);
        lv_obj_set_style_text_font(s_rows[i],
                                   i == 0   ? &lv_font_montserrat_16
                                   : i == 1 ? &lv_font_montserrat_14
                                            : &lv_font_montserrat_12,
                                   0);
      }
      lv_obj_set_style_text_color(s_rows[0], lv_color_hex(QM_UI_GOLD), 0);
      lv_label_set_long_mode(s_rows[3], LV_LABEL_LONG_WRAP);
      lv_obj_set_height(s_rows[3], 44);
      lv_obj_add_flag(s_rows[7], LV_OBJ_FLAG_HIDDEN);
    }
  }
}
static void finish_boot(void) {
  if (s_boot != NULL)
    lv_obj_delete(s_boot);
  s_boot = NULL;
  s_booting = false;
  lv_obj_remove_flag(s_screen, LV_OBJ_FLAG_HIDDEN);
}
void qm_ui_init(qm_ui_action_cb_t action, bool simulated) {
  s_failed = false;
  s_action = action;
  s_simulated = simulated;
  s_page = 0;
  s_selection = 0;
  s_selected_alert_id = 0;
  s_confirm = false;
  memset(&s_view, 0, sizeof(s_view));
  s_screen = box(lv_screen_active(), 0, 0, QM_UI_WIDTH, QM_UI_HEIGHT, QM_UI_BACKGROUND);
  if (s_screen == NULL)
    return;
  lv_obj_t *logo = lv_image_create(s_screen);
  if (logo == NULL) {
    s_failed = true;
    return;
  }
  lv_image_set_src(logo, &qm_spyglass_image);
  lv_obj_set_size(logo, 72, 72);
  lv_image_set_scale(logo, 114);
  lv_image_set_pivot(logo, 0, 0);
  lv_obj_set_pos(logo, 10, 8);
  lv_obj_t *title = label(s_screen, 52, 9, 183, &lv_font_montserrat_16, QM_UI_GOLD);
  text(title, "QUARTERMASTER");
  lv_obj_t *subtitle = label(s_screen, 53, 30, 180, &lv_font_montserrat_12, QM_UI_MUTED);
  text(subtitle, simulated ? "HIGHBOY  /  SIMULATOR" : "HIGHBOY");
  box(s_screen, 12, QM_UI_HEADER_HEIGHT, 216, 1, QM_UI_RULE);
  const int status_x[] = {12, 76, 120, 182};
  const int status_w[] = {64, 44, 62, 46};
  for (unsigned i = 0; i < 4; i++)
    s_status[i] = label(s_screen,
                        status_x[i],
                        QM_UI_STATUS_Y + 8,
                        status_w[i],
                        &lv_font_montserrat_12,
                        QM_UI_CREAM);
  s_page_title = label(s_screen, 12, 79, 124, &lv_font_montserrat_12, QM_UI_GOLD);
  s_sound = label(s_screen, 137, 79, 91, &lv_font_montserrat_12, QM_UI_MUTED);
  if (s_failed)
    return;
  lv_obj_set_style_text_align(s_sound, LV_TEXT_ALIGN_RIGHT, 0);
  box(s_screen, 12, 278, 216, 1, QM_UI_RULE);
  s_footer = label(s_screen, 12, QM_UI_FOOTER_Y, 216, &lv_font_montserrat_12, QM_UI_CREAM);
  if (s_failed)
    return;
  lv_label_set_long_mode(s_footer, LV_LABEL_LONG_WRAP);
  lv_obj_set_height(s_footer, 32);
  build_page();
  if (s_failed)
    return;
  lv_obj_add_flag(s_screen, LV_OBJ_FLAG_HIDDEN);
  s_boot = box(lv_screen_active(), 0, 0, QM_UI_WIDTH, QM_UI_HEIGHT, QM_UI_BACKGROUND);
  if (s_boot == NULL)
    return;
  logo = lv_image_create(s_boot);
  if (logo == NULL) {
    s_failed = true;
    return;
  }
  lv_image_set_src(logo, &qm_spyglass_image);
  lv_obj_set_pos(logo, 84, 20);
  lv_obj_t *animation = lv_gif_create(s_boot);
  if (animation == NULL) {
    s_failed = true;
    return;
  }
#ifdef QM_STOCK_APP
  lv_gif_set_src(animation, "A:assets/quartermaster/boot.gif");
#else
  lv_gif_set_src(animation, &qm_boot_image);
#endif
  lv_obj_set_pos(animation, 0, 111);
  if (!lv_gif_is_loaded(animation)) {
    lv_obj_t *missing = label(s_boot, 12, 174, 216, &lv_font_montserrat_12, QM_UI_CREAM);
    if (missing == NULL)
      return;
    text(missing, "Install matching P4 assets\nfor the boot animation");
    lv_obj_set_style_text_align(missing, LV_TEXT_ALIGN_CENTER, 0);
  }
  title = label(s_boot, 10, 256, 220, &lv_font_montserrat_16, QM_UI_GOLD);
  if (s_failed)
    return;
  lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
  text(title, "QUARTERMASTER");
  subtitle = label(s_boot, 10, 284, 220, &lv_font_montserrat_12, QM_UI_CREAM);
  if (s_failed)
    return;
  lv_obj_set_style_text_align(subtitle, LV_TEXT_ALIGN_CENTER, 0);
  text(subtitle, "HIGHBOY");
  s_boot_started = lv_tick_get();
  s_booting = true;
}
void qm_ui_update(const qm_snapshot_t *view, uint32_t now_ms) {
  if (s_failed || s_screen == NULL)
    return;
  if (view->started_ms != s_view.started_ms) {
    s_selected_alert_id = 0;
    s_selection = 0;
  }
  if (s_confirm && (!view->running || view->finishing)) {
    s_confirm = false;
    build_page();
  }
  s_view = *view;
  if (s_booting) {
    if (now_ms - s_boot_started < qm_boot_duration_ms)
      return;
    finish_boot();
  }
  char line[256];
  const char *status[] = {view->has_fix      ? "GPS FIX"
                          : view->gps_online ? "GPS WAIT"
                                             : "GPS --",
                          view->storage_ok ? "SD OK" : "SD --",
                          view->radio_ok ? "Wi-Fi OK" : "Wi-Fi --",
                          view->ble_ok ? "BT OK" : "BT --"};
  const bool ready[] = {view->has_fix, view->storage_ok, view->radio_ok, view->ble_ok};
  for (unsigned i = 0; i < 4; i++) {
    text(s_status[i], status[i]);
    lv_obj_set_style_text_color(
        s_status[i], lv_color_hex(ready[i] ? QM_UI_CREAM : QM_UI_WARNING), 0);
  }
  uint32_t remaining = view->quiet && (int32_t)(view->quiet_until_ms - now_ms) > 0
                           ? (view->quiet_until_ms - now_ms + 999) / 1000
                           : 0;
  if (view->quiet)
    snprintf(line,
             sizeof(line),
             "Quiet %02lu:%02lu",
             (unsigned long)(remaining / 60),
             (unsigned long)(remaining % 60));
  else
    snprintf(line, sizeof(line), "Sound on");
  text(s_sound, line);
  lv_obj_set_style_text_color(s_sound, lv_color_hex(view->quiet ? QM_UI_WARNING : QM_UI_MUTED), 0);
  snprintf(line, sizeof(line), "%02u / %02u    %s", s_page + 1, s_page_count, PAGE_NAMES[s_page]);
  text(s_page_title, line);
  if (s_confirm) {
    text(s_rows[0], "Stop and save this drive?");
    text(s_rows[2], "Recording continues until");
    text(s_rows[3], "you confirm.");
    text(s_footer, "OK Save     Back Cancel");
    return;
  }
  if (s_page == 0) {
    const char *state = view->finishing  ? "SAVING"
                        : !view->running ? (view->storage_ok && view->radio_ok ? "READY" : "CHECK")
                        : view->paused   ? "PAUSED"
                                         : "RECORDING";
    snprintf(line,
             sizeof(line),
             "%s    %02lu:%02lu:%02lu",
             state,
             (unsigned long)(view->elapsed_s / 3600),
             (unsigned long)(view->elapsed_s / 60 % 60),
             (unsigned long)(view->elapsed_s % 60));
    text(s_rows[0], line);
    snprintf(
        line, sizeof(line), "%lu%s", (unsigned long)view->wifi_unique, view->saturated ? "+" : "");
    text(s_rows[1], line);
    snprintf(
        line, sizeof(line), "%lu%s", (unsigned long)view->ble_unique, view->saturated ? "+" : "");
    text(s_rows[2], line);
    text(s_rows[3], "Wi-Fi unique");
    text(s_rows[4], "BLE unique");
    snprintf(line,
             sizeof(line),
             "%lu rows  /  %lu alerts",
             (unsigned long)view->rows_saved,
             (unsigned long)view->alert_count);
    text(s_rows[5], line);
    if (view->finishing) {
      text(s_rows[6], "Saving your drive");
      text(s_rows[7], "Finishing received records");
      text(s_rows[8], "Please keep power connected");
    } else if (!view->storage_ok || !view->radio_ok) {
      text(s_rows[6], !view->storage_ok ? "Storage needs attention" : "Radio unavailable");
      text(s_rows[7], view->message);
      text(s_rows[8], "Check SD / paired C5");
    } else if (view->running && view->paused) {
      text(s_rows[6], "Drive paused");
      text(s_rows[7], "Recording and alerts paused");
      text(s_rows[8], "Press Up to resume");
    } else if (view->running && !view->ble_ok) {
      text(s_rows[6], "Bluetooth unavailable");
      text(s_rows[7], "Wi-Fi recording continues");
      text(s_rows[8], "BLE alerts need reception");
    } else if (view->saturated) {
      text(s_rows[6], "Device limit reached");
      text(s_rows[7], "New-device alerts limited");
      text(s_rows[8], "Save and start another drive");
    } else if (view->alerts_count > 0 && view->running) {
      const qm_alert_t *alert = &view->alerts[0];
      text(s_rows[6], qm_category_label(alert->match.category));
      text(s_rows[7], alert->observation.name[0] ? alert->observation.name : "Unnamed device");
      snprintf(line,
               sizeof(line),
               "%s evidence  /  %d dBm",
               alert->match.confidence == 2 ? "Strong" : "Medium",
               alert->observation.rssi);
      text(s_rows[8], line);
    } else {
      text(s_rows[6],
           view->finishing ? "Saving your drive"
           : view->running ? "Drive status"
                           : "Quartermaster is ready");
      text(s_rows[7], view->message);
      text(s_rows[8], view->has_fix ? "GPS ready for geotagging" : "No fix: local records only");
    }
    text(s_footer,
         view->finishing ? "Saving...  Left / Right Pages"
         : view->running ? (view->paused ? "OK Save  Up Resume  Down Quiet\nLeft / Right Pages"
                                         : "OK Save  Up Pause  Down Quiet\nLeft / Right Pages")
                         : "OK Start drive\nLeft / Right Pages");
  } else if (s_page == 1) {
    for (unsigned i = 0; i < 4; i++) {
      if (i >= view->recent_count) {
        text(s_rows[i * 2], i == 0 ? "No observations yet" : "");
        text(s_rows[i * 2 + 1], "");
        continue;
      }
      const qm_observation_t *observation = &view->recent[i];
      text(s_rows[i * 2], observation->name[0] ? observation->name : "Hidden / unnamed");
      snprintf(line,
               sizeof(line),
               "%s  %d dBm  CH %u",
               observation->source == QM_WIFI   ? "Wi-Fi"
               : observation->source == QM_LORA ? "LoRa"
                                                : "BLE",
               observation->rssi,
               observation->channel);
      text(s_rows[i * 2 + 1], line);
    }
    text(s_footer, "Left / Right Pages\nBack Drive");
  } else if (s_page == 2) {
    if (view->alerts_count == 0) {
      for (unsigned i = 0; i < 8; i++)
        text(s_rows[i], "");
      text(s_rows[0], "No alerts yet");
      text(s_rows[1], view->running ? "Listening during your drive" : "Start a drive to listen");
      text(s_rows[3], "Alerts describe received evidence. Names can be imitated.");
    } else {
      unsigned selected = 0;
      if (s_selected_alert_id) {
        selected = view->alerts_count - 1;
        for (unsigned i = 0; i < view->alerts_count; i++)
          if (view->alerts[i].id == s_selected_alert_id) {
            selected = i;
            break;
          }
        s_selected_alert_id = view->alerts[selected].id;
      }
      const qm_alert_t *alert = &view->alerts[selected];
      text(s_rows[0], qm_category_label(alert->match.category));
      text(s_rows[1], alert->observation.name[0] ? alert->observation.name : "Unnamed device");
      snprintf(line,
               sizeof(line),
               "%s  %d dBm  /  %s",
               alert->observation.source == QM_WIFI  ? "Wi-Fi"
               : alert->observation.source == QM_BLE ? "BLE"
                                                     : "LoRa",
               alert->observation.rssi,
               alert->match.confidence == 2 ? "Strong" : "Medium");
      text(s_rows[2], line);
      text(s_rows[3], alert->match.reason);
      const uint8_t *mac = alert->observation.mac;
      snprintf(line,
               sizeof(line),
               "%02X:%02X:%02X:%02X:%02X:%02X",
               mac[0],
               mac[1],
               mac[2],
               mac[3],
               mac[4],
               mac[5]);
      text(s_rows[4], line);
      uint32_t seconds = (alert->observation.received_ms - view->started_ms) / 1000;
      snprintf(line,
               sizeof(line),
               "%02lu:%02lu:%02lu  /  %s",
               (unsigned long)(seconds / 3600),
               (unsigned long)(seconds / 60 % 60),
               (unsigned long)(seconds % 60),
               alert->located ? "GPS saved" : "No GPS fix");
      text(s_rows[5], line);
      snprintf(line, sizeof(line), "%u / %u recent alerts", selected + 1, view->alerts_count);
      text(s_rows[6], line);
    }
    text(s_footer, "Up / Down History   OK Quiet\nLeft / Right Pages");
  } else if (s_page == 3) {
    text(s_rows[0],
         view->has_fix      ? "GPS fix acquired"
         : view->gps_online ? "GPS connected - no fix"
                            : "Waiting for UART GPS");
    snprintf(line, sizeof(line), "Satellites %u   HDOP %.1f", view->fix.satellites, view->fix.hdop);
    text(s_rows[2], line);
    if (view->has_fix) {
      snprintf(line, sizeof(line), "Lat  %.6f", view->fix.latitude);
      text(s_rows[3], line);
      snprintf(line, sizeof(line), "Lon %.6f", view->fix.longitude);
      text(s_rows[4], line);
      snprintf(line, sizeof(line), "Speed %.1f km/h", view->fix.speed_kmh);
      text(s_rows[5], line);
    } else {
      text(s_rows[3], "Unlocated data stays local.");
      text(s_rows[4], "Fresh fix required for WiGLE.");
      text(s_rows[5], "");
    }
    snprintf(line, sizeof(line), "NMEA errors: %lu", (unsigned long)view->gps_errors);
    text(s_rows[7], line);
    text(s_footer, "Left / Right Pages\nBack Drive");
  } else if (s_page == 4) {
    text(s_rows[0], view->quiet ? "Quiet timer active" : "Sound: enabled");
    text(s_rows[1], "OK toggles sound");
    snprintf(line, sizeof(line), "GPS UART: %lu baud", (unsigned long)view->gps_baud);
    text(s_rows[2], line);
    text(s_rows[3], "Up cycles baud while idle");
    snprintf(line, sizeof(line), "Radio queue drops: %lu", (unsigned long)view->dropped);
    text(s_rows[4], line);
    snprintf(line, sizeof(line), "Storage errors: %lu", (unsigned long)view->storage_errors);
    text(s_rows[5], line);
    snprintf(line, sizeof(line), "Burst-suppressed: %lu", (unsigned long)view->alert_suppressed);
    text(s_rows[6], line);
#ifdef QM_STOCK_APP
    text(s_rows[7], "Power managed by TentacleOS");
#else
    text(s_rows[7],
         s_simulated      ? "Simulated input"
         : view->power_ok ? "Power OK / charge disabled"
                          : "Check battery / power");
#endif
    text(s_footer, "OK Quiet   Up GPS baud\nLeft / Right Pages");
  } else if (s_page == 5) {
    const qm_lora_view_t *radio = &view->lora;
    const qm_lora_profile_t *profile = qm_lora_profile(radio->profile);
    text(s_rows[0],
         radio->state == QM_RECEIVER_LISTENING  ? "LoRa receiving"
         : radio->state == QM_RECEIVER_STARTING ? "Starting LoRa..."
         : radio->state == QM_RECEIVER_ERROR    ? "LoRa needs attention"
                                                : "LoRa receiver off");
    text(s_rows[1], profile ? profile->name : "Select a preset");
    if (profile)
      snprintf(line,
               sizeof(line),
               "%.3f MHz  SF%u  %u kHz",
               profile->frequency_hz / 1e6,
               profile->spreading_factor,
               profile->bandwidth_khz);
    else
      line[0] = 0;
    text(s_rows[2], line);
    snprintf(line,
             sizeof(line),
             "%lu packets / %lu rejected",
             (unsigned long)radio->packets,
             (unsigned long)(radio->malformed + radio->errors));
    text(s_rows[3], line);
    if (radio->recent_count) {
      const qm_lora_packet_t *packet = &radio->recent[s_selection % radio->recent_count];
      snprintf(line,
               sizeof(line),
               "%s / %u bytes",
               packet->protocol == QM_LORA_LORAWAN      ? "LoRaWAN"
               : packet->protocol == QM_LORA_MESHTASTIC ? "Mesh header"
                                                        : "Raw LoRa",
               packet->length);
      text(s_rows[4], line);
      if (packet->source)
        snprintf(line, sizeof(line), "Source %08lX", (unsigned long)packet->source);
      else
        snprintf(line, sizeof(line), "No source address decoded");
      text(s_rows[5], line);
      snprintf(line, sizeof(line), "%d dBm   SNR %d dB", packet->rssi, packet->snr);
      text(s_rows[6], line);
      text(s_rows[7], packet->header_valid ? "Unauthenticated header" : "Raw packet / no identity");
    } else {
      text(s_rows[4], radio->message);
      text(s_rows[5], "One frequency + preset at a time");
      text(s_rows[6], "Logs during a running drive");
      text(s_rows[7], "Receive only");
    }
    text(s_footer, "OK Listen / Stop  Up Preset\nDown History  Left / Right Pages");
  } else if (s_page == 6) {
    const qm_sdr_view_t *radio = &view->sdr;
    text(s_rows[0],
         radio->state == QM_RECEIVER_LISTENING  ? (radio->mode ? "ADS-B 1090 MHz" : "Spectrum")
         : radio->state == QM_RECEIVER_STARTING ? "Starting USB receiver..."
         : radio->state == QM_RECEIVER_ERROR    ? "RTL-SDR needs attention"
                                                : "RTL-SDR receiver off");
    snprintf(line,
             sizeof(line),
             "%.3f MHz  /  %.3f MS/s",
             radio->frequency_hz / 1e6,
             radio->sample_rate / 1e6);
    text(s_rows[1], line);
    bool graph = !radio->mode && radio->state == QM_RECEIVER_LISTENING;
    for (unsigned i = 0; i < QM_SDR_BINS; i++) {
      if (graph) {
        lv_obj_remove_flag(s_bars[i], LV_OBJ_FLAG_HIDDEN);
        unsigned height = radio->spectrum[i] * 60 / 100 + 1;
        lv_obj_set_y(s_bars[i], 117 - height);
        lv_obj_set_height(s_bars[i], height);
      } else
        lv_obj_add_flag(s_bars[i], LV_OBJ_FLAG_HIDDEN);
    }
    for (unsigned i = 2; i < 6; i++) {
      if (graph)
        lv_obj_add_flag(s_rows[i], LV_OBJ_FLAG_HIDDEN);
      else {
        lv_obj_remove_flag(s_rows[i], LV_OBJ_FLAG_HIDDEN);
        text(s_rows[i], "");
      }
    }
    if (graph) {
      snprintf(line,
               sizeof(line),
               "Peak %.1f dBFS / %+ld kHz",
               radio->peak_dbfs,
               (long)(radio->peak_offset_hz / 1000));
      text(s_rows[6], line);
      snprintf(line,
               sizeof(line),
               "%lu blocks / %lu losses",
               (unsigned long)radio->blocks,
               (unsigned long)radio->dropped);
      text(s_rows[7], line);
    } else if (radio->mode && radio->state == QM_RECEIVER_LISTENING) {
      for (unsigned i = 0; i < 2; i++)
        if (i < radio->aircraft_count) {
          const qm_aircraft_t *a = &radio->aircraft[i];
          snprintf(line,
                   sizeof(line),
                   "%06lX   %s",
                   (unsigned long)a->icao,
                   a->callsign[0] ? a->callsign : "No callsign yet");
          text(s_rows[2 + i * 2], line);
          if (a->has_altitude)
            snprintf(line,
                     sizeof(line),
                     "%ld ft / %lu messages",
                     (long)a->altitude_ft,
                     (unsigned long)a->messages);
          else
            snprintf(
                line, sizeof(line), "Altitude unknown / %lu messages", (unsigned long)a->messages);
          text(s_rows[3 + i * 2], line);
        }
      snprintf(line, sizeof(line), "%lu CRC-valid DF17 messages", (unsigned long)radio->messages);
      text(s_rows[6], line);
      text(s_rows[7],
           radio->aircraft_count ? "Position decoding pending" : "Waiting for aircraft broadcasts");
    } else {
      text(s_rows[2], radio->message);
      text(s_rows[4], "Generic RTL2832U / R820T2");
      text(s_rows[5], "Powered USB host adapter");
      text(s_rows[6], "USB power output disabled");
      text(s_rows[7], radio->mode ? "Mode: ADS-B 1090" : "Mode: spectrum");
    }
    text(s_footer, "OK Listen / Stop  Up Mode\nDown Tune (idle)  Left / Right Pages");
  }
}
void qm_ui_key(qm_key_t key) {
  if (s_failed || s_screen == NULL)
    return;
  if (s_booting) {
    if (key == QM_KEY_OK || key == QM_KEY_BACK)
      finish_boot();
    return;
  }
  if (s_confirm) {
    if (key == QM_KEY_OK) {
      s_confirm = false;
      if (s_action != NULL)
        s_action(QM_ACTION_STOP);
      build_page();
    } else if (key == QM_KEY_BACK) {
      s_confirm = false;
      build_page();
    }
    return;
  }
  if (key == QM_KEY_LEFT || key == QM_KEY_RIGHT) {
    s_page = (s_page + (key == QM_KEY_RIGHT ? 1 : s_page_count - 1)) % s_page_count;
    s_selection = 0;
    s_selected_alert_id = 0;
    build_page();
    return;
  }
  if (key == QM_KEY_BACK) {
    s_page = 0;
    build_page();
    return;
  }
  if (s_action == NULL)
    return;
  if (s_page == 0) {
    if (s_view.finishing)
      return;
    if (key == QM_KEY_OK) {
      if (s_view.running) {
        s_confirm = true;
        build_page();
      } else
        s_action(QM_ACTION_START);
    } else if (key == QM_KEY_UP && s_view.running)
      s_action(QM_ACTION_PAUSE);
    else if (key == QM_KEY_DOWN)
      s_action(QM_ACTION_QUIET);
  } else if (s_page == 2) {
    if ((key == QM_KEY_UP || key == QM_KEY_DOWN) && s_view.alerts_count) {
      unsigned selected = 0;
      for (unsigned i = 0; i < s_view.alerts_count; i++)
        if (s_view.alerts[i].id == s_selected_alert_id) {
          selected = i;
          break;
        }
      selected =
          (selected + (key == QM_KEY_DOWN ? 1 : s_view.alerts_count - 1)) % s_view.alerts_count;
      s_selected_alert_id = selected ? s_view.alerts[selected].id : 0;
    } else if (key == QM_KEY_OK)
      s_action(QM_ACTION_QUIET);
  } else if (s_page == 5) {
    if (key == QM_KEY_OK)
      s_action(QM_ACTION_LORA);
    else if (key == QM_KEY_UP)
      s_action(QM_ACTION_LORA_PROFILE);
    else if (key == QM_KEY_DOWN)
      s_selection++;
  } else if (s_page == 6) {
    if (key == QM_KEY_OK)
      s_action(QM_ACTION_SDR);
    else if (key == QM_KEY_UP)
      s_action(QM_ACTION_SDR_MODE);
    else if (key == QM_KEY_DOWN)
      s_action(QM_ACTION_SDR_TUNE);
  } else if (s_page == 4) {
    if (key == QM_KEY_OK)
      s_action(QM_ACTION_QUIET);
    else if (key == QM_KEY_UP && !s_view.running)
      s_action(QM_ACTION_BAUD);
  }
}
bool qm_ui_is_booting(void) {
  return s_booting;
}
unsigned qm_ui_page(void) {
  return s_page;
}

void qm_ui_configure(const qm_ui_palette_t *palette, unsigned pages) {
  if (palette != NULL)
    s_palette = *palette;
  s_page_count = pages > 0 && pages <= QM_UI_PAGES ? pages : QM_UI_PAGES;
}
void qm_ui_deinit(void) {
  if (s_boot != NULL)
    lv_obj_delete(s_boot);
  if (s_screen != NULL)
    lv_obj_delete(s_screen);
  s_boot = s_screen = s_body = NULL;
  s_action = NULL;
  s_booting = s_confirm = false;
}
bool qm_ui_healthy(void) {
  return !s_failed && s_screen != NULL;
}
bool qm_ui_confirming(void) {
  return s_confirm;
}
static uint32_t mapped(uint32_t value, const qm_ui_palette_t *next) {
  const uint32_t before[] = {s_palette.background,
                             s_palette.surface,
                             s_palette.accent,
                             s_palette.text,
                             s_palette.muted,
                             s_palette.rule,
                             s_palette.warning};
  const uint32_t after[] = {next->background,
                            next->surface,
                            next->accent,
                            next->text,
                            next->muted,
                            next->rule,
                            next->warning};
  for (unsigned i = 0; i < sizeof(before) / sizeof(before[0]); i++)
    if (value == before[i])
      return after[i];
  return value;
}
static void recolor(lv_obj_t *object, const qm_ui_palette_t *next) {
  if (object == NULL)
    return;
  lv_obj_set_style_bg_color(
      object,
      lv_color_hex(mapped(lv_color_to_u32(lv_obj_get_style_bg_color(object, 0)) & 0xffffff, next)),
      0);
  lv_obj_set_style_text_color(
      object,
      lv_color_hex(
          mapped(lv_color_to_u32(lv_obj_get_style_text_color(object, 0)) & 0xffffff, next)),
      0);
  lv_obj_set_style_border_color(
      object,
      lv_color_hex(
          mapped(lv_color_to_u32(lv_obj_get_style_border_color(object, 0)) & 0xffffff, next)),
      0);
  for (uint32_t i = 0; i < lv_obj_get_child_count(object); i++)
    recolor(lv_obj_get_child(object, i), next);
}
void qm_ui_retheme(const qm_ui_palette_t *palette) {
  if (palette == NULL || memcmp(&s_palette, palette, sizeof(s_palette)) == 0)
    return;
  recolor(s_screen, palette);
  recolor(s_boot, palette);
  s_palette = *palette;
}
