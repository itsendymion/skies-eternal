# Builds the game's own code as the `skies_game` object library: the game, engine and
# MusyX sources under src/game, src/engine and src/musyx.
#
# These were imported from the skiesrebuilt-direct decomp (decision 0021): every unit as
# the port compiled it on 2026-11-14, with its build-time transforms or its override
# applied. They are the port's own code now; the decomp (extern/skiesrebuilt-direct)
# is the read-only reference for what each function does.

include_guard(GLOBAL)

if (NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "The game code needs clang (clang-cl on Windows); found ${CMAKE_C_COMPILER_ID}.")
endif ()

file(GLOB_RECURSE SKIES_GAME_SOURCES CONFIGURE_DEPENDS
  "${PROJECT_SOURCE_DIR}/src/game/*.c"
  "${PROJECT_SOURCE_DIR}/src/engine/*.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/*.c")
# src/musyx/vendor holds sources the MusyX units include, not units of their own.
list(FILTER SKIES_GAME_SOURCES EXCLUDE REGEX "/src/musyx/vendor/")
file(GLOB SKIES_MUSYX_SOURCES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/musyx/*.c")

if (CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
  set(SKIES_CLANG_OPTION_PREFIX "/clang:")
else ()
  set(SKIES_CLANG_OPTION_PREFIX "")
endif ()

# Clang options for the game code, spelled for the clang or clang-cl driver.
function(skies_clang_options target scope)
  foreach (_option IN LISTS ARGN)
    target_compile_options(${target} ${scope}
      "$<$<STREQUAL:${CMAKE_C_COMPILER_FRONTEND_VARIANT},MSVC>:/clang:${_option}>"
      "$<$<NOT:$<STREQUAL:${CMAKE_C_COMPILER_FRONTEND_VARIANT},MSVC>>:${_option}>")
  endforeach ()
endfunction()

# Every MusyX source sees the library's shared state (src/prelude/skies_prelude.h).
set_property(SOURCE ${SKIES_MUSYX_SOURCES} APPEND PROPERTY COMPILE_DEFINITIONS "SKIES_MUSYX_UNIT")

# The MusyX sources that include the library's own headers and sources
# (src/musyx/vendor) take its version and its tentative definitions (-fcommon).
set(SKIES_MUSYX_154_SOURCES
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_802668E0.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_80267CC8.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_8026B1F0.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_8026C6AC.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_8026D5D4.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_80276E70.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_80278464.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_80278E9C.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_802790E8.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_80279548.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_8027970C.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_80279AA8.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_80279CC0.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_8027B758.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_8027BA84.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_8027CB9C.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_8027CDF4.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_8027F374.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_8027FA64.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_8027FF18.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_802805E8.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_80280734.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_80280AE4.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_8028161C.c")
set(SKIES_MUSYX_201_SOURCES
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_80270A98.c"
  "${PROJECT_SOURCE_DIR}/src/musyx/fn_8027116C.c")
set_property(SOURCE ${SKIES_MUSYX_154_SOURCES} APPEND PROPERTY COMPILE_DEFINITIONS
  "MUSY_VERSION_MAJOR=1" "MUSY_VERSION_MINOR=5" "MUSY_VERSION_PATCH=4")
set_property(SOURCE ${SKIES_MUSYX_201_SOURCES} APPEND PROPERTY COMPILE_DEFINITIONS
  "MUSY_VERSION_MAJOR=2" "MUSY_VERSION_MINOR=0" "MUSY_VERSION_PATCH=1")
set_property(SOURCE ${SKIES_MUSYX_154_SOURCES} ${SKIES_MUSYX_201_SOURCES} APPEND PROPERTY INCLUDE_DIRECTORIES
  "${PROJECT_SOURCE_DIR}/src/musyx/vendor/src" "${PROJECT_SOURCE_DIR}/src/musyx/vendor/include")
set_property(SOURCE ${SKIES_MUSYX_154_SOURCES} ${SKIES_MUSYX_201_SOURCES} APPEND PROPERTY COMPILE_OPTIONS
  "${SKIES_CLANG_OPTION_PREFIX}-fcommon")

if (SKIES_FUNCTION_TRACE)
  # The function trace build (docs/coverage.md): each source compiles through a copy in
  # which tools/coverage/wrap.py has put a trace wrapper around every function. The copy
  # keeps the original's line numbers and names it with #line; -iquote finds the headers
  # it includes beside the original.
  set(_traced_sources "")
  foreach (_source IN LISTS SKIES_GAME_SOURCES)
    file(RELATIVE_PATH _relative "${PROJECT_SOURCE_DIR}" "${_source}")
    set(_traced "${CMAKE_BINARY_DIR}/traced/${_relative}")
    get_filename_component(_directory "${_source}" DIRECTORY)
    add_custom_command(OUTPUT "${_traced}"
      COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/coverage/wrap.py" "${_source}" "${_traced}"
      DEPENDS "${_source}" "${PROJECT_SOURCE_DIR}/tools/coverage/wrap.py" "${PROJECT_SOURCE_DIR}/config/names.json"
      VERBATIM)
    foreach (_property IN ITEMS COMPILE_DEFINITIONS INCLUDE_DIRECTORIES COMPILE_OPTIONS)
      get_source_file_property(_value "${_source}" ${_property})
      if (_value)
        set_property(SOURCE "${_traced}" APPEND PROPERTY ${_property} ${_value})
      endif ()
    endforeach ()
    set_property(SOURCE "${_traced}" APPEND PROPERTY COMPILE_OPTIONS "${SKIES_CLANG_OPTION_PREFIX}-iquote${_directory}")
    list(APPEND _traced_sources "${_traced}")
  endforeach ()
  add_library(skies_game OBJECT ${_traced_sources})
  target_compile_definitions(skies_game PRIVATE SKIES_FUNCTION_TRACE=1)
  # SHELL: keeps CMake from merging this -include with the prelude's.
  target_compile_options(skies_game PRIVATE "SHELL:-include \"${PROJECT_SOURCE_DIR}/src/prelude/skies_fn_trace.h\"")
else ()
  add_library(skies_game OBJECT ${SKIES_GAME_SOURCES})
endif ()
target_include_directories(skies_game PRIVATE "${PROJECT_SOURCE_DIR}/src/game/include")
skies_clang_options(skies_game PRIVATE
  -std=gnu99
  -fsigned-char
  -fno-strict-aliasing
  -fwrapv
  -fno-builtin
  -fno-common
  # Retail reads some locals before assigning them (porting rules, "Retail bugs the
  # port must handle"); zero gives each one a defined value.
  -ftrivial-auto-var-init=zero
  # No multiply-add fusing by default, as CodeWarrior's default. A source retail built
  # with -fp_contract on says so in its first line (decision 0013).
  -ffp-contract=off
  -include "${PROJECT_SOURCE_DIR}/src/prelude/skies_prelude.h"
  -Wno-everything
  -Wint-to-pointer-cast
  -Wpointer-to-int-cast
  -Wimplicit-function-declaration
  -Wno-error=implicit-function-declaration
  -Wno-error=int-conversion
  -Wno-error=incompatible-pointer-types
  -Wno-error=incompatible-function-pointer-types
  -Wno-error=return-type)
