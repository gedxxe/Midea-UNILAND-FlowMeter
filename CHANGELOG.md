# Changelog

## Repository setup (2026-12-01)

- Organized the documentation around setup, operation, and the serial data contract.
- Formatted the firmware and tests, and made serial command parsing portable to the Windows host compiler.
- Added host and target build checks and published the project under GNU GPLv3.

## v3.0.0 (2026-11-27)

- Replaced the V2 discovery workflow with an identified, read-only FC03 profile and automatic polling on boot.
- Decoded all six Float32 values from one transaction and reconstructed the standard total in double precision.
- Added freshness-aware OLED pages, automatic link recovery, persistent settings, and bounded flash logs.
- Added captured-response tests and a simulated application run. Counter rollover was exercised with synthetic values.
