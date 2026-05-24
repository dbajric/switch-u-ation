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

#pragma once

#include "esphome/components/light/light_output.h"
#include "esphome/components/light/light_state.h"
#include "esphome/components/light/light_traits.h"
#include "esphome/components/squared/squared_uart.h"

namespace esphome
{
namespace squared
{
class SquaredDimmer : public SquaredUartDevice, public light::LightOutput
{
 private:
  // Brightness report (device -> ESP): 00 A1 vv 00 cc 7E, vv = 0-100, cc = checksum.
  static constexpr size_t BRIGHTNESS_CMD_LEN = 6;
  static constexpr size_t BRIGHTNESS_CMD_PREFIX_LEN = 2;
  static constexpr uint8_t BRIGHTNESS_CMD_PREFIX[BRIGHTNESS_CMD_PREFIX_LEN] = {0x00, 0xA1};
  static constexpr uint8_t BRIGHTNESS_VALUE_INDEX = 2;

  // Set Brightness command (ESP -> device): 00 C2 vv 00 cc 7E, vv = 0-100, cc = checksum.
  static constexpr size_t SET_BRIGHTNESS_CMD_LEN = 6;
  static constexpr size_t SET_BRIGHTNESS_CMD_PREFIX_LEN = 2;
  static constexpr uint8_t SET_BRIGHTNESS_CMD_PREFIX[SET_BRIGHTNESS_CMD_PREFIX_LEN] = {0x00, 0xC2};
  static constexpr size_t SET_BRIGHTNESS_CHECKSUM_INDEX = SET_BRIGHTNESS_CMD_LEN - 2;

  // For brightness values of 0% and 1% the checksum byte is left as 0x00; the
  // device appears to ignore the checksum in that case. See PROTOCOL.md §1.6.
  static constexpr uint8_t MAX_UNCHECKSUMMED_BRIGHTNESS = 1;

  // Occasionally the 6th received byte is 0x5E, sometimes followed by an extra
  // byte. The meaning is unknown; see intercept_byte() and PROTOCOL.md §1.6.
  static constexpr uint8_t UNKNOWN_5E_BYTE = 0x5E;
  static constexpr size_t UNKNOWN_5E_POSITION = 6;

 public:
  light::LightTraits get_traits() override
  {
    auto traits = light::LightTraits();
    traits.set_supported_color_modes({light::ColorMode::BRIGHTNESS});
    return traits;
  };

  void setup_state(light::LightState* state) override { this->light_state_ = state; }
  void write_state(light::LightState* state) override;

  void setup() override;
  void dump_config() override;

 protected:
  light::LightState* light_state_{nullptr};
  bool last_binary_{false};
  uint8_t last_brightness_{0};

  bool handle_frame(const uint8_t* frame, size_t len) override;
  bool intercept_byte(uint8_t byte) override;

  void publish_state(bool is_on, uint8_t brightness);
};
}  // namespace squared
}  // namespace esphome
