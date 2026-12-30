# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Automatic rain forecast (buienradar.nl) driving the outer status ring, on clocks that have it enabled (#7)
- Experimental ESP32-C3 SuperMini build for the NeoPixel clock (#14)
- The rain forecast appears about half a minute after a restart, instead of after 5 minutes
- Identify command: two white flashes on the inner ring (cwi-dis/iotsa#133)
- `/buienradar` and its API say why the last failed poll failed, and how many did (#13); breadcrumbs on `/api/status` say which part of drawing the clock was running before a reset (#15)

### Changed

- ESP32 variants are built with Arduino core 4 (cwi-dis/iotsa#327)
- Brightness settings renamed to `maxBrightness` and `minBrightness` (saved settings are converted); the light levels they belong to can be set, and the current brightness and light level read
- Migrated to iotsa v3 API (`IotsaModule` base class, `lateSetup()`, `webHandler()`, bare `api.setup()` paths) (cwi-dis/iotsa#199)
- `platformio.ini` now uses vendored `iotsa-board-*.ini` for board definitions instead of hand-copied board sections (cwi-dis/iotsa#224); esp8266 env renamed `nodemcuv2` → `iotsa_v4`
- esp8266: dropped the `4m3m` flash layout for the nodemcuv2 default (`4m1m`) — restores OTA headroom (the clock only needs ~15KB of LittleFS)
- esp32c3 (crowpanel): now built with `-DESP32C3`, which was previously missing
- Status colour now read via `iotsaStatus.statusColor()` (was `iotsaConfig.getStatusColor()`, moved in cwi-dis/iotsa#243)
- Rain ring uses igor's brighter teal colour and level-based scaling again (#11)
- Hour hand now overlays the minute hand instead of blending with it (#11)
- crowpanel: LovyanGFX now `^1.2.32`, which fixes the 1.2.30 firmware bloat (#10)
- Log lines through iotsa's log macros; the clock-hand debug output is `-DNEOCLOCK_DEBUG_HANDS` (cwi-dis/iotsa#182)

### Removed

- `IotsaStatusInterface`/`application.status` (removed upstream in cwi-dis/iotsa#176) -- `render()` already polled `iotsaStatus.statusColor()` every `loop()`, so the push-based `showStatus()` callback was redundant. No behavior change: the inner ring still shows the same status colour, uniformly across all 12 LEDs, overridden by the alert mechanism when one is playing (cwi-dis/iotsaNeoClock#9)
