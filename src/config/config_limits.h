#pragma once

/* Defaults and allowed ranges for the settings in config.ini. */
#define CONFIG_TOKEN_PLACEHOLDER "YOUR_TOKEN_HERE"

/* Discord's own "PlayStation Network" application. */
#define CONFIG_DEFAULT_APPLICATION_ID "1008890872156405890"

#define CONFIG_DEFAULT_POLL_INTERVAL_SEC 5
#define CONFIG_MIN_POLL_INTERVAL_SEC 1
#define CONFIG_MAX_POLL_INTERVAL_SEC 3600

#define CONFIG_DEFAULT_IDLE_STATUS "PS5 Home Screen"
#define CONFIG_DEFAULT_DETAILS_TEXT "Playing on {platform}"
#define CONFIG_DEFAULT_STATE_TEXT ""

#define CONFIG_DEFAULT_WEB_PORT 9480
#define CONFIG_MIN_WEB_PORT 1024
#define CONFIG_MAX_WEB_PORT 65535
