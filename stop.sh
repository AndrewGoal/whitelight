#!/usr/bin/env bash
# 退出补光灯（遥控器按「返回」也可以）
set -euo pipefail
cd "$(dirname "$0")"

if [ -z "${TV:-}" ] && [ -f .tv ]; then
  TV="$(tr -d '[:space:]' < .tv)"
fi
: "${TV:?请先设置盒子地址：echo 192.168.1.50:5555 > .tv 或 export TV=192.168.1.50:5555}"

adb connect "$TV" >/dev/null 2>&1 || true
adb -s "$TV" shell am force-stop com.andy.whitelight
