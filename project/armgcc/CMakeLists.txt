set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_VERSION 1)
cmake_minimum_required(VERSION 3.20)

project(yt_fc100_psdk_control_board C ASM)
set(CMAKE_C_STANDARD 11)

add_compile_options(
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16
    -ffunction-sections
    -fdata-sections
    -fno-common
)

add_link_options(
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16
    -nostartfiles
    -nostdlib
    -Wl,-gc-sections
    -Wl,--print-memory-usage
    -T ${CMAKE_CURRENT_LIST_DIR}/STM32F407RGTX_FLASH.ld
)

add_compile_definitions(
    USE_HAL_DRIVER
    STM32F407xx
)

include_directories(
    ../../Core/Inc
    ../../App/Common/Inc
    ../../App/Bsp/Inc
    ../../App/Protocol/Inc
    ../../App/Service/Inc
    ../../App/Ui/Inc
    ../../App/Psdk/Inc
    ../../App/Psdk/Assets
    ../../ThirdParty/miniclib/include
    ../../ThirdParty/Payload-SDK/psdk_lib/include
    ../../ThirdParty/Payload-SDK/rtos_common/osal
)

file(GLOB_RECURSE MINI_CLIB_SOURCES ../../ThirdParty/miniclib/src/*.c)
file(GLOB_RECURSE APP_COMMON_SOURCES ../../App/Common/Src/*.c)
file(GLOB_RECURSE APP_BSP_SOURCES ../../App/Bsp/Src/*.c)
file(GLOB_RECURSE APP_PROTOCOL_SOURCES ../../App/Protocol/Src/*.c)
file(GLOB_RECURSE APP_SERVICE_SOURCES ../../App/Service/Src/*.c)
file(GLOB_RECURSE APP_UI_SOURCES ../../App/Ui/Src/*.c)
file(GLOB_RECURSE APP_PSDK_SOURCES ../../App/Psdk/Src/*.c)
file(GLOB_RECURSE CORE_SOURCES
    ../../Core/Src/*.c
    ../../Core/Src/*.s
    ../../Core/Src/*.S
)

add_executable(${PROJECT_NAME}.elf
    ${MINI_CLIB_SOURCES}
    ${APP_COMMON_SOURCES}
    ${APP_BSP_SOURCES}
    ${APP_PROTOCOL_SOURCES}
    ${APP_SERVICE_SOURCES}
    ${APP_UI_SOURCES}
    ${APP_PSDK_SOURCES}
    ${CORE_SOURCES}
)

target_link_libraries(${PROJECT_NAME}.elf
    gcc
)

set(HEX_FILE ${PROJECT_BINARY_DIR}/${PROJECT_NAME}.hex)
set(BIN_FILE ${PROJECT_BINARY_DIR}/${PROJECT_NAME}.bin)

add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -Oihex $<TARGET_FILE:${PROJECT_NAME}.elf> ${HEX_FILE}
    COMMAND ${CMAKE_OBJCOPY} -Obinary $<TARGET_FILE:${PROJECT_NAME}.elf> ${BIN_FILE}
    COMMENT "Generating ${HEX_FILE} and ${BIN_FILE}"
)
