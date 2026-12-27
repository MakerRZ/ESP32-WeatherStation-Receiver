#include "davis_decoder.h"

#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

#include <algorithm>
#include <cmath>

namespace esphome::davis_decoder {

static const char *const TAG = "davis_decoder";

static constexpr float MAX_CORRECTION_HZ = 40000.0f;
static constexpr uint32_t RECEPTION_WINDOW = 50;  // packets, about 2 minutes

static void publish(sensor::Sensor *s, float value) {
  if (s != nullptr && !std::isnan(value))
    s->publish_state(value);
}

void DavisDecoder::setup() {
  if (this->radio_->is_failed()) {
    ESP_LOGE(TAG, "CC1101 does not respond, check the wiring");
    this->mark_failed();
    return;
  }
  this->rain_pref_ = global_preferences->make_preference<RainState>(fnv1_hash("davis_rain") + this->id_, true);
  this->rain_valid_ = this->rain_pref_.load(&this->rain_state_);
  if (this->rain_valid_)
    publish(this->rain_, this->rain_state_.tips * this->rain_per_tip_);

  this->radio_->register_listener(this);
  this->hopper_.start(millis());
  this->tune_();
  ESP_LOGI(TAG, "Searching for transmitter ID %u", this->id_);
}

void DavisDecoder::loop() {
  if (this->hopper_.poll(millis())) {
    this->retune_ = true;
    if (this->hopper_.tracking()) {
      ESP_LOGD(TAG, "Packet missed (%u in a row)", this->hopper_.missed());
    } else if (this->was_tracking_) {
      ESP_LOGW(TAG, "Transmitter lost, searching again");
      this->was_tracking_ = false;
      this->correction_hz_ = 0;
    }
  }
  if (this->retune_) {
    this->retune_ = false;
    this->tune_();
  }
  this->publish_reception_();
}

void DavisDecoder::tune_() {
  // set_frequency() goes through IDLE back to RX, which recalibrates and also revives a stuck radio
  this->radio_->set_frequency(davis::CHANNELS_HZ[this->hopper_.channel()] + this->correction_hz_);
}

void DavisDecoder::on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t lqi) {
  if (packet.size() < davis::PACKET_LEN)
    return;
  uint8_t data[davis::PACKET_LEN];
  for (size_t i = 0; i < davis::PACKET_LEN; i++)
    data[i] = davis::reverse_bits(packet[i]);

  if (!davis::crc_ok(data)) {
    ESP_LOGV(TAG, "Checksum error, RSSI %.0f dBm", rssi);
    return;
  }

  const davis::Reading r = davis::decode(data);
  ESP_LOGD(TAG, "ID %u type %X: %02X %02X %02X %02X %02X %02X  channel %u  %.0f dBm  %+.1f kHz", r.id, r.type, data[0],
           data[1], data[2], data[3], data[4], data[5], this->hopper_.channel(), rssi, freq_offset / 1000.0f);

  if (r.id != this->id_) {
    ESP_LOGI(TAG, "Heard Davis transmitter ID %u, configured is ID %u", r.id, this->id_);
    return;
  }
  if (!this->hopper_.on_packet(millis())) {
    ESP_LOGD(TAG, "Packet off schedule dropped (another station with the same ID?)");
    return;
  }
  this->retune_ = true;  // done in loop(), the CC1101 driver still has to finish this packet

  if (!this->was_tracking_) {
    this->was_tracking_ = true;
    ESP_LOGI(TAG, "Transmitter ID %u found", this->id_);
  }

  // Slowly follow the crystal offset
  this->correction_hz_ =
      std::clamp(this->correction_hz_ + freq_offset * 0.25f, -MAX_CORRECTION_HZ, MAX_CORRECTION_HZ);

  publish(this->rssi_, rssi);
  publish(this->frequency_offset_, this->correction_hz_ / 1000.0f);
  this->publish_(r);
}

void DavisDecoder::publish_(const davis::Reading &r) {
  publish(this->wind_speed_, r.wind_speed);
  publish(this->wind_direction_, r.wind_direction);
  publish(this->temperature_, r.temperature);
  publish(this->humidity_, r.humidity);
  publish(this->wind_gust_, r.wind_gust);
  publish(this->uv_index_, r.uv_index);
  publish(this->solar_radiation_, r.solar_radiation);
  if (!std::isnan(r.seconds_between_tips)) {
    publish(this->rain_rate_,
            r.seconds_between_tips > 0 ? 3600.0f / r.seconds_between_tips * this->rain_per_tip_ : 0.0f);
  }
  if (r.rain_count >= 0)
    this->handle_rain_(r.rain_count);
  if (this->battery_low_ != nullptr)
    this->battery_low_->publish_state(r.battery_low);
}

void DavisDecoder::handle_rain_(uint8_t count) {
  if (!this->rain_valid_) {
    // Very first start: only remember the counter
    this->rain_state_ = {0, count};
    this->rain_valid_ = true;
    this->rain_pref_.save(&this->rain_state_);
  } else if (count != this->rain_state_.last_count) {
    // Stored state: rain during a restart is not lost
    this->rain_state_.tips += (count - this->rain_state_.last_count) & 0x7F;
    this->rain_state_.last_count = count;
    this->rain_pref_.save(&this->rain_state_);
  }
  publish(this->rain_, this->rain_state_.tips * this->rain_per_tip_);
}

void DavisDecoder::publish_reception_() {
  const uint32_t expected = this->hopper_.expected_total() - this->reported_expected_;
  if (expected < RECEPTION_WINDOW)
    return;
  const uint32_t received = this->hopper_.received_total() - this->reported_received_;
  publish(this->reception_, 100.0f * received / expected);
  this->reported_expected_ += expected;
  this->reported_received_ += received;
}

void DavisDecoder::dump_config() {
  ESP_LOGCONFIG(TAG,
                "Davis Vantage Pro2 decoder:\n"
                "  Transmitter ID: %u\n"
                "  Rain per tip: %.3f mm\n"
                "  Channels: %u (EU)",
                this->id_, this->rain_per_tip_, davis::NUM_CHANNELS);
}

}  // namespace esphome::davis_decoder
