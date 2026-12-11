// This file is part of the CircuitPython project: https://circuitpython.org
//
// SPDX-FileCopyrightText: Copyright (c) 2026 Ghost3379
//
// SPDX-License-Identifier: MIT

#include "supervisor/board.h"
#include "mpconfigboard.h"
#include "driver/gpio.h"

void board_init(void) {
    // Keep MAX98357A audio amplifier in 0.6 uA hardware shutdown until user code enables it.
    gpio_reset_pin(GPIO_NUM_45);
    gpio_set_direction(GPIO_NUM_45, GPIO_MODE_OUTPUT);
    gpio_set_level(GPIO_NUM_45, 0);

    // Default BGS12WN6 RF switch to LOW (onboard Ignion NN02-201 ceramic antenna).
    gpio_reset_pin(GPIO_NUM_10);
    gpio_set_direction(GPIO_NUM_10, GPIO_MODE_OUTPUT);
    gpio_set_level(GPIO_NUM_10, 0);
}

bool board_requests_safe_mode(void) {
    return false;
}

void reset_board(void) {
    // Re-mute audio amp on soft reload to avoid speaker pops or idle current draw.
    gpio_set_direction(GPIO_NUM_45, GPIO_MODE_OUTPUT);
    gpio_set_level(GPIO_NUM_45, 0);
}

void board_deinit(void) {
    // Ensure amp is shut down before deep sleep.
    gpio_set_level(GPIO_NUM_45, 0);
}
