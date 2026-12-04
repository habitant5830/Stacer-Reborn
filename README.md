# Stacer-Reborn

A community continuation of the original [Stacer](https://github.com/oguzhaninan/Stacer) Linux system optimizer.

> **Status: Experimental**
>
> The original project was abandoned. This is an independent continuation, not an official upstream release.

## Features

Inherited functionality includes:
- System monitoring
- CPU, memory and disk information
- Process management
- Services management
- Startup applications
- System cleaner
- Package uninstaller

Compatibility and reliability are being reviewed.

## Platform

- Linux
- C++11
- Qt 5
- CMake

Debian GNU/Linux 13 is the initial development platform.

## Dependencies

See [DEPENDENCIES.md](DEPENDENCIES.md).

Install Debian dependencies from the project parent directory:

    sudo ./upstream/scripts/install-dependencies-debian.sh

## Build

Run from the directory containing upstream:

    cmake -S upstream -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel "$(nproc)"

## Run

    ./build/output/stacer

Build artifacts remain outside the source repository.

## Attribution

Originally created by [Oguzhaninan](https://github.com/oguzhaninan/Stacer).
This project builds upon the original work. See LICENSE for licensing terms.
