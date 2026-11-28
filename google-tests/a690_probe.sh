#!/usr/bin/env bash
MODE="${1:-full}"
echo "A690BEGIN $MODE"
date -u
nvidia-smi -L 2>&1
nvidia-smi --query-gpu=uuid,name,memory.total,memory.free,driver_version --format=csv,noheader 2>&1
id
hostname
nproc
tr '\0' ' ' < /proc/self/cmdline 2>/dev/null; echo
ls -l /dev/nvidia* 2>/dev/null | head
ldconfig -p 2>/dev/null | grep -E 'libcuda|libnvidia'
lspci -nn 2>/dev/null | grep -i nvidia
cat /proc/driver/nvidia/version 2>/dev/null
nvidia-smi pci.device_id 2>/dev/null
if [ "$MODE" = "full" ]; then
  sleep 250
  echo A690_S2
  date -u
  nvidia-smi -L 2>&1
  nvidia-smi --query-gpu=uuid --format=csv,noheader 2>&1
fi
echo A690END
