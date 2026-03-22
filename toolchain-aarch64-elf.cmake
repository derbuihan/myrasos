set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(CMAKE_C_COMPILER aarch64-elf-gcc)
set(CMAKE_ASM_COMPILER aarch64-elf-gcc)
set(CMAKE_AR aarch64-elf-ar)
set(CMAKE_OBJCOPY aarch64-elf-objcopy)
set(CMAKE_OBJDUMP aarch64-elf-objdump)
set(CMAKE_RANLIB aarch64-elf-ranlib)

# Avoid linking/running host binaries during compiler checks.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
