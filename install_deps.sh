#!/bin/bash

# Try to check if we can sudo without password or if user is root
if [ "$EUID" -ne 0 ]; then
  echo "Please run this script with sudo to install dependencies:"
  echo "  sudo ./install_deps.sh"
  echo ""
  echo "Or manually run:"
  echo "  sudo apt-get update"
  echo "  sudo apt-get install -y cmake g++ libglfw3-dev libglew-dev libglm-dev freeglut3-dev mesa-common-dev"
  exit 1
fi

apt-get update
apt-get install -y cmake g++ libglfw3-dev libglew-dev libglm-dev freeglut3-dev mesa-common-dev

echo "Dependencies installed."
