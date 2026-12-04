#!/bin/sh
# PC 単体テスト: 本物の src/app_tftp.c と LittleFS を RAM ブロックデバイスで動かす
set -e
export PATH=/c/Ruby27-x64/msys64/mingw64/bin:$PATH
cd "$(dirname "$0")"
ROOT=../..
mkdir -p build
gcc -std=c99 -O1 -g -Wall -Wextra -Wconversion -Wsign-conversion -Werror \
    -DLFS_NO_MALLOC -DLFS_NO_DEBUG -DLFS_NO_WARN -DLFS_NO_ERROR \
    -Istub -I$ROOT/src -I$ROOT/rx/arm/littlefs -I$ROOT/rx/arm/littlefs/config \
    -c $ROOT/src/app_tftp.c -o build/app_tftp.o
gcc -std=c99 -O1 -g -w -DLFS_NO_MALLOC -DLFS_NO_DEBUG -DLFS_NO_WARN -DLFS_NO_ERROR \
    -Istub -I$ROOT/src -I$ROOT/rx/arm/littlefs -I$ROOT/rx/arm/littlefs/config \
    test_tftp.c stub/stubs.c $ROOT/rx/arm/littlefs/lfs.c $ROOT/rx/arm/littlefs/lfs_util.c build/app_tftp.o \
    -o build/test_tftp.exe
./build/test_tftp.exe
