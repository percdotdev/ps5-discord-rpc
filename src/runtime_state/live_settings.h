#pragma once

#include "config/config.h"

/*
 * The settings currently in force, shared between the daemon loop and the
 * control panel. Every change bumps a generation counter so the daemon
 * can notice and apply it without a restart.
 */
void live_settings_init(const config *settings);

void live_settings_read(config *settings);

unsigned live_settings_generation(void);

/* Saves the settings to config.ini and puts them in force. 0 on success. */
int live_settings_replace(const config *settings);
