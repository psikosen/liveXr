#!/bin/bash

# LiveXr Run Script
cd "$(dirname "$0")"

# Check if built
if [ ! -f "build/LiveXr" ]; then
    echo "❌ LiveXr not built yet. Running build.sh first..."
    ./build.sh
fi

# Run the application
echo "🚀 Starting LiveXr..."
./build/LiveXr
