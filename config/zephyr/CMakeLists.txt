# Register the custom OLED status screen for both Corne halves.
if(CONFIG_ZMK_DISPLAY AND CONFIG_ZMK_DISPLAY_STATUS_SCREEN_CUSTOM)
  target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../boards/shields/corne/custom_status_screen.c)
endif()
