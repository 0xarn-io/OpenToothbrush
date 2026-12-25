set(FW ${CMAKE_CURRENT_LIST_DIR}/../../..)
idf_component_register(
  SRCS control.c motor.c analog.c sensor.c display.c radio.c store.c
       ${FW}/core/app.c ${FW}/core/bridge.c ${FW}/core/cartridge.c ${FW}/core/guard.c
       ${FW}/core/hall.c ${FW}/core/sense.c ${FW}/core/tune.c
       ${FW}/plus/joystick.c ${FW}/plus/readings.c ${FW}/plus/settings.c
       ${FW}/plus/screen.c ${FW}/plus/font.c ${FW}/plus/ui.c ${FW}/plus/link.c
  INCLUDE_DIRS . ${FW}/core ${FW}/plus
  REQUIRES bt esp_adc esp_driver_gpio esp_driver_gptimer esp_driver_i2c esp_driver_ledc
           esp_hal_gpio esp_hal_ledc esp_rom esp_system esp_timer nvs_flash
  LDFRAGMENTS guard.lf)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
# The temperature sensor is on the board, near the charger, and reads warmer than the
# cell. The charger's own thermistor protects the cell. MEASURE.
target_compile_definitions(${COMPONENT_LIB} PRIVATE CFG_CHG_T_MAX=55)
# For a 0.91 inch SSD1306 module on the bench: idf.py -DBENCH_SCREEN=1 build
if(BENCH_SCREEN)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE SCREEN_SSD1306)
endif()
target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_panic_handler")
