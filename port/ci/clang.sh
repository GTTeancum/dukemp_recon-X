#!/bin/sh
# clang.sh: clang 19 of apt.llvm.org as `clang', for a Debian whose own is older than 18: those cannot limit -ftrivial-auto-var-init to small variables
set -e
. /etc/os-release
curl -sSfLo /etc/apt/trusted.gpg.d/llvm.asc https://apt.llvm.org/llvm-snapshot.gpg.key
echo "8b2a587ffd672c4687e7581dad4b2f6c1bb2ad6b480cd9771ba2ff48e0b8c75d  /etc/apt/trusted.gpg.d/llvm.asc" | sha256sum -c
echo "deb https://apt.llvm.org/$VERSION_CODENAME/ llvm-toolchain-$VERSION_CODENAME-19 main" > /etc/apt/sources.list.d/llvm.list
apt-get update -q
apt-get install -qy --no-install-recommends clang-19
ln -sf /usr/bin/clang-19 /usr/local/bin/clang
ln -sf /usr/bin/clang++-19 /usr/local/bin/clang++
clang --version
