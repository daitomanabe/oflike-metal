#!/bin/bash

# Build script for projectGenerator

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
BUILD_DIR="$SCRIPT_DIR/build"

echo "Building projectGenerator..."

# Create build directory
mkdir -p "$BUILD_DIR"

# Configure and build
cd "$BUILD_DIR"
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release

# Copy to projectGenerator directory
cp "$BUILD_DIR/projectGenerator" "$SCRIPT_DIR/"

echo ""
echo "Build complete!"
echo "Executable: $SCRIPT_DIR/projectGenerator"
echo ""
echo "Usage:"
echo "  ./projectGenerator MyProject"
echo "  ./projectGenerator MyProject -a ofxOsc,ofxGui"
echo "  ./projectGenerator -l   # List available addons"
