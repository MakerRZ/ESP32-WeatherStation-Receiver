// SPDX-License-Identifier: GPL-2.0-or-later
#include "ecowitt_decoder.h"

#include <cinttypes>
#include <cmath>
#include <cstdio>

#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome {
namespace ecowitt_decoder {

static const char *const TAG = "ecowitt";

static constexpr uint32_t REPEAT_MS = 1000;

// FNV-1a over everything that was decoded
static uint32_t reading_hash(const Reading &r) {
  uint32_t hash = 2166136261UL;
  auto add = [&hash](const void *data, size_t len) {
    for (size_t i = 0; i < len; i++)
      hash = (hash ^ static_cast<const uint8_t *>(data)[i]) * 16777619UL;
  };
  add(&r.type, sizeof(r.type));
  add(&r.id, sizeof(r.id));
  add(&r.channel, sizeof(r.channel));
  add(r.values, sizeof(r.values));
  return hash;
}

bool EcowittDevice::matches(const Reading &r) const {
  const bool same_type = this->type_ == r.type || (this->type_ == TYPE_WH24 && r.type == TYPE_WH65);
  return same_type && (this->any_id_ || this->id_ == r.id) && (this->channel_ < 0 || this->channel_ == r.channel);
}

void EcowittDevice::publish(const Reading &r, float rssi, float freq_offset) {
  for (int i = 0; i < FIELD_COUNT; i++) {
    if (this->sensors_[i] != nullptr && !std::isnan(r.values[i]))
      this->sensors_[i]->publish_state(r.values[i]);
  }
  if (this->rssi_ != nullptr)
    this->rssi_->publish_state(rssi);
  if (this->frequency_offset_ != nullptr)
    this->frequency_offset_->publish_state(freq_offset / 1000.0f);
  if (this->battery_low_ != nullptr && r.battery_low >= 0)
    this->battery_low_->publish_state(r.battery_low != 0);
  if (this->raining_ != nullptr && r.raining >= 0)
    this->raining_->publish_state(r.raining != 0);
}

void EcowittDevice::dump_config() const {
  char id[16] = "any";
  if (!this->any_id_)
    snprintf(id, sizeof(id), "0x%" PRIX32, this->id_);
  if (this->channel_ < 0) {
    ESP_LOGCONFIG(TAG, "  %s, ID %s", type_name(this->type_), id);
  } else {
    ESP_LOGCONFIG(TAG, "  %s, ID %s, channel %d", type_name(this->type_), id, this->channel_);
  }
}

void EcowittDecoder::dump_config() {
  ESP_LOGCONFIG(TAG, "Ecowitt decoder:");
  ESP_LOGCONFIG(TAG, "  JSON output: %s", YESNO(this->json_output_));
  ESP_LOGCONFIG(TAG, "  Devices: %u", (unsigned) this->devices_.size());
  for (const auto *device : this->devices_)
    device->dump_config();
}

void EcowittDecoder::print_json_(const Reading &r, float rssi) {
  char buf[64];
  snprintf(buf, sizeof(buf), "{\"model\":\"%s\",\"id\":\"%0*" PRIX32 "\"", type_name(r.type), r.id_digits, r.id);
  std::string line = buf;
  if (r.channel >= 0) {
    snprintf(buf, sizeof(buf), ",\"channel\":%d", r.channel);
    line += buf;
  }
  for (int i = 0; i < FIELD_COUNT; i++) {
    if (std::isnan(r.values[i]))
      continue;
    const FieldInfo &info = field_info(i);
    snprintf(buf, sizeof(buf), ",\"%s\":%.*f", info.key, info.decimals, r.values[i]);
    line += buf;
  }
  if (r.raining >= 0)
    line += r.raining ? ",\"raining\":true" : ",\"raining\":false";
  if (r.battery_low >= 0)
    line += r.battery_low ? ",\"battery_low\":true" : ",\"battery_low\":false";
  if (radio_values_valid(r.type)) {
    snprintf(buf, sizeof(buf), ",\"rssi\":%.1f", rssi);
    line += buf;
  }
  line += "}";
  printf("%s\n", line.c_str());
  fflush(stdout);
}

void EcowittDecoder::on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t /*lqi*/) {
  if (packet.size() < FRAME_BYTES)
    return;

  Reading r;
  const Result result = decode(packet.data(), r);
  if (result != Result::OK) {
    // Unknown sensors and noise. The raw bytes help to add a new sensor type.
    char raw[FRAME_BYTES * 2 + 1];
    for (size_t i = 0; i < FRAME_BYTES; i++)
      snprintf(raw + i * 2, 3, "%02x", packet[i]);
    ESP_LOGV(TAG, "%s: %s", result == Result::BAD_CHECKSUM ? "Checksum mismatch" : "Unknown family", raw);
    return;
  }

  const uint32_t hash = reading_hash(r);
  const uint32_t now = millis();
  const bool repeated = hash == this->last_hash_ && now - this->last_time_ < REPEAT_MS;
  this->last_hash_ = hash;
  this->last_time_ = now;
  if (repeated)
    return;

  EcowittDevice *device = nullptr;
  for (auto *candidate : this->devices_) {
    if (candidate->matches(r)) {
      device = candidate;
      break;
    }
  }
  if (device != nullptr && device->type() == TYPE_WH24)
    convert_to_wh24(r);

  char channel[16] = "";
  if (r.channel >= 0)
    snprintf(channel, sizeof(channel), ", channel %d", r.channel);
  char radio[40] = "";
  if (radio_values_valid(r.type))
    snprintf(radio, sizeof(radio), ", %.0f dBm, offset %.1f kHz", rssi, freq_offset / 1000.0f);
  ESP_LOGI(TAG, "%s, ID 0x%0*" PRIX32 "%s%s%s", type_name(r.type), r.id_digits, r.id, channel, radio,
           device == nullptr ? " (not in devices)" : "");
  for (int i = 0; i < FIELD_COUNT; i++) {
    if (!std::isnan(r.values[i]))
      ESP_LOGD(TAG, "  %s: %.*f", field_info(i).key, field_info(i).decimals, r.values[i]);
  }

  if (this->json_output_)
    this->print_json_(r, rssi);
  if (device != nullptr)
    device->publish(r, rssi, freq_offset);
}

}  // namespace ecowitt_decoder
}  // namespace esphome
