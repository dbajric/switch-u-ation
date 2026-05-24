# Security Policy

## Scope

This project is custom firmware for mains-powered network devices. Issues that
qualify as security vulnerabilities include:

- Ways to control a device (relay/dimmer state) without the configured
  credentials (API encryption key, OTA password, fallback AP password).
- Leaks of configured secrets through logs, the captive portal, or the wire
  protocols.
- Anything that could put the hardware into an unsafe electrical state.

General ESPHome vulnerabilities should be reported to the
[ESPHome project](https://github.com/esphome/esphome/security) — this
repository only carries device configs and external components on top of it.

## Reporting a vulnerability

Please **do not open a public issue for security reports.** Use GitHub's
[private vulnerability reporting](https://docs.github.com/en/code-security/security-advisories/guiding-security-researchers-to-report-vulnerabilities/privately-reporting-a-security-vulnerability)
on this repository ("Security" tab → "Report a vulnerability").

This is a hobbyist project maintained on a best-effort basis: expect an
acknowledgment within a couple of weeks, and please allow a reasonable window
for a fix before public disclosure.

## Hardening recommendations for users

- Keep the `api.encryption.key` section enabled (the examples enable it).
- Set a password on the fallback access point if your device is within reach
  of untrusted networks.
- These devices are designed for use on a trusted local network; do not expose
  them directly to the internet.
