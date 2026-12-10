# Writes a C source holding a file's bytes: cmake -DINPUT=<file> -DOUTPUT=<file.c>
# -DSYMBOL=<name> -P EmbedFile.cmake. Defines `const unsigned char SYMBOL[]` and
# `const unsigned long SYMBOL_size`.
file(READ "${INPUT}" _hex HEX)
string(LENGTH "${_hex}" _length)
math(EXPR _size "${_length} / 2")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," _bytes "${_hex}")
string(REGEX REPLACE "((0x..,){32})" "\\1\n" _bytes "${_bytes}")
file(WRITE "${OUTPUT}" "/* Generated from ${INPUT} by cmake/EmbedFile.cmake. */\n"
     "const unsigned char ${SYMBOL}[] = {\n${_bytes}\n};\n"
     "const unsigned long ${SYMBOL}_size = ${_size};\n")
