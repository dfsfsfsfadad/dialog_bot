#!/bin/bash
set -e

echo "=== DialogHelper Bot Build Script ==="

# Install system dependencies (Ubuntu/Debian)
if command -v apt-get &> /dev/null; then
    echo "Installing dependencies..."
    sudo apt-get install -y \
        cmake \
        g++ \
        libcurl4-openssl-dev \
        libssl-dev \
        libboost-system-dev \
        git \
        2>/dev/null || true
fi

# Configure & build
mkdir -p build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
cd ..

echo ""
echo "✅ Build successful!"
echo ""
echo "=== How to run ==="
echo "export TELEGRAM_BOT_TOKEN=your_telegram_bot_token"
echo "export OPENAI_API_KEY=your_openai_api_key"
echo "./build/dialog_bot"
