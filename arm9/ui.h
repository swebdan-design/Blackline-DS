#pragma once
#include <stdbool.h>
#include <stdint.h>
enum { UI_PLAY, UI_TITLE, UI_MENU, UI_RIDE, UI_LINES, UI_BUILD, UI_OPTIONS, UI_CHEATS };
extern int ui_page; extern bool opt_goofy;
void ui_init(void); void ui_step(uint32_t down); void ui_draw(float t); void ui_say(const char *s);
// save.c
void save_init(void); bool save_now(void);
