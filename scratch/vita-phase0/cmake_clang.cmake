# Compile C sources with Homebrew clang for the Vita's Cortex-A9 (ARMv7-A, hard float),
# with the game code's flags from cmake/SkiesGame.cmake, for VitaSDK's linker.
set(SKIES_VITA_CLANG "/opt/homebrew/opt/llvm/bin/clang" CACHE FILEPATH "clang with an ARM backend")
execute_process(COMMAND ${SKIES_VITA_CLANG} -print-resource-dir OUTPUT_VARIABLE _clang_res OUTPUT_STRIP_TRAILING_WHITESPACE)
set(SKIES_VITA_CLANG_TARGET
  --target=armv7a-none-eabihf -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -mthumb
  -fno-short-enums -ffreestanding -nostdinc
  -isystem $ENV{VITASDK}/arm-vita-eabi/include -isystem ${_clang_res}/include
  -D__vita__)
set(SKIES_VITA_GAME_FLAGS -std=gnu99 -fsigned-char -fno-strict-aliasing -fwrapv -fno-builtin -fno-common
  -ftrivial-auto-var-init=zero -ffp-contract=off -O2 -g)

# skies_clang_objects(<out-list-var> <extra flags list var> src...)
function(skies_clang_objects out extra)
  set(_objs "")
  foreach (_src IN LISTS ARGN)
    get_filename_component(_abs "${_src}" ABSOLUTE)
    string(MD5 _h "${_abs}")
    string(SUBSTRING "${_h}" 0 8 _h)
    get_filename_component(_n "${_src}" NAME_WE)
    set(_obj "${CMAKE_BINARY_DIR}/clang/${_n}_${_h}.o")
    add_custom_command(OUTPUT "${_obj}"
      COMMAND ${SKIES_VITA_CLANG} ${SKIES_VITA_CLANG_TARGET} ${SKIES_VITA_GAME_FLAGS} ${${extra}} -c "${_abs}" -o "${_obj}"
      DEPENDS "${_abs}" IMPLICIT_DEPENDS C "${_abs}" VERBATIM COMMAND_EXPAND_LISTS)
    list(APPEND _objs "${_obj}")
  endforeach ()
  set(${out} ${_objs} PARENT_SCOPE)
endfunction()
