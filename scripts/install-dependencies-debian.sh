#!/usr/bin/env bash
set -euo pipefail

if [[ "${EUID}" -ne 0 ]]; then
    echo "Run with: sudo $0"
    exit 1
fi

source /etc/os-release

if [[ "${ID:-}" != "debian" ]]; then
    echo "Debian is currently the only supported installer target."
    exit 1
fi

apt-get update
apt-get install -y \
    git cmake build-essential \
    qtbase5-dev libqt5charts5-dev libqt5svg5-dev qttools5-dev

echo "Dependencies installed successfully."
