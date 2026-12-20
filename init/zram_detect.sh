#!/vendor/bin/sh
#
# SPDX-FileCopyrightText: 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

mem_kb=$(while read -r key val _; do
    if [ "$key" = "MemTotal:" ]; then
        echo "$val"
        break
    fi
done < /proc/meminfo)

if [ -n "$mem_kb" ] && [ "$mem_kb" -le 4500000 ]; then
    setprop vendor.zram.size_mode 4g
else
    setprop vendor.zram.size_mode 75pct
fi
