cmake_minimum_required(VERSION 3.20)

if (NOT DEFINED CMAKE_TOOLCHAIN_FILE OR CMAKE_TOOLCHAIN_FILE STREQUAL "")
    set(
            CMAKE_TOOLCHAIN_FILE
            "${CMAKE_CURRENT_LIST_DIR}/toolchain-aarch64-elf.cmake"
            CACHE FILEPATH "Cross toolchain file for AArch64 bare-metal builds"
            FORCE
    )
endif ()

project(myrasos LANGUAGES C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if (NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif ()

set(KERNEL_LINKER_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/linker.ld")
set(KERNEL_MAP_FILE "${CMAKE_CURRENT_BINARY_DIR}/kernel.map")

if (NOT CMAKE_C_COMPILER_ID STREQUAL "GNU")
    message(FATAL_ERROR "Use a GNU AArch64 bare-metal cross compiler.")
endif ()

add_executable(kernel
        src/start.S
        src/kernel.c
        src/uart.c
        src/uart.h
        src/exception.c
        src/exception.h
        src/exception.S
        src/timer.c
        src/timer.h
        src/timer.S
        src/gic.c
        src/gic.h
        src/mmio.h
)

target_compile_options(kernel PRIVATE
        -Wall
        -Wextra
        -ffreestanding
        -fno-builtin
        $<$<CONFIG:Debug>:-fno-omit-frame-pointer>
        -fno-stack-protector
        -fno-pic
        -fno-pie
        $<$<CONFIG:Debug>:-g3>
        -mgeneral-regs-only
        -march=armv8-a
        $<$<CONFIG:Debug>:-O0>
)

target_link_options(kernel PRIVATE
        -nostdlib
        -T${KERNEL_LINKER_SCRIPT}
        -Wl,--build-id=none
        -Wl,--gc-sections
        -Wl,-Map=${KERNEL_MAP_FILE}
)

set_target_properties(kernel PROPERTIES
        LINK_DEPENDS "${KERNEL_LINKER_SCRIPT}"
        OUTPUT_NAME "kernel"
        SUFFIX ".elf"
)
