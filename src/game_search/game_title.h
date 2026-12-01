#pragma once

/*
 * Store listings decorate names ("ELDEN RING PS4 & PS5", "Grand Theft
 * Auto V (PS4™ & PS5™)"). Removes trademark signs and the platform tail
 * in place, leaving the name a person would say.
 */
void game_title_tidy(char *name);
