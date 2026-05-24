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

#include "switch.h"

#include <cstring>

#include "esphome/core/log.h"

namespace esphome
{
namespace squared
{
static const char* const TAG = "squared.switch";

void SquaredSwitch::setup()
{
  ESP_LOGD(TAG, "Restoring from state...");
  bool initial_state = this->get_initial_state_with_restore_mode().value_or(false);
  this->write_state(initial_state);
}

bool SquaredSwitch::handle_frame(const uint8_t* frame, size_t len)
{
  if (len == TURN_ON_RCV_CMD_LEN && std::memcmp(frame, TURN_ON_RCV_CMD, TURN_ON_RCV_CMD_LEN) == 0)
  {
    ESP_LOGI(TAG, "Received Turn ON");
    this->publish_state(true);
    return true;
  }

  if (len == TURN_OFF_RCV_CMD_LEN && std::memcmp(frame, TURN_OFF_RCV_CMD, TURN_OFF_RCV_CMD_LEN) == 0)
  {
    ESP_LOGI(TAG, "Received Turn OFF");
    this->publish_state(false);
    return true;
  }

  return false;
}

void SquaredSwitch::write_state(bool state)
{
  if (state)
  {
    this->send_to_device(TURN_ON_CMD, TURN_ON_CMD_LEN, "Turn ON");
  }
  else
  {
    this->send_to_device(TURN_OFF_CMD, TURN_OFF_CMD_LEN, "Turn OFF");
  }

  this->publish_state(state);
}

void SquaredSwitch::dump_config() { LOG_SWITCH(TAG, "SquareD Switch", this); }
}  // namespace squared
}  // namespace esphome
