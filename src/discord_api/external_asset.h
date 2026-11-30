#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * Asks Discord to proxy an image from an outside URL so it can be used
 * as an activity image. On success, asset receives a reference such as
 * "mp:external/..." that goes straight into the presence.
 */
bool external_asset_register(const char *token, const char *application_id,
                             const char *image_url, char *asset,
                             size_t capacity);
