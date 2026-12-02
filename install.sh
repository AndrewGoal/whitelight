#!/usr/bin/env bash
# 安装并启动补光灯到电视盒子
set -euo pipefail
cd "$(dirname "$0")"

if [ -z "${TV:-}" ] && [ -f .tv ]; then
  TV="$(tr -d '[:space:]' < .tv)"
fi
: "${TV:?请先设置盒子地址：echo 192.168.1.50:5555 > .tv 或 export TV=192.168.1.50:5555}"

[ -f whitelight.apk ] || ./build.sh

echo "→ 连接 $TV"
adb connect "$TV" >/dev/null 2>&1 || true
adb -s "$TV" wait-for-device

echo "→ 安装"
adb -s "$TV" install -r whitelight.apk

echo "→ 常亮设置（盒子不休眠）"
adb -s "$TV" shell settings put system screen_off_timeout 2147483647 || true

echo "→ 启动"
adb -s "$TV" shell am start -n com.andy.whitelight/.MainActivity
