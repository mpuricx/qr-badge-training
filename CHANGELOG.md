<!-- SPDX-License-Identifier: Apache-2.0 -->

# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - Unreleased

First version of the badge training, derived from the Zephyr 26.04 LTS
training for the Nucleo-144.

### Added
- `west.yml` importing Canonical's Zephyr 26.04 LTS manifest at tag `26.04.0`
  and adding the `zephyr-xiao-ee05` board module, the `zephyr-ssd1677` display
  driver module and Golioth's Pouch, each pinned to a tag
- `.workshop/zephyr-badge-training.yaml`: Workshop environment with the
  ESP32-S3 toolchain and `init`, `build`, `flash`, `console` and `credentials`
  actions
- `.workshop/board-devices/`: in-project SDK declaring the badge's USB port
- `01_helloworld`, `02_blinky_shell`, `03_badge`, `04_badge_wifi` and
  `05_badge_ble` applications
- `common/fonts/`: Ubuntu font bitmaps for the badge, and `tools/gen_fonts.py`
  which generates them
