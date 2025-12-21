#!/bin/bash
# Script to install cJSON library

set -e

CJSON_VERSION="1.7.18"
CJSON_DIR="cJSON-${CJSON_VERSION}"
CJSON_TAR="${CJSON_DIR}.tar.gz"
CJSON_URL="https://github.com/DaveGamble/cJSON/archive/refs/tags/v${CJSON_VERSION}.tar.gz"
INSTALL_PREFIX="/usr/local"

echo "Checking for cJSON installation..."

# Check if cJSON is already installed
CJSON_INSTALLED=0
if pkg-config --exists libcjson 2>/dev/null; then
    echo "cJSON is already installed via pkg-config"
    CJSON_INSTALLED=1
elif [ -f "${INSTALL_PREFIX}/include/cjson/cJSON.h" ] || [ -f "/usr/include/cjson/cJSON.h" ]; then
    echo "cJSON headers found in system directories"
    CJSON_INSTALLED=1
fi

if [ "$CJSON_INSTALLED" -eq 0 ]; then
    echo "cJSON not found. Installing cJSON ${CJSON_VERSION}..."
    
    # Check for required tools
    if ! command -v wget &> /dev/null && ! command -v curl &> /dev/null; then
        echo "Error: wget or curl is required to download cJSON"
        exit 1
    fi

    if ! command -v make &> /dev/null; then
        echo "Error: make is required to build cJSON"
        exit 1
    fi

    if ! command -v gcc &> /dev/null; then
        echo "Error: gcc is required to build cJSON"
        exit 1
    fi

    # Download cJSON
    echo "Downloading cJSON..."
    if command -v wget &> /dev/null; then
        wget -q "${CJSON_URL}" -O "${CJSON_TAR}"
    else
        curl -L -s "${CJSON_URL}" -o "${CJSON_TAR}"
    fi

    # Extract
    echo "Extracting cJSON..."
    tar -xzf "${CJSON_TAR}"

    # Build and install
    echo "Building cJSON..."
    cd "${CJSON_DIR}"
    mkdir -p build
    cd build
    cmake .. -DENABLE_CJSON_UTILS=On -DENABLE_CJSON_TEST=Off -DCMAKE_INSTALL_PREFIX="${INSTALL_PREFIX}"
    make -j$(nproc)

    # Check if we need sudo for installation
    if [ -w "${INSTALL_PREFIX}" ]; then
        make install
    else
        echo "Installing cJSON (requires sudo)..."
        sudo make install
        sudo ldconfig
    fi

    # Cleanup
    cd ../..
    rm -rf "${CJSON_DIR}" "${CJSON_TAR}"
    
    echo "cJSON ${CJSON_VERSION} installed successfully!"
else
    echo "cJSON installation skipped (already installed)"
fi

echo ""
echo "Installation complete!"

