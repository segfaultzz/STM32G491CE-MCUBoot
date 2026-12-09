cmake_minimum_required(VERSION 3.22)

# Example application for the MCUboot bootloader (runs from slot 0).
# Reuses the HAL, CMSIS and startup code of the bootloader project.

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release")
endif()

set(CMAKE_PROJECT_NAME BlinkApp)
project(${CMAKE_PROJECT_NAME})
enable_language(C ASM)

set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(HAL  ${ROOT}/Drivers/STM32G4xx_HAL_Driver)

add_executable(${CMAKE_PROJECT_NAME}
    Src/main.c
    ${ROOT}/startup_stm32g491xx.s
    ${ROOT}/Core/Src/system_stm32g4xx.c
    ${HAL}/Src/stm32g4xx_hal.c
    ${HAL}/Src/stm32g4xx_hal_cortex.c
    ${HAL}/Src/stm32g4xx_hal_gpio.c
    ${HAL}/Src/stm32g4xx_hal_rcc.c
    ${HAL}/Src/stm32g4xx_hal_rcc_ex.c
    ${HAL}/Src/stm32g4xx_hal_pwr.c
    ${HAL}/Src/stm32g4xx_hal_pwr_ex.c
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${ROOT}/Core/Inc                  # stm32g4xx_hal_conf.h
    ${HAL}/Inc
    ${HAL}/Inc/Legacy
    ${ROOT}/Drivers/CMSIS/Device/ST/STM32G4xx/Include
    ${ROOT}/Drivers/CMSIS/Include
)

target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE USE_HAL_DRIVER STM32G491xx)
target_link_libraries(${CMAKE_PROJECT_NAME} m)

# --- Raw binary and MCUboot-signed images -----------------------------------
set(KEY      ${ROOT}/Bootloader/keys/signing-ec256.pem)
set(VERSION  1.0.0 CACHE STRING "Image version passed to imgtool")
set(BIN      ${CMAKE_BINARY_DIR}/${CMAKE_PROJECT_NAME}.bin)
set(SIGN_ARGS --key ${KEY} --header-size 0x200 --align 8 --slot-size 0x32000
              --version ${VERSION} --pad-header)

add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${BIN}
    COMMENT "Creating ${CMAKE_PROJECT_NAME}.bin")

# `cmake --build build/Release --target sign` writes:
#   BlinkApp-signed.bin            upload with smpmgr (goes to slot 1)
#   BlinkApp-signed-confirmed.bin  flash straight to slot 0 with OpenOCD
add_custom_target(sign ALL DEPENDS ${CMAKE_PROJECT_NAME}
    COMMAND imgtool sign ${SIGN_ARGS} ${BIN} ${CMAKE_BINARY_DIR}/${CMAKE_PROJECT_NAME}-signed.bin
    COMMAND imgtool sign ${SIGN_ARGS} --confirm ${BIN} ${CMAKE_BINARY_DIR}/${CMAKE_PROJECT_NAME}-signed-confirmed.bin
    COMMENT "Signing images with imgtool")
