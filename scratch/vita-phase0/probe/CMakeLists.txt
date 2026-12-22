cmake_minimum_required(VERSION 3.16)
if (NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
endif ()
project(skies_phase0_probe C)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)
include(../cmake_clang.cmake)
set(VITA_APP_NAME "Skies Phase 0 Probe")
set(VITA_TITLEID "SKYP00002")
set(VITA_VERSION "01.00")
set(_none "")
skies_clang_objects(CLANG_OBJS _none ../clangobj/clang_part.c)

# The audio benchmark: MusyX (prebuilt by audio/build_musyx.py --target vita
# --include audio/shim32.h into build/musyx-vita), the host DSP and the bank swap
# (src/host/dsp.c, src/formats/musyx_data.c), all compiled by clang.
set(REPO "${CMAKE_SOURCE_DIR}/../../..")
get_filename_component(REPO "${REPO}" ABSOLUTE)
set(_host_flags -DAURORA -DTARGET_PC -std=gnu11 -I${REPO}/src/host -I${REPO}/src/sdk -I${REPO}/src/formats -I${REPO}/extern/aurora/include)
skies_clang_objects(HOST_OBJS _host_flags ${REPO}/src/host/dsp.c ${REPO}/src/formats/musyx_data.c)
set(_bench_flags -std=gnu11)
skies_clang_objects(BENCH_OBJS _bench_flags ../audio/hw.c ../audio/bench.c ../audio/main_vita.c
  ${CMAKE_SOURCE_DIR}/../build/retail/host_layout.c)
file(GLOB MUSYX_OBJS "${CMAKE_SOURCE_DIR}/../build/musyx-vita/*.o")
set_source_files_properties(../build/retail/image_elf.S PROPERTIES LANGUAGE C)
add_executable(probe main.c ../common/debugScreen.c ${CLANG_OBJS} ${HOST_OBJS} ${BENCH_OBJS} ${MUSYX_OBJS}
  ../build/retail/image_elf.S)
target_compile_definitions(probe PRIVATE WITH_AUDIO_BENCH)
target_link_options(probe PRIVATE -Wl,--no-enum-size-warning)
target_include_directories(probe PRIVATE ../common)
target_link_libraries(probe m SceDisplay_stub SceCtrl_stub SceSysmem_stub ScePower_stub)
vita_create_self(eboot.bin probe)
vita_create_vpk(probe.vpk ${VITA_TITLEID} eboot.bin VERSION ${VITA_VERSION} NAME ${VITA_APP_NAME})
