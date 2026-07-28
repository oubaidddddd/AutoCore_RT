#!/usr/bin/env bash
# Recupere le kernel FreeRTOS et le framework de test Unity si absents
# (utile si vous avez telecharge ce sous-projet sans ces dependances).
set -e
[ -d FreeRTOS-Kernel ] || git clone --depth 1 https://github.com/FreeRTOS/FreeRTOS-Kernel.git
[ -d Unity ] || git clone --depth 1 https://github.com/ThrowTheSwitch/Unity.git
echo "Dependances pretes."
