cmake_minimum_required(VERSION 3.13)
project(aarch64_qemu LANGUAGES C ASM)

get_filename_component(UNI "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
include("${UNI}/cmake/functions/uniproton_functions.cmake")
import_kconfig("${UNI}/build/uniproton_config/config_armv8_aarch64_qemu/defconfig")
if(NOT CONFIG_OS_OPTION_LIBMICA)
    message(FATAL_ERROR "The QEMU demo requires CONFIG_OS_OPTION_LIBMICA=y")
endif()

# -nostdinc still needs GCC's freestanding C11 headers.
execute_process(COMMAND "${CMAKE_C_COMPILER}" -print-file-name=include
    OUTPUT_VARIABLE COMPILER_BUILTIN_INCLUDE OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE COMPILER_INCLUDE_RESULT)
if(NOT COMPILER_INCLUDE_RESULT EQUAL 0 OR NOT IS_DIRECTORY "${COMPILER_BUILTIN_INCLUDE}")
    message(FATAL_ERROR "Selected compiler does not expose its builtin include directory")
endif()

add_compile_options(-g -O0 -Wall -fno-PIE -fno-common -ffunction-sections -fdata-sections
    "$<$<COMPILE_LANGUAGE:C>:-nostdinc>"
    "$<$<COMPILE_LANGUAGE:C>:-isystem>"
    "$<$<COMPILE_LANGUAGE:C>:${COMPILER_BUILTIN_INCLUDE}>"
    "$<$<COMPILE_LANGUAGE:ASM>:-mgeneral-regs-only>")
add_compile_definitions(_GNU_SOURCE $<$<COMPILE_LANGUAGE:ASM>:ENV_EL1>
    _POSIX_THREADS _POSIX_THREAD_PRIORITY_SCHEDULING _POSIX_PRIORITY_SCHEDULING
    _POSIX_TIMERS _POSIX_CPUTIME _POSIX_THREAD_CPUTIME _POSIX_MONOTONIC_CLOCK
    _POSIX_TIMEOUTS _POSIX_CLOCK_SELECTION _POSIX_THREAD_PRIO_PROTECT
    _UNIX98_THREAD_MUTEX_ATTRIBUTES _POSIX_READER_WRITER_LOCKS)

include_directories(
    config bsp apps/openamp
    "${UNI}/src/arch/include" "${UNI}/src/core/kernel/include" "${UNI}/src/utility/lib/include"
    "${UNI}/src/drivers/pcie" "${UNI}/src/shell/adapter/include" "${UNI}/src/shell/full/include"
    "${UNI}/src/fs/include" "${UNI}/src/component/proxy" "${UNI}/src/component/libmica_adapter/include"
    ${UNIPROTON_INCLUDE_DIRS}
    "${MICA_INSTALL_PREFIX}/include" "${MICA_OPENAMP_ROOT}/include" "${MICA_LIBMETAL_ROOT}/include")

add_subdirectory(apps)
add_subdirectory(bsp)
add_subdirectory(config)
add_subdirectory("${UNI}/src/component/libmica_adapter" libmica_adapter)
add_executable(aarch64_qemu
    $<TARGET_OBJECTS:openamp> $<TARGET_OBJECTS:bsp> $<TARGET_OBJECTS:config>
    $<TARGET_OBJECTS:uniproton_mica_adapter>)
set_target_properties(aarch64_qemu PROPERTIES SUFFIX .elf)
if(CONFIG_OS_OPTION_PROXY)
    add_subdirectory("${UNI}/src/component/proxy" proxy)
    target_sources(aarch64_qemu PRIVATE $<TARGET_OBJECTS:proxy>)
endif()

set(LINKER_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/build/aarch64_qemu.ld")
set_property(TARGET aarch64_qemu APPEND PROPERTY LINK_DEPENDS "${LINKER_SCRIPT}")
target_link_options(aarch64_qemu PRIVATE
    -nostdlib -static -no-pie "-T${LINKER_SCRIPT}"
    LINKER:--build-id=none LINKER:--wrap=memset LINKER:--wrap=memcpy
    LINKER:--undefined=rsc_table_get "LINKER:-Map,${CMAKE_CURRENT_BINARY_DIR}/aarch64_qemu.map")

# Rescan SDK and OS references (including libc and its TTY sink).
target_link_libraries(aarch64_qemu PRIVATE -Wl,--start-group
    "${MICA_INSTALL_PREFIX}/lib/libmica.a"
    "${MICA_OPENAMP_ROOT}/lib/libopen_amp.a"
    "${MICA_LIBMETAL_ROOT}/lib/libmetal.a"
    "${UNI}/output/UniProton/lib/aarch64_qemu/libAARCH64_QEMU.a"
    "${UNI}/output/libboundscheck/lib/aarch64_qemu/libCortexMXsec_c.lib"
    gcc -Wl,--end-group)

if(CONFIG_LOSCFG_SHELL)
    target_link_options(aarch64_qemu PRIVATE
        -uhelp_shellcmd -umemInfo_shellcmd -utaskInfo_shellcmd -uuname_shellcmd
        -uhwi_shellcmd -usem_shellcmd -uswtmr_shellcmd -uqueue_shellcmd -usysteminfo_shellcmd)
    if(CONFIG_OS_OPTION_CPUP)
        target_link_options(aarch64_qemu PRIVATE -ucpup_shellcmd)
    endif()
endif()
