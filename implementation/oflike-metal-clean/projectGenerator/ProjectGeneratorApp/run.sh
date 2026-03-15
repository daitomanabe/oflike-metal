#!/bin/bash

# Run ProjectGeneratorApp (SwiftUI)

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"

cd "$SCRIPT_DIR"

# Check if built
if [ ! -f ".build/release/ProjectGeneratorApp" ]; then
    echo "Building first..."
    swift build -c release
fi

# Run the app
.build/release/ProjectGeneratorApp
