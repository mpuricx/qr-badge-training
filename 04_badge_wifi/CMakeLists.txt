# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(badge_wifi)

target_sources(app PRIVATE
  src/main.c
  src/ui.c
  src/battery.c
  src/power.c
  src/details.c
  src/cloud.c
  src/credentials.c
  src/transport_wifi.c
)

# The fonts are shared by all badge applications in this repository.
add_subdirectory(../common/fonts ${CMAKE_CURRENT_BINARY_DIR}/fonts)

# The certificate authority that signed the certificate of Golioth's HTTPS
# gateway (ISRG Root X1, the root of Let's Encrypt). It is public, and is
# compiled into the firmware so that the badge can check who it talks to.
generate_inc_file_for_target(app src/isrgrootx1.der
  ${ZEPHYR_BINARY_DIR}/include/generated/gateway-ca.inc)
