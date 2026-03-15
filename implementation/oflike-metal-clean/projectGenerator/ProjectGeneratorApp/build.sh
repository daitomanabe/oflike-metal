#!/bin/bash

# Build script for ProjectGeneratorApp (SwiftUI)

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"

echo "Building ProjectGeneratorApp..."

cd "$SCRIPT_DIR"

# Build with Swift Package Manager
swift build -c release

if [ $? -eq 0 ]; then
    echo ""
    echo "Build complete!"
    echo ""
    echo "To run the app:"
    echo "  swift run -c release"
    echo ""
    echo "Or copy the executable:"
    echo "  cp .build/release/ProjectGeneratorApp ../"
else
    echo ""
    echo "Build failed!"
    exit 1
fi
