#!/bin/bash

# LiveXr Build Script
set -e

echo "🚀 Building LiveXr - ArXiv Paper Tracker"
echo "========================================="

# Check for required dependencies
echo ""
echo "📦 Checking dependencies..."

# Check for Homebrew
if ! command -v brew &> /dev/null; then
    echo "⚠️  Homebrew not found. Installing..."
    /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
fi

# Install dependencies
echo "📥 Installing/verifying dependencies..."
brew install cmake glfw curl || true

# Create build directory
echo ""
echo "🔨 Building project..."
mkdir -p build
cd build

# Configure with CMake
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build . -j$(sysctl -n hw.ncpu)

echo ""
echo "✅ Build complete!"
echo ""
echo "To run the application:"
echo "  cd build && ./LiveXr"
echo ""
echo "💡 Tips:"
echo "  - Start Ollama for AI summaries: 'ollama serve'"
echo "  - Press Enter to refresh current topic"
echo "  - Topics auto-refresh every hour"
