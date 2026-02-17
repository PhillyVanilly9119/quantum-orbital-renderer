#!/bin/bash
# Build script
mkdir -p build
cd build
cmake ..
make -j4

# Run
if [ -f ./quantum_renderer ]; then
    echo "Running Quantum Renderer..."
    ./quantum_renderer
else
    echo "Build failed or executable not found."
fi
