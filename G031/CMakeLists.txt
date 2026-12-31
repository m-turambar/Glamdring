cmake_minimum_required(VERSION 3.21)

set(FPU_FLAGS "-mfloat-abi=soft")
set(MCPU_TARGET "cortex-m0")
set(TARGET_MCU STM32G031xx)
set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/STM32G031F8Px_FLASH.ld)

include(${CMAKE_SOURCE_DIR}/../cmake_scripts/toolchain.cmake)

project(G031 C CXX ASM)

include(${CMAKE_SOURCE_DIR}/../cmake_scripts/common_build_steps.cmake)

include(${CMAKE_SOURCE_DIR}/../cmake_scripts/utils.cmake)
build_target(Control)
build_target(Reles)
build_target(Dongle)
build_target(Dongle_4_Relays)
build_target(Dongle_4_OpenDrain)

foreach(TARGET_NAME Control Reles Dongle Dongle_4_Relays)
    target_sources(${TARGET_NAME}.elf PRIVATE inicializacion.cpp)
endforeach()

add_executable(pruebas_FLASH.elf EXCLUDE_FROM_ALL
    $<TARGET_OBJECTS:HAL>
    ${SOURCES}
    ../test/pruebas_FLASH.cpp
)
target_include_directories(pruebas_FLASH.elf PRIVATE ../HAL)
target_link_options(pruebas_FLASH.elf PRIVATE
    "-Wl,-T,${CMAKE_SOURCE_DIR}/../test/pruebas_FLASH.ld"
    "-Wl,-Map=${PROJECT_BINARY_DIR}/pruebas_FLASH.map")
set_property(TARGET pruebas_FLASH.elf APPEND PROPERTY LINK_DEPENDS
    "${CMAKE_SOURCE_DIR}/../test/pruebas_FLASH.ld")