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

#include "squared_uart.h"

#include <cstring>

#include "esphome/core/alloc_helpers.h"
#include "esphome/core/application.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome
{
namespace squared
{
static const char* const TAG = "squared";

void SquaredUartDevice::loop()
{
  while (this->available())
  {
    uint8_t byte;
    if (!this->read_byte(&byte))
    {
      continue;
    }

    buffer_[bytes_read_++] = byte;

    if (this->intercept_byte(byte))
    {
      continue;
    }

    if (byte == CMD_TERMINATOR)
    {
      ESP_LOGD(TAG, "Received: %s", format_hex_pretty(buffer_, bytes_read_).c_str());

      if (bytes_read_ == ACK_CMD_LEN && std::memcmp(buffer_, ACK_CMD, ACK_CMD_LEN) == 0)
      {
        // Received ACK. Do nothing.
        ESP_LOGD(TAG, "Received ACK");
      }
      else
      {
        // Every well-formed non-ACK frame is acknowledged, recognized or not.
        this->ack();

        if (bytes_read_ == SHORT_RESET_CMD_LEN && std::memcmp(buffer_, SHORT_RESET_CMD, SHORT_RESET_CMD_LEN) == 0)
        {
          ESP_LOGI(TAG, "Received Short Reset.");
        }
        else if (bytes_read_ == MEDIUM_RESET_CMD_LEN &&
                 std::memcmp(buffer_, MEDIUM_RESET_CMD, MEDIUM_RESET_CMD_LEN) == 0)
        {
          ESP_LOGI(TAG, "Restarting device in 1 second...");

          set_timeout(1000, []() { App.safe_reboot(); });
        }
        else if (bytes_read_ == LONG_RESET_CMD_LEN && std::memcmp(buffer_, LONG_RESET_CMD, LONG_RESET_CMD_LEN) == 0)
        {
          ESP_LOGI(TAG, "Resetting to factory defaults in 1 second...");

          set_timeout(1000,
                      []()
                      {
                        global_preferences->reset();
                        App.safe_reboot();
                      });
        }
        else if (!this->handle_frame(buffer_, bytes_read_))
        {
          ESP_LOGW(TAG, "Received unrecognized command: %s", format_hex_pretty(buffer_, bytes_read_).c_str());
        }
      }

      this->reset_buffer();
    }

    // Prevent buffer overflow if CMD_TERMINATOR is not received within READ_BUFFER_LEN bytes
    if (bytes_read_ >= READ_BUFFER_LEN)
    {
      this->reset_buffer();
    }
  }
}

void SquaredUartDevice::ack() { this->send_to_device(ACK_CMD, ACK_CMD_LEN, "Ack"); }

void SquaredUartDevice::send_to_device(const uint8_t* data, size_t len, const char* label)
{
  this->write_array(data, len);
  ESP_LOGD(TAG, "Sent to Device (%s): %s", label, format_hex_pretty(data, len).c_str());
}

void SquaredUartDevice::reset_buffer()
{
  std::memset(buffer_, 0, READ_BUFFER_LEN);
  bytes_read_ = 0;
}
}  // namespace squared
}  // namespace esphome
