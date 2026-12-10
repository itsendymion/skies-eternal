#!/usr/bin/env bash
# Installs what the linux-x64-steamdeck preset needs on Ubuntu 22.04, the system the
# Linux download is built on (docs/steam-deck.md): the Build workflow's Steam Deck job
# runs it on GitHub's ubuntu-22.04 runner, and a Steam Deck runs it in a distrobox
# container to build the game on the Deck itself.
#
# Why 22.04: a program needs a C library at least as new as the one it was built against,
# and 22.04's (2.35) is older than any SteamOS 3 or current desktop Linux. Its own
# compilers are too old for the port, so clang 18 comes from apt.llvm.org and GCC 13's
# C++ library (which the preset links in) from the toolchain PPA, CMake 3.25+ from pip.
set -euo pipefail

sudo=""
[ "$(id -u)" -eq 0 ] || sudo="sudo"
export DEBIAN_FRONTEND=noninteractive

$sudo apt-get update
$sudo apt-get install -y --no-install-recommends ca-certificates gnupg wget lsb-release \
  software-properties-common git python3 python3-pip ninja-build binutils file

# GCC 13's libstdc++ (C++20), which clang uses as the newest GCC it finds.
$sudo add-apt-repository -y ppa:ubuntu-toolchain-r/test
# clang 18 and lld.
wget -qO- https://apt.llvm.org/llvm-snapshot.gpg.key | $sudo tee /etc/apt/trusted.gpg.d/apt.llvm.org.asc >/dev/null
echo "deb http://apt.llvm.org/jammy/ llvm-toolchain-jammy-18 main" | $sudo tee /etc/apt/sources.list.d/llvm-18.list >/dev/null
$sudo apt-get update
$sudo apt-get install -y --no-install-recommends g++-13 clang-18 lld-18
$sudo update-alternatives --install /usr/bin/clang clang /usr/bin/clang-18 100
$sudo update-alternatives --install /usr/bin/clang++ clang++ /usr/bin/clang++-18 100
$sudo update-alternatives --install /usr/bin/ld.lld ld.lld /usr/bin/ld.lld-18 100

# SDL builds from source against these headers and opens the libraries at run time.
$sudo apt-get install -y --no-install-recommends \
  libasound2-dev libpulse-dev libaudio-dev libfribidi-dev libjack-dev libsndio-dev \
  libx11-dev libxext-dev libx11-xcb-dev libxrandr-dev libxcursor-dev libxfixes-dev \
  libxi-dev libxss-dev libxtst-dev libxkbcommon-dev libdrm-dev libgbm-dev \
  libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libdbus-1-dev libibus-1.0-dev \
  libudev-dev libthai-dev libpipewire-0.3-dev libwayland-dev libdecor-0-dev liburing-dev

# Into the system's /usr/local (in a distrobox, the container's own), not the home folder
# a container shares with the Deck.
$sudo python3 -m pip install --upgrade "cmake>=3.25,<4"
echo "Ready: $(clang --version | head -1); $(/usr/local/bin/cmake --version | head -1)"
