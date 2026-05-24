# Protocol Notes

This document describes the device protocols used by the custom ESPHome components
and device-specific YAML configs in this repository, as **observed empirically
through reverse engineering**. They are not based on any official documentation
and may be incomplete or inaccurate. They may differ across hardware or firmware
revisions. See the [README](README.md) disclaimer.

Everything here is derived directly from the component source:

- Square D UART protocol — `esphome/components/squared/switch/` and `esphome/components/squared/light/`
- Legrand UART protocol — `esphome/common/legrand/dimmer.yaml` (no custom component; the
  frame bytes are written directly from, and parsed directly in, the YAML)

---

## 1. Square D UART protocol

Used by the Square D **switch** (`SQR141U1WHWM`) and **dimmer** (`SQR226U1WHW`).
The ESP32 replaces the original wireless module and speaks to the device's front-panel / relay microcontroller over a UART.

### 1.1 Physical layer

| Parameter | Value |
|-----------|-------|
| Baud rate | 9600 |
| TX pin    | GPIO17 |
| RX pin    | GPIO16 |
| Framing   | 8N1 (ESPHome UART default) |

### 1.2 Frame format

Every frame is a sequence of bytes ending in a terminator:

```
+----------------+----------+------------+
|  data bytes... | checksum | terminator |
+----------------+----------+------------+
                              0x7E
```

- **Terminator**: `0x7E` marks end-of-frame. The reader accumulates bytes until it
  sees `0x7E`.
- **Checksum**: the second-to-last byte. Computed over the **data bytes only**
  (everything before the checksum byte; the terminator is *not* included).
- **Data bytes**: 1 or more command/payload bytes.

Minimum valid frame is 3 bytes (1 data + checksum + terminator). Frames are
length-validated and then matched against the known commands in §1.4.

### 1.3 Checksum algorithm

A CRC-8 using the Dallas/Maxim polynomial but a **non-standard initial value**:

| Property | Value |
|----------|-------|
| Width    | 8 bits |
| Polynomial | `0x31`, reflected → `0x8C` |
| Init     | `0x2A` *(non-standard; stock Dallas/Maxim uses `0x00`)* |
| Reflected in/out | yes |
| Coverage | all data bytes preceding the checksum byte |

```cpp
static uint8_t checksum(const uint8_t *data, size_t len)  // len = number of data bytes
{
  uint8_t crc = 0x2A;
  for (size_t i = 0; i < len; i++)
  {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; bit++)
      crc = (crc & 0x01) ? static_cast<uint8_t>((crc >> 1) ^ 0x8C) : static_cast<uint8_t>(crc >> 1);
  }
  return crc;
}
```

This was reproduced and verified against every known frame below.

### 1.4 Command reference

Direction is from the ESP32's point of view. The device's second byte encodes role:
`0xC1/0xC2/0x60` are **commands the ESP sends**; `0xA0/0xA1/0xA2` are **reports the
device sends** (e.g. from a physical button press); `0x80` is the ACK.

| Name | Direction | Full frame (hex) | Data bytes | Meaning |
|------|-----------|------------------|------------|---------|
| Setup | ESP → device | `00 60 00 A4 7E` | `00 60 00` | Handshake sent once at boot (dimmer only — see §1.5) |
| Turn ON | ESP → device | `00 C1 01 00 57 7E` | `00 C1 01 00` | Command relay/light on |
| Turn OFF | ESP → device | `00 C1 00 00 93 7E` | `00 C1 00 00` | Command relay/light off |
| Set Brightness | ESP → device | `00 C2 vv 00 cc 7E` | `00 C2 vv 00` | Set dimmer level `vv` (0–100); `cc` = checksum |
| Turn ON (report) | device → ESP | `00 A0 01 00 59 7E` | `00 A0 01 00` | Device reports it turned on (button) |
| Turn OFF (report) | device → ESP | `00 A0 00 00 9D 7E` | `00 A0 00 00` | Device reports it turned off (button) |
| Brightness (report) | device → ESP | `00 A1 vv 00 cc 7E` | `00 A1 vv 00` | Device reports brightness `vv` (0–100); `cc` = checksum  |
| Short reset | device → ESP | `00 A2 04 E0 7E` | `00 A2 04` | Both buttons held ~5 s (LED blinks 1×) |
| Medium reset | device → ESP | `00 A2 02 3D 7E` | `00 A2 02` | Both buttons held ~10 s (LED blinks 2×) → reboot |
| Long reset | device → ESP | `00 A2 03 63 7E` | `00 A2 03` | Both buttons held ~20 s (LED blinks 5×) → factory reset |
| ACK | both ways | `80 D1 7E` | `80` | Acknowledge a received frame |

Brightness is `0–100` on the wire; ESPHome maps that to/from its `0.0–1.0` float.

### 1.5 Handshake / message flow

1. **Boot**: the **dimmer** component sends **Setup** (`00 60 00 A4 7E`). The
   **switch** component does not — it restores its saved state and writes it to
   the device, and has been observed to work without the handshake. Whether the
   switch hardware would also accept/expect Setup is an open question.
2. **ESP-initiated change** (e.g. Home Assistant turns the light on): ESP sends the
   corresponding command (`Turn ON`, `Turn OFF`, `Set Brightness`) and updates its
   own state. It does **not** wait for an ACK.
3. **Device-initiated change** (physical button): the device sends a report
   (`00 A0 ..` / `00 A1 ..`). The ESP:
   - sends an **ACK** (`80 D1 7E`),
   - updates its published state to match.
4. **ACK received** from the device: logged, no action.
5. **Reset frames** (`00 A2 ..`): the ESP ACKs, then:
   - *Short*: logged only.
   - *Medium*: reboots after 1 s (`App.safe_reboot()`).
   - *Long*: clears stored preferences then reboots (factory reset).
6. **Unrecognized but well-formed frame**: ESP ACKs and logs a warning.

To avoid an echo loop, when the ESP publishes a device report it first records the
reported state as the last known device state; `write_state()` only sends commands
when the desired state actually differs from that record, so a device-originated
update arrives with no delta and nothing is bounced back. This comparison relies on
brightness round-tripping exactly, which is why the dimmer platform defaults to
`gamma_correct: 0` and `default_transition_length: 0ms`.

### 1.6 Known quirks

- **Brightness checksum ignored for 0% and 1%.** When sending `Set Brightness` with
  a value ≤ 1, the firmware leaves the checksum byte as `0x00` rather than computing
  it — the device appears to ignore the checksum in that case. For values > 1 the
  checksum is computed normally.
- **The `0x5E` sixth byte.** Occasionally the 6th received byte is `0x5E`, sometimes
  followed by an extra byte (often `0x02`). The meaning is unknown; the component
  treats it as a special case: it reads/logs any extra byte, sends an ACK, and
  resets the receive buffer. See the byte-stuffing hypothesis below.
- **No checksum on the ACK round-trip is required** — ACK is a fixed 3-byte frame.
- **Receive-buffer length is 8 bytes**; a frame that never terminates within 8 bytes
  is discarded to prevent overflow.
- **`0x7E` checksum collision at exactly 45%.** The brightness *report* for 45%
  (`00 A1 2D 00`) computes a checksum of exactly `0x7E` — the frame terminator.
  This is the only brightness value in either direction whose checksum collides
  with `0x7E`. The current frame reader has no unescaping, so however the device
  transmits that frame, it is dropped today: physically dimming to exactly 45%
  will not update the published state (it recovers on the next report). Related
  special values: the *sent* Set Brightness checksum for 66% (`00 C2 42 00`) is
  `0x7D`, and for 73% it is `0x5E`.
- **Byte-stuffing hypothesis (untested).** In HDLC-style framing, a payload byte
  equal to the `0x7E` terminator is escaped on the wire as `0x7D 0x5E` (and a
  literal `0x7D` as `0x7D 0x5D`). If this device does that, the escaped 45%
  report (`00 A1 2D 00 7D 5E 7E`) would arrive with `0x5E` as its 6th byte —
  which is exactly the unexplained `0x5E` special case above. Two hardware
  experiments would confirm or refute this: (1) physically dim to exactly 45%
  and capture the received bytes; (2) set 66% from Home Assistant and check
  whether the device accepts the raw `0x7D` checksum or requires it to be sent
  escaped. Until then the reader keeps the observed behavior: `0x5E` special
  frames are ACKed and discarded.

---

## 2. Legrand UART protocol

Used by the Legrand **dimmer** (`WWMRL51WH`). Unlike the Square D component
above, this is not a custom C++ component — the frame bytes are written
directly from `esphome/common/legrand/dimmer.yaml` using the stock `uart:`,
`output:`, and `light:` platforms. The ESP32 replaces the original wireless module
and speaks to the device's front-panel / relay microcontroller over a UART.

The Legrand **switch** (`WWMRL10WH`, `esphome/common/legrand/switch.yaml`)
does not use this protocol, or any UART. It drives the relay module directly with
momentary GPIO pulses (`on_pin`/`off_pin`, held 100 ms) that mimic a physical button
press, and reads the front-panel toggle button as a plain debounced `binary_sensor`.
There are no wire bytes to reverse-engineer there, so it isn't covered further here.

### 2.1 Physical layer

| Parameter | Value |
|-----------|-------|
| Baud rate | 19200 |
| TX pin    | GPIO18 |
| RX pin    | GPIO19 |
| Framing   | 8N1 (ESPHome UART default) |

### 2.2 Frame format

Every frame is a fixed 4 bytes, with no checksum and no terminator:

```
+------+------+---------+-------+
| 0x55 | 0xAA | command | value |
+------+------+---------+-------+
```

### 2.3 Command reference

Turn ON/OFF and Set Brightness are sent in both directions: ESP → device when
Home Assistant changes the light, and device → ESP when the front-panel buttons
are pressed directly. A fourth frame, the factory-reset report, has only been
observed device → ESP. The YAML parses the device → ESP direction to keep Home
Assistant in sync with physical button presses and to trigger a factory reset
from the front panel.

| Name | Direction | Full frame (hex) | Meaning |
|------|-----------|-------------------|---------|
| Turn ON  | both ways | `55 AA 01 01` | Turn the light on |
| Turn OFF | both ways | `55 AA 01 00` | Turn the light off |
| Set Brightness | both ways | `55 AA 02 vv` | Set brightness level `vv` (1–100) |
| Factory-reset report | device → ESP | `55 AA 03 00` | Front-panel button held ≈10 s; ESP waits 1 s then presses `factory_reset_button` |

Brightness `vv` is computed from ESPHome's `0.0–1.0` float state as
`(uint8_t)(state * 99.0f) + 1`, clamped to 100 — i.e. the wire range is `1–100`;
the output never sends `0`. Incoming reports are converted back to the float
scale with `vv / 100.0f` — e.g. a reported `50` becomes brightness `0.50`. That
is *not* the strict algebraic inverse of the send formula (`(vv - 1) / 99.0f`),
but because `floor(0.99 · vv) + 1 == vv` for every integer `vv` in `1–100`, a
round trip through the device still reproduces the same wire byte despite the
asymmetric formulas.

### 2.4 Message flow / quirks

- **Fire-and-forget, no ACK.** The ESP sends Turn ON/OFF and Set Brightness
  frames and does not wait for or parse any response.
- **No checksum or terminator**, unlike the Square D protocol — frames are
  fixed-length and assumed to always arrive intact. The YAML resyncs on the
  `55 AA` preamble byte-by-byte, since a dropped or extra byte would otherwise
  permanently misalign a fixed-length, terminator-less read.
- **Echo suppression uses two different mechanisms.** For on/off,
  `legrand_known_on_state` is updated to the reported value *before* the
  interval handler calls `turn_on()`/`turn_off()` on the light, so the
  `on_turn_on`/`on_turn_off` automations' own guard (`legrand_known_on_state
  != 1/0`) sees no change and skips re-sending. For brightness, the interval
  handler sets a one-shot `from_device` flag before applying the reported
  value; `write_action` checks that flag first and clears it, unconditionally
  skipping the very next write, then separately compares against
  `legrand_known_level` so an ESP/Home-Assistant-initiated write that happens
  to match the last known level is also suppressed. An unrecognized frame
  explicitly resets `from_device` back to `false` (see below), so a genuine
  physical brightness change isn't permanently swallowed if it arrives
  alongside a frame the parser doesn't understand.
- **Device ignores brightness commands while off.** `write_action` skips
  sending `Set Brightness` whenever `legrand_known_on_state == 0` (last-known
  device state is off), rather than sending a command the device would ignore
  anyway.
- **State is pushed to the device at boot.** The ESP does not query the device.
  It restores its own last saved state (`restore_mode: RESTORE_DEFAULT_OFF`, so
  off if nothing was saved) and sends it: Turn ON followed by Set Brightness, or
  Turn OFF alone. The unknown initial values (`legrand_known_on_state == -1`,
  `legrand_known_level == 0`) match no real state, so these first frames are
  not mistaken for echoes of an earlier state. The on/off frame is sent during
  setup, before any incoming frame is parsed. Set Brightness follows on the
  first loop, so a device report parsed before then would set `from_device` and
  suppress it.
- **Unrecognized frames are logged, not silently dropped.** A `55 AA <cmd>
  <value>` that matches none of the above is logged as a warning and clears
  the `from_device` latch (see echo suppression above).
- **Polling, not event-driven.** Unlike the Square D component, there is no
  custom `UARTDevice` subclass to hook into ESPHome's UART byte stream as it
  arrives. A `10ms interval:` drains and parses `uart_bus`
  instead — the same technique the `dummy_receiver: true` debug option used
  to use just to drain bytes for logging, now doing real parsing instead. This
  is not expected to be fast enough to keep up with genuinely high-throughput
  UART traffic, but is more than adequate for infrequent button-press frames
  at 19200 baud.

---

## Contributing protocol findings

If you extend this, please document new frames the same way: full hex, the data-byte
span the checksum covers, direction, and how you observed it. Do **not** include
manufacturer firmware, datasheets, or other copyrighted material — findings should
come from your own black-box observation of hardware you own.
