#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
python3 code/build.py
export ASAN_OPTIONS=detect_leaks=0
flags="-no-pie -g -O1 -Wall -Wno-attributes -Wno-unused-variable -Wno-unused-function -fno-omit-frame-pointer -fsanitize=address,undefined"
gcc $flags code/test.c -o work/test
./work/test
objcopy -I elf32-i386 -O elf64-x86-64 --remove-leading-char work/payload.o work/native.o
nm --defined-only work/native.o | awk '$3 ~ /^_data/ {print $3,substr($3,2)}' >work/names
if [ -s work/names ]; then objcopy --redefine-syms=work/names work/native.o; fi
gcc $flags -Iwork code/test_setup.c work/native.o -Wl,-z,noexecstack -o work/test_setup
./work/test_setup
python3 code/verify.py
