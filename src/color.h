/* color.h - conversions between packed 0xRRGGBB values and float RGB. */
#ifndef RT_COLOR_H
#define RT_COLOR_H

#include "vec3.h"

/* 0xRRGGBB -> RGB with each channel in [0, 1]. */
Vec3 color_from_hex(unsigned long hex);

/* Clamps a channel to [0, 1] and converts it to 0..255. */
unsigned char color_channel_to_byte(float c);

#endif
