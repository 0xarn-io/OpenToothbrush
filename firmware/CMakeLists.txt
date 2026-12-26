cmake_minimum_required(VERSION 3.16)
project(opentoothbrush_fw C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS OFF) # the port uses __asm, which works without them

set(CORE core/app.c core/bridge.c core/cartridge.c core/guard.c core/hall.c core/sense.c core/tune.c)

if(CMAKE_CROSSCOMPILING)
  set(PORT port/py32f002a)
  add_executable(firmware.elf ${CORE} port/main.c ${PORT}/port.c ${PORT}/startup.c)
  target_include_directories(firmware.elf PRIVATE core port ${PORT})
  target_compile_options(firmware.elf PRIVATE -mcpu=cortex-m0plus -mthumb -Os -g
    -ffunction-sections -fdata-sections -ffreestanding -Wall -Wextra -Wconversion -Werror)
  target_link_options(firmware.elf PRIVATE -mcpu=cortex-m0plus -mthumb -nostartfiles
    --specs=nano.specs -Wl,--gc-sections -Wl,--fatal-warnings
    -T${CMAKE_SOURCE_DIR}/${PORT}/link.ld -Wl,-Map=firmware.map)
  add_custom_command(TARGET firmware.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex firmware.elf firmware.hex
    COMMAND ${CMAKE_SIZE} firmware.elf)
else()
  enable_testing()
  add_executable(tests ${CORE} plus/touch.c plus/readings.c plus/settings.c plus/screen.c plus/font.c plus/ui.c plus/link.c plus/coach.c plus/speed.c tests/sim.c tests/test_main.c tests/test_core.c tests/test_app.c tests/test_fuzz.c tests/test_plus.c tests/test_ui.c tests/test_coach.c tests/test_speed.c tests/test_touch.c)
  target_include_directories(tests PRIVATE core plus tests)
  if(MSVC)
    target_compile_options(tests PRIVATE /W4 /WX /utf-8)
  else()
    target_compile_options(tests PRIVATE -Wall -Wextra -Werror)
    target_link_libraries(tests PRIVATE m)
  endif()
  add_test(NAME tests COMMAND tests)
endif()
