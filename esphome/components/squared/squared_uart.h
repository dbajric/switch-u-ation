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

#include <cinttypes>

#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"

namespace esphome
{
namespace squared
{
/*
  Shared UART framing, command constants, and frame dispatch for the Square D
  switch (SQR141U1WHWM) and dimmer (SQR226U1WHW). See PROTOCOL.md §1 for the
  frame format and message flow.

  The base loop() accumulates bytes until the 0x7E terminator, then handles the
  frames common to both devices (ACK and the three reset reports) and forwards
  everything else to the subclass via handle_frame().
*/
class SquaredUartDevice : public Component, public uart::UARTDevice
{
 public:
  void loop() override;

 protected:
  static constexpr uint8_t CMD_TERMINATOR = 0x7E;

  // Handshake sent once at boot. Currently only the dimmer sends it; the
  // switch has been observed to work without it. See PROTOCOL.md §1.5.
  static constexpr size_t SETUP_CMD_LEN = 5;
  static constexpr uint8_t SETUP_CMD[SETUP_CMD_LEN] = {0x00, 0x60, 0x00, 0xA4, 0x7E};

  static constexpr size_t TURN_ON_CMD_LEN = 6;
  static constexpr uint8_t TURN_ON_CMD[TURN_ON_CMD_LEN] = {0x00, 0xC1, 0x01, 0x00, 0x57, 0x7E};

  static constexpr size_t TURN_ON_RCV_CMD_LEN = 6;
  static constexpr uint8_t TURN_ON_RCV_CMD[TURN_ON_RCV_CMD_LEN] = {0x00, 0xA0, 0x01, 0x00, 0x59, 0x7E};

  static constexpr size_t TURN_OFF_CMD_LEN = 6;
  static constexpr uint8_t TURN_OFF_CMD[TURN_OFF_CMD_LEN] = {0x00, 0xC1, 0x00, 0x00, 0x93, 0x7E};

  static constexpr size_t TURN_OFF_RCV_CMD_LEN = 6;
  static constexpr uint8_t TURN_OFF_RCV_CMD[TURN_OFF_RCV_CMD_LEN] = {0x00, 0xA0, 0x00, 0x00, 0x9D, 0x7E};

  static constexpr size_t ACK_CMD_LEN = 3;
  static constexpr uint8_t ACK_CMD[ACK_CMD_LEN] = {0x80, 0xD1, 0x7E};

  // Short Reset: Both Buttons are pressed for 5 seconds. LED Blinks once.
  static constexpr size_t SHORT_RESET_CMD_LEN = 5;
  static constexpr uint8_t SHORT_RESET_CMD[SHORT_RESET_CMD_LEN] = {0x00, 0xA2, 0x04, 0xE0, 0x7E};

  // Medium Reset: Both Buttons are pressed for 10 seconds. LED Blinks twice.
  static constexpr size_t MEDIUM_RESET_CMD_LEN = 5;
  static constexpr uint8_t MEDIUM_RESET_CMD[MEDIUM_RESET_CMD_LEN] = {0x00, 0xA2, 0x02, 0x3D, 0x7E};

  // Long Reset: Both Buttons are pressed for 20 seconds. LED Blinks five times.
  static constexpr size_t LONG_RESET_CMD_LEN = 5;
  static constexpr uint8_t LONG_RESET_CMD[LONG_RESET_CMD_LEN] = {0x00, 0xA2, 0x03, 0x63, 0x7E};

  static constexpr size_t READ_BUFFER_LEN = 8;
  uint8_t bytes_read_ = 0;
  uint8_t buffer_[READ_BUFFER_LEN] = {};

  // Handles one complete, terminator-delimited frame that is not an ACK or a
  // reset (those are handled in the base loop). The frame has already been
  // ACKed. Returns true if the frame was recognized.
  virtual bool handle_frame(const uint8_t* frame, size_t len) = 0;

  // Called for every received byte after it has been appended to buffer_ and
  // before terminator handling. Returns true if the byte was consumed as a
  // special case; the override is then responsible for calling reset_buffer()
  // once its special frame is complete.
  virtual bool intercept_byte(uint8_t byte) { return false; }

  void ack();
  void send_to_device(const uint8_t* data, size_t len, const char* label = "");
  void reset_buffer();

  /*
    Computes the frame checksum over the first len bytes of data.
    The checksum is a CRC-8 (Dallas/Maxim polynomial with custom init 0x2A, poly 0x8C)

    The checksum function was reverse engineered from the observed Set
    Brightness frames the ESP sends (00 C2 vv 00 cc 7E — note these are the
    *sent* checksums; the received reports 00 A1 vv 00 cc 7E have different
    values because the second byte differs):

     1%=0xB3,  2%=0xE6,  3%=0x22,  4%=0x4C,   5%=0x88,
     6%=0xDD,  7%=0x19,  8%=0x01,  9%=0xC5,  10%=0x90,
    11%=0x54, 12%=0x3A, 13%=0xFE, 14%=0xAB,  15%=0x6F,
    16%=0x9B, 17%=0x5F, 18%=0x0A, 19%=0xCE,  20%=0xA0,
    21%=0x64, 22%=0x31, 23%=0xF5, 24%=0xED,  25%=0x29,
    26%=0x7C, 27%=0xB8, 28%=0xD6, 29%=0x12,  30%=0x47,
    31%=0x83, 32%=0xB6, 33%=0x72, 34%=0x27,  35%=0xE3,
    36%=0x8D, 37%=0x49, 38%=0x1C, 39%=0xD8,  40%=0xC0,
    41%=0x04, 42%=0x51, 43%=0x95, 44%=0xFB,  45%=0x3F,
    46%=0x6A, 47%=0xAE, 48%=0x5A, 49%=0x9E,  50%=0xCB,
    51%=0x0F, 52%=0x61, 53%=0xA5, 54%=0xF0,  55%=0x34,
    56%=0x2C, 57%=0xE8, 58%=0xBD, 59%=0x79,  60%=0x17,
    61%=0xD3, 62%=0x86, 63%=0x42, 64%=0xEC,  65%=0x28,
    66%=0x7D, 67%=0xB9, 68%=0xD7, 69%=0x13,  70%=0x46,
    71%=0x82, 72%=0x9A, 73%=0x5E, 74%=0x0B,  75%=0xCF,
    76%=0xA1, 77%=0x65, 78%=0x30, 79%=0xF4,  80%=0x00,
    81%=0xC4, 82%=0x91, 83%=0x55, 84%=0x3B,  85%=0xFF,
    86%=0xAA, 87%=0x6E, 88%=0x76, 89%=0xB2,  90%=0xE7,
    91%=0x23, 92%=0x4D, 93%=0x89, 94%=0xDC,  95%=0x18,
    96%=0x2D, 97%=0xE9, 98%=0xBC, 99%=0x78, 100%=0x16
  */
  static uint8_t checksum(const uint8_t* data, size_t len)
  {
    uint8_t crc = 0x2A;
    for (size_t i = 0; i < len; i++)
    {
      crc ^= data[i];
      for (uint8_t bit = 0; bit < 8; bit++)
      {
        crc = (crc & 0x01) ? static_cast<uint8_t>((crc >> 1) ^ 0x8C) : static_cast<uint8_t>(crc >> 1);
      }
    }
    return crc;
  }
};
}  // namespace squared
}  // namespace esphome
