# One compiler and target ISA for the QEMU app and its static dependencies.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER "$ENV{TOOLCHAIN_PATH}/bin/aarch64-none-elf-gcc")
set(CMAKE_ASM_COMPILER "${CMAKE_C_COMPILER}")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(PROJECT_SYSTEM uniproton CACHE STRING "OS adapter")
set(PROJECT_SYSTEM_UPPER UNIPROTON)
set(PROJECT_PROCESSOR aarch64 CACHE STRING "Processor")
# Keep the app, UniProton adapter, and MCS libmica header selection in sync.
set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-a53 -mno-outline-atomics -std=gnu11 -ffreestanding -fno-builtin -mcmodel=large -mstrict-align -DLIBMICA_BAREMETAL_GICV3_SGI $ENV{UNIPROTON_INCLUDE_FLAGS}")
set(CMAKE_ASM_FLAGS_INIT "-mcpu=cortex-a53 -mcmodel=large -mstrict-align")
