# Dependencies

## Development platform
- Debian GNU/Linux 13
- C++11
- CMake
- Qt 5

## Required Debian packages

- git
- cmake
- build-essential
- qtbase5-dev
- libqt5charts5-dev
- libqt5svg5-dev
- qttools5-dev

## Install

    sudo ./upstream/scripts/install-dependencies-debian.sh

## Build

From the parent directory:

    cmake -S upstream -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel "$(nproc)"

## Run

    ./build/output/stacer

Build artifacts remain outside the source repository.
