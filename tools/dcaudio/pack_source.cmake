# Packs dcaudio's source (CMakeLists.txt's dcaudio_source target):
#
#   cmake -DSOURCES=<files> -DHT=<dir> -DCHDR=<dir> -DSTAGE=<dir> -DOUT=<file.tar.gz> -P pack_source.cmake
#
# The archive holds one folder, dcaudio-source/: this tool's files, Highly Theoretical and
# libchdr as built (without their Git history), the GPLv3 text, and how to build it.
file(REMOVE_RECURSE "${STAGE}")
set(_root "${STAGE}/dcaudio-source")
file(MAKE_DIRECTORY "${_root}/dcaudio")
file(COPY ${SOURCES} DESTINATION "${_root}/dcaudio")
file(COPY "${HT}/" DESTINATION "${_root}/Highly_Theoretical" PATTERN ".git" EXCLUDE)
file(COPY "${CHDR}/" DESTINATION "${_root}/libchdr" PATTERN ".git" EXCLUDE PATTERN "tests" EXCLUDE)
file(COPY "${HT}/Core/COPYING.txt" DESTINATION "${_root}")
file(WRITE "${_root}/BUILDING.txt"
"dcaudio renders the Dreamcast Skies of Arcadia soundtrack from your own discs, for
Skies Eternal. It is free software under the GNU General Public License, version 3
(COPYING.txt): it links Highly Theoretical (Neill Corlett's Saturn and Dreamcast sound
emulator, GPLv3) and libchdr (BSD), both included here at the commits it was built from.

To build it (CMake 3.25 or newer and a C compiler):

  cmake -S dcaudio -B build -DCMAKE_BUILD_TYPE=Release \\
        -DFETCHCONTENT_SOURCE_DIR_DCAUDIO_HT=$PWD/Highly_Theoretical \\
        -DFETCHCONTENT_SOURCE_DIR_DCAUDIO_CHDR=$PWD/libchdr
  cmake --build build

dcaudio/README.md says how to run it.
")
get_filename_component(_out_dir "${OUT}" DIRECTORY)
file(MAKE_DIRECTORY "${_out_dir}")
execute_process(COMMAND "${CMAKE_COMMAND}" -E tar czf "${OUT}" dcaudio-source
  WORKING_DIRECTORY "${STAGE}" RESULT_VARIABLE _result)
if (NOT _result EQUAL 0)
  message(FATAL_ERROR "could not write ${OUT}")
endif ()
