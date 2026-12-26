#!/usr/bin/env bash
# Use Bash as the script interpreter

set -e
# Stop immediately if any command fails

make run
# Build build/kernel.bin (if needed) via Makefile and launch it in QEMU
