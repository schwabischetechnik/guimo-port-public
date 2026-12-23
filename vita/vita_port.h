/* Glue between the SDL2 HAL and the PS Vita front end. */
#ifndef VITA_PORT_H
#define VITA_PORT_H
#include <stdbool.h>
#include <stdint.h>
/* Reads the pad and reports changed AT scancodes through key(). */
void vita_pad_poll(bool in_stage, uint64_t now_us, void (*key)(uint8_t sc, bool down));
#endif
