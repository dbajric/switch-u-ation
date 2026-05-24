/*
 * Copyright 2026 Dinko Bajric
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "dimmer.h"

#include <cstring>

#include "esphome/core/alloc_helpers.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome
{
namespace squared
{
static const char* const TAG = "squared.dimmer";

void SquaredDimmer::setup() { this->send_to_device(SETUP_CMD, SETUP_CMD_LEN, "Setup"); }

bool SquaredDimmer::intercept_byte(uint8_t byte)
{
  // I am unable to figure out what it means when the 6th byte is 0x5E, so for
  // now I am just treating it as a special case.
  //
  // Untested hypothesis: this may be HDLC-style byte stuffing. A checksum equal
  // to the 0x7E terminator would be escaped on the wire as 0x7D 0x5E, and the
  // brightness report for exactly 45% (00 A1 2D 00) computes a checksum of
  // 0x7E. If that is what is happening, these frames are droppable duplicates
  // of a valid report and the 45% report currently never gets published.
  // See PROTOCOL.md §1.6.
  if (bytes_read_ == UNKNOWN_5E_POSITION && byte == UNKNOWN_5E_BYTE)
  {
    if (this->available() > 0)
    {
      // There is an extra character, usually 0x02, after the 0x5E,
      // but I am not sure what is the significance of that character.
      // Just read it and log for now.
      int extra = this->read();
      if (extra >= 0)
      {
        ESP_LOGD(TAG, "Received: %s, Extra char: %s", format_hex_pretty(buffer_, bytes_read_).c_str(),
                 format_hex_pretty(static_cast<uint8_t>(extra)).c_str());
      }
    }

    this->ack();
    this->reset_buffer();

    return true;
  }

  return false;
}

bool SquaredDimmer::handle_frame(const uint8_t* frame, size_t len)
{
  if (len == TURN_ON_RCV_CMD_LEN && std::memcmp(frame, TURN_ON_RCV_CMD, TURN_ON_RCV_CMD_LEN) == 0)
  {
    ESP_LOGI(TAG, "Received Turn ON command");
    // Publishing state is not needed here because the device will send a
    // brightness report after the turn on/off report, which is where the new
    // state gets published.
    last_binary_ = true;
    return true;
  }

  if (len == TURN_OFF_RCV_CMD_LEN && std::memcmp(frame, TURN_OFF_RCV_CMD, TURN_OFF_RCV_CMD_LEN) == 0)
  {
    ESP_LOGI(TAG, "Received Turn OFF command");
    last_binary_ = false;
    return true;
  }

  if (len == BRIGHTNESS_CMD_LEN && std::memcmp(frame, BRIGHTNESS_CMD_PREFIX, BRIGHTNESS_CMD_PREFIX_LEN) == 0)
  {
    // The brightness report is the only command with a dynamic value, so verify
    // the checksum before processing it.
    uint8_t expected = checksum(frame, len - 2);
    uint8_t received = frame[len - 2];
    if (received != expected)
    {
      ESP_LOGW(TAG, "Checksum mismatch: got 0x%02X, expected 0x%02X", received, expected);
      return true;
    }

    uint8_t new_brightness = frame[BRIGHTNESS_VALUE_INDEX];
    ESP_LOGI(TAG, "Received Brightness %u%%", new_brightness);
    this->publish_state(last_binary_, new_brightness);
    return true;
  }

  return false;
}

void SquaredDimmer::write_state(light::LightState* state)
{
  ESP_LOGD(TAG, "Invoking write_state");

  bool binary;
  float brightness;

  state->current_values_as_binary(&binary);
  state->current_values_as_brightness(&brightness);

  // The state represents brightness as a float value from 0.0 (Fully OFF) to
  // 1.0 (Fully ON) but the SquareD dimmer represents it in integer values from
  // 0 (Fully OFF) to 100 (Fully ON). Round rather than truncate so a value
  // published as vv / 100.0 maps back to exactly vv.
  uint8_t new_brightness = static_cast<uint8_t>(brightness * 100.0f + 0.5f);

  ESP_LOGD(TAG, "Binary %d -> %d | Brightness %u -> %u", last_binary_, binary, last_brightness_, new_brightness);

  // Echo suppression invariant: publish_state() records the device-reported
  // state into last_binary_/last_brightness_ *before* performing the light
  // call, so by the time a device-originated update reaches this method there
  // is no delta and nothing is sent back to the device. This requires the
  // brightness round-trip to be exact, which is why the platform defaults to
  // gamma_correct: 0 — any other gamma skews current_values_as_brightness()
  // and every device report would bounce back as a (wrong) command.
  if (last_binary_ != binary)
  {
    if (binary)
    {
      this->send_to_device(TURN_ON_CMD, TURN_ON_CMD_LEN, "Turn On");
    }
    else
    {
      this->send_to_device(TURN_OFF_CMD, TURN_OFF_CMD_LEN, "Turn Off");
    }

    last_binary_ = binary;
  }

  if (last_brightness_ != new_brightness)
  {
    uint8_t cmd[SET_BRIGHTNESS_CMD_LEN] = {
        SET_BRIGHTNESS_CMD_PREFIX[0], SET_BRIGHTNESS_CMD_PREFIX[1], new_brightness, 0x00, 0x00, CMD_TERMINATOR};

    if (new_brightness > MAX_UNCHECKSUMMED_BRIGHTNESS)
    {
      cmd[SET_BRIGHTNESS_CHECKSUM_INDEX] = checksum(cmd, SET_BRIGHTNESS_CHECKSUM_INDEX);
    }

    this->send_to_device(cmd, SET_BRIGHTNESS_CMD_LEN, "Set Brightness");

    last_brightness_ = new_brightness;
  }
}

void SquaredDimmer::publish_state(const bool is_on, const uint8_t brightness)
{
  if (!light_state_)
  {
    return;
  }

  // Record the device-reported state *before* perform() so the write_state()
  // it triggers sees no delta and does not echo the report back as a command.
  // When the device is off, current_values_as_brightness() reports 0, so
  // record 0 to keep the comparison in write_state() exact.
  last_binary_ = is_on;
  last_brightness_ = is_on ? brightness : 0;

  auto call = light_state_->make_call();
  float new_brightness = remap<float, uint8_t>(brightness, 0, 100, 0.0f, 1.0f);
  call.set_state(is_on);
  call.set_brightness(new_brightness);
  call.set_transition_length(0);
  call.perform();
}

void SquaredDimmer::dump_config()
{
  ESP_LOGCONFIG(TAG, "SquareD Dimmer: '%s'", this->light_state_ ? this->light_state_->get_name().c_str() : "");
}
}  // namespace squared
}  // namespace esphome
