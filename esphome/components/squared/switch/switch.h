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

#include "esphome/components/squared/squared_uart.h"
#include "esphome/components/switch/switch.h"

namespace esphome
{
namespace squared
{
class SquaredSwitch : public SquaredUartDevice, public switch_::Switch
{
 public:
  void setup() override;
  void dump_config() override;

 protected:
  bool handle_frame(const uint8_t* frame, size_t len) override;
  void write_state(bool state) override;
};
}  // namespace squared
}  // namespace esphome
