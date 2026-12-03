# SPDX-License-Identifier: Apache-2.0

# The badge fonts, shared by every badge application. An application pulls
# them in with:
#
#   add_subdirectory(../common/fonts ${CMAKE_CURRENT_BINARY_DIR}/fonts)

target_sources(app PRIVATE
  badge_font_bold_120.c
  badge_font_bold_88.c
  badge_font_bold_64.c
  badge_font_bold_44.c
  badge_font_regular_36.c
  badge_font_regular_26.c
)

target_include_directories(app PRIVATE .)
