
#!/usr/bin/env bash

# Stop if any command fails.
set -e

# Find the directory containing this script.
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

BUILD_DIR="$PROJECT_DIR/build"
APP="$BUILD_DIR/output/stacer"

echo "=== Configuring Stacer-Reborn ==="
cmake -S "$PROJECT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Debug

echo "=== Building Stacer-Reborn ==="
cmake --build "$BUILD_DIR" --parallel "$(nproc)"

echo "=== Launching Stacer-Reborn ==="
"$APP"
