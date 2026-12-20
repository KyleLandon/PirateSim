#!/usr/bin/env bash
set -euo pipefail

echo "date_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
echo "uname=$(uname -a)"
if [[ -f /etc/os-release ]]; then
  # shellcheck disable=SC1091
  . /etc/os-release
  echo "os=${PRETTY_NAME}"
fi
echo "cpu_count=$(nproc)"
echo "mem_total_kb=$(awk '/MemTotal/{print $2}' /proc/meminfo)"
echo "g++=$(g++ --version | head -1)"
echo "gcc=$(gcc --version | head -1)"
echo "clang=$(clang --version | head -1)"
echo "cmake=$(cmake --version | head -1)"
echo "python3=$(python3 --version)"
echo "git=$(git --version)"
echo "blender=$(command -v blender >/dev/null && blender --version | head -1 || echo missing)"
echo "unreal_editor=$(command -v UnrealEditor >/dev/null && echo present || echo missing)"
echo "nvidia_smi=$(command -v nvidia-smi >/dev/null && nvidia-smi -L || echo missing)"
echo "dri=$(ls /dev/dri 2>/dev/null || echo missing)"
echo "display=${DISPLAY:-unset}"
