#!/usr/bin/env bash

set -euo pipefail

cd "$(dirname "$0")/.."

mkdir -p dist/linux-arm64
mkdir -p dist/cortex-m7

# ========================================
# BUILD 1: ARM64 LINUX ECU
# ========================================

echo "Building ARM64 Linux ECU"

aarch64-linux-gnu-g++ \
    -std=c++17 \
    -O2 \
    -pthread \
    -I linux_ecu \
    -I hal \
    -I common \
    linux_ecu/main.cpp \
    linux_ecu/perception.cpp \
    hal/radar_stub.cpp \
    hal/virtual_can.cpp \
    -o dist/linux-arm64/linux_ecu.elf

file dist/linux-arm64/linux_ecu.elf

aarch64-linux-gnu-readelf \
    -h dist/linux-arm64/linux_ecu.elf


# ========================================
# BUILD 2: ARM CORTEX-M7 CONTROL MODULE
# ========================================

echo "Building Cortex-M7 control module"

arm-none-eabi-g++ \
    -std=c++17 \
    -mcpu=cortex-m7 \
    -mthumb \
    -mfloat-abi=soft \
    -O2 \
    -ffreestanding \
    -fno-exceptions \
    -fno-rtti \
    -I rtos_ecu \
    -I hal \
    -c rtos_ecu/vehicle_control.cpp \
    -o dist/cortex-m7/vehicle_control.o

arm-none-eabi-ar rcs \
    dist/cortex-m7/libvehicle_control.a \
    dist/cortex-m7/vehicle_control.o

arm-none-eabi-size \
    dist/cortex-m7/vehicle_control.o

arm-none-eabi-readelf \
    -h dist/cortex-m7/vehicle_control.o

echo "Target cross-compilation completed"