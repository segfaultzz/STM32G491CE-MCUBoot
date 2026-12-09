cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME STM32G491CE-MCUBoot)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# MCUboot locations
set(MCUBOOT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/mcuboot)
set(BOOTUTIL_DIR ${MCUBOOT_DIR}/boot/bootutil)
set(BOOTSERIAL_DIR ${MCUBOOT_DIR}/boot/boot_serial)
set(ZCBOR_DIR ${MCUBOOT_DIR}/boot/zcbor)
set(TINYCRYPT_DIR ${MCUBOOT_DIR}/ext/tinycrypt/lib)
set(ASN1_DIR ${MCUBOOT_DIR}/ext/mbedtls-asn1)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Flash map backend (user code)
    Bootloader/Src/boot_app.c
    Bootloader/Src/flash_map_backend.c
    Bootloader/Src/base64.c
    Bootloader/Src/key_table.c

    # MCUboot bootutil (swap/signature code is selected by mcuboot_config.h)
    ${BOOTUTIL_DIR}/src/boot_record.c
    ${BOOTUTIL_DIR}/src/bootutil_area.c
    ${BOOTUTIL_DIR}/src/bootutil_find_key.c
    ${BOOTUTIL_DIR}/src/bootutil_img_hash.c
    ${BOOTUTIL_DIR}/src/bootutil_img_security_cnt.c
    ${BOOTUTIL_DIR}/src/bootutil_loader.c
    ${BOOTUTIL_DIR}/src/bootutil_misc.c
    ${BOOTUTIL_DIR}/src/bootutil_public.c
    ${BOOTUTIL_DIR}/src/caps.c
    ${BOOTUTIL_DIR}/src/encrypted.c
    ${BOOTUTIL_DIR}/src/fault_injection_hardening.c
    ${BOOTUTIL_DIR}/src/image_ecdsa.c
    ${BOOTUTIL_DIR}/src/image_ed25519.c
    ${BOOTUTIL_DIR}/src/image_rsa.c
    ${BOOTUTIL_DIR}/src/image_validate.c
    ${BOOTUTIL_DIR}/src/loader.c
    ${BOOTUTIL_DIR}/src/ram_load.c
    ${BOOTUTIL_DIR}/src/swap_misc.c
    ${BOOTUTIL_DIR}/src/swap_move.c
    ${BOOTUTIL_DIR}/src/swap_offset.c
    ${BOOTUTIL_DIR}/src/swap_scratch.c
    ${BOOTUTIL_DIR}/src/tlv.c

    # MCUboot serial recovery
    ${BOOTSERIAL_DIR}/src/boot_serial.c
    ${BOOTSERIAL_DIR}/src/boot_serial_encryption.c
    ${BOOTSERIAL_DIR}/src/zcbor_bulk.c

    # zcbor (CBOR encoder/decoder used by serial recovery)
    ${ZCBOR_DIR}/src/zcbor_common.c
    ${ZCBOR_DIR}/src/zcbor_decode.c
    ${ZCBOR_DIR}/src/zcbor_encode.c

    # tinycrypt (SHA-256 + ECDSA P-256)
    ${TINYCRYPT_DIR}/source/sha256.c
    ${TINYCRYPT_DIR}/source/utils.c
    ${TINYCRYPT_DIR}/source/ecc.c
    ${TINYCRYPT_DIR}/source/ecc_dsa.c
    ${TINYCRYPT_DIR}/source/ecc_platform_specific.c

    # mbedTLS ASN.1 parser (public key / signature decoding)
    ${ASN1_DIR}/src/asn1parse.c
    ${ASN1_DIR}/src/platform_util.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    Bootloader/Inc
    ${BOOTUTIL_DIR}/include
    ${BOOTUTIL_DIR}/src
    ${BOOTSERIAL_DIR}/include
    ${BOOTSERIAL_DIR}/src
    ${ZCBOR_DIR}/include
    ${TINYCRYPT_DIR}/include
    ${ASN1_DIR}/include
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)
