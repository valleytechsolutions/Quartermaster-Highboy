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

#include "host_link_quartermaster.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "quartermaster_service.h"
#include "quartermaster_preferences.h"
#include "spi_protocol.h"

#define QM_HOST_VERSION       1U
#define QM_HOST_PAYLOAD_BYTES 1U
#define QM_HOST_REPLY_BYTES   1024U
#define QM_HOST_START         0U
#define QM_HOST_STOP          1U
#define QM_HOST_PAUSE         2U
#define QM_HOST_QUIET         3U
#define QM_HOST_BAUD          4U
#define QM_HOST_KEY_SET       5U
#define QM_HOST_KEY_HEADER    2U
#define QM_HOST_KEYS_PAGE     17U
#define QM_HOST_SUMMARY       0U
#define QM_HOST_ALERT_FIRST   1U
#define QM_HOST_RECENT_FIRST  (QM_HOST_ALERT_FIRST + QM_ALERT_CAPACITY)
#define QM_HOST_PAGE_COUNT    (QM_HOST_KEYS_PAGE + 1U)
#define QM_HOST_US_PER_MS     1000U
static const char *TAG = "HOST_QUARTERMASTER";

static bool observation_json(cJSON *json, const qm_observation_t *observation) {
  char address[18];
  snprintf(address,
           sizeof(address),
           "%02X:%02X:%02X:%02X:%02X:%02X",
           observation->mac[0],
           observation->mac[1],
           observation->mac[2],
           observation->mac[3],
           observation->mac[4],
           observation->mac[5]);
  return cJSON_AddStringToObject(json, "name", observation->name) != NULL &&
         cJSON_AddStringToObject(json, "address", address) != NULL &&
         cJSON_AddNumberToObject(json, "source", observation->source) != NULL &&
         cJSON_AddNumberToObject(json, "rssi", observation->rssi) != NULL &&
         cJSON_AddNumberToObject(json, "channel", observation->channel) != NULL &&
         cJSON_AddNumberToObject(json, "received_ms", observation->received_ms) != NULL;
}
static bool summary(cJSON *json, const qm_snapshot_t *view) {
  uint32_t now = (uint32_t)(esp_timer_get_time() / QM_HOST_US_PER_MS);
  bool ok = cJSON_AddNumberToObject(json, "version", QM_HOST_VERSION) != NULL;
#define QM_FIELD(name, member) \
  ok = (cJSON_AddNumberToObject(json, name, view->member) != NULL) && ok
  QM_FIELD("running", running);
  QM_FIELD("finishing", finishing);
  QM_FIELD("paused", paused);
  QM_FIELD("quiet", quiet);
  QM_FIELD("gps", has_fix);
  QM_FIELD("gps_online", gps_online);
  QM_FIELD("storage", storage_ok);
  QM_FIELD("wifi", radio_ok);
  QM_FIELD("ble", ble_ok);
  QM_FIELD("wifi_unique", wifi_unique);
  QM_FIELD("ble_unique", ble_unique);
  QM_FIELD("rows", rows_saved);
  QM_FIELD("observations", observations);
  QM_FIELD("unlocated", unlocated);
  QM_FIELD("alerts", alert_count);
  QM_FIELD("storage_errors", storage_errors);
  QM_FIELD("dropped", dropped);
  QM_FIELD("invalid", invalid);
  QM_FIELD("elapsed_s", elapsed_s);
  QM_FIELD("baud", gps_baud);
  QM_FIELD("saturated", saturated);
  QM_FIELD("recent_count", recent_count);
  QM_FIELD("alert_pages", alerts_count);
  QM_FIELD("gps_errors", gps_errors);
  QM_FIELD("alert_suppressed", alert_suppressed);
#undef QM_FIELD
  ok = (cJSON_AddNumberToObject(json,
                                "quiet_s",
                                view->quiet && (int32_t)(view->quiet_until_ms - now) > 0
                                    ? (view->quiet_until_ms - now + 999U) / 1000U
                                    : 0) != NULL) &&
       ok;
  ok = (cJSON_AddNumberToObject(json, "active", quartermaster_service_active()) != NULL) && ok;
  ok = (cJSON_AddNumberToObject(json, "owner", quartermaster_service_owner()) != NULL) && ok;
  ok = (cJSON_AddStringToObject(json, "message", view->message) != NULL) && ok;
  if (view->has_fix) {
    ok = (cJSON_AddNumberToObject(json, "latitude", view->fix.latitude) != NULL) && ok;
    ok = (cJSON_AddNumberToObject(json, "longitude", view->fix.longitude) != NULL) && ok;
    ok = (cJSON_AddNumberToObject(json, "satellites", view->fix.satellites) != NULL) && ok;
    ok = (cJSON_AddNumberToObject(json, "hdop", view->fix.hdop) != NULL) && ok;
    ok = (cJSON_AddNumberToObject(json, "speed_kmh", view->fix.speed_kmh) != NULL) && ok;
    ok = (cJSON_AddNumberToObject(json, "gps_age_ms", now - view->fix.received_ms) != NULL) && ok;
  }
  return ok;
}
uint8_t host_quartermaster_handle(uint16_t command,
                                  const uint8_t *payload,
                                  uint16_t length,
                                  uint8_t *out,
                                  uint16_t capacity,
                                  uint16_t *out_length) {
  if (out_length == NULL)
    return SPI_STATUS_INVALID_ARG;
  *out_length = 0;
  if (payload == NULL || length < QM_HOST_PAYLOAD_BYTES || out == NULL ||
      capacity < QM_HOST_REPLY_BYTES)
    return SPI_STATUS_INVALID_ARG;
  bool key_write = command == SPI_ID_HOST_QUARTERMASTER_CONTROL && payload[0] == QM_HOST_KEY_SET;
  if (key_write) {
    if (length < QM_HOST_KEY_HEADER || length > QM_HOST_KEY_HEADER + QM_KEY_MAX_BYTES ||
        !qm_credentials_valid((qm_credential_t)payload[1],
                              (const char *)payload + QM_HOST_KEY_HEADER,
                              length - QM_HOST_KEY_HEADER))
      return SPI_STATUS_INVALID_ARG;
  } else if (length != QM_HOST_PAYLOAD_BYTES)
    return SPI_STATUS_INVALID_ARG;
  uint8_t page = QM_HOST_SUMMARY;
  if (command == SPI_ID_HOST_QUARTERMASTER_CONTROL) {
    esp_err_t error = ESP_ERR_INVALID_ARG;
    if (key_write) {
      error = quartermaster_preferences_set((qm_credential_t)payload[1],
                                            (const char *)payload + QM_HOST_KEY_HEADER,
                                            length - QM_HOST_KEY_HEADER);
      page = QM_HOST_KEYS_PAGE;
    } else if (payload[0] == QM_HOST_START)
      error = quartermaster_service_start(QUARTERMASTER_OWNER_COMPANION);
    else if (payload[0] >= QM_HOST_STOP && payload[0] <= QM_HOST_BAUD)
      error = quartermaster_service_control(QUARTERMASTER_OWNER_COMPANION,
                                            (quartermaster_control_t)(payload[0] - QM_HOST_STOP));
    if (error != ESP_OK)
      return error == ESP_ERR_INVALID_STATE ? SPI_STATUS_BUSY
             : error == ESP_ERR_INVALID_ARG ? SPI_STATUS_INVALID_ARG
                                            : SPI_STATUS_ERROR;
  } else if (command == SPI_ID_HOST_QUARTERMASTER_STATUS) {
    page = payload[0];
    if (page >= QM_HOST_PAGE_COUNT)
      return SPI_STATUS_INVALID_ARG;
  } else
    return SPI_STATUS_UNSUPPORTED;
  quartermaster_service_keepalive();
  qm_snapshot_t *view = heap_caps_malloc(sizeof(*view), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  cJSON *json = cJSON_CreateObject();
  if (view == NULL || json == NULL) {
    free(view);
    cJSON_Delete(json);
    ESP_LOGE(TAG, "Snapshot allocation failed");
    return SPI_STATUS_ERROR;
  }
  quartermaster_service_snapshot(view);
  bool ok = true;
  if (page == QM_HOST_KEYS_PAGE) {
    qm_credentials_status_t status;
    if (quartermaster_preferences_status(&status) != ESP_OK) {
      free(view);
      cJSON_Delete(json);
      return SPI_STATUS_ERROR;
    }
    ok = cJSON_AddNumberToObject(json, "version", 1) != NULL &&
         cJSON_AddNumberToObject(json, "present", status.present) != NULL &&
         cJSON_AddNumberToObject(json, "available", status.available) != NULL &&
         cJSON_AddNumberToObject(json, "sites", qm_credentials_sites(status.present)) != NULL &&
         cJSON_AddBoolToObject(json, "upload_supported", false) != NULL;
  } else if (page == QM_HOST_SUMMARY)
    ok = summary(json, view);
  else if (page < QM_HOST_RECENT_FIRST) {
    size_t index = page - QM_HOST_ALERT_FIRST;
    if (index < view->alerts_count) {
      const qm_alert_t *alert = &view->alerts[index];
      ok = observation_json(json, &alert->observation);
      ok = (cJSON_AddNumberToObject(json, "id", alert->id) != NULL) && ok;
      ok = (cJSON_AddStringToObject(json, "category", qm_category_label(alert->match.category)) !=
            NULL) &&
           ok;
      ok = (cJSON_AddStringToObject(json, "reason", alert->match.reason) != NULL) && ok;
      ok = (cJSON_AddNumberToObject(json, "confidence", alert->match.confidence) != NULL) && ok;
      ok = (cJSON_AddNumberToObject(json, "located", alert->located) != NULL) && ok;
      if (alert->located) {
        ok = (cJSON_AddNumberToObject(json, "latitude", alert->fix.latitude) != NULL) && ok;
        ok = (cJSON_AddNumberToObject(json, "longitude", alert->fix.longitude) != NULL) && ok;
      }
    }
  } else {
    size_t index = page - QM_HOST_RECENT_FIRST;
    if (index < view->recent_count)
      ok = observation_json(json, &view->recent[index]);
  }
  bool printed = ok && cJSON_PrintPreallocated(json, (char *)out, capacity, false);
  if (printed)
    *out_length = (uint16_t)strlen((const char *)out);
  cJSON_Delete(json);
  free(view);
  return printed ? SPI_STATUS_OK : SPI_STATUS_ERROR;
}
