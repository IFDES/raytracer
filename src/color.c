#include "color.h"

Vec3 color_from_hex(unsigned long hex) {
    return vec3(((hex >> 16) & 0xFF) / 255.0f,
                ((hex >> 8) & 0xFF) / 255.0f,
                (hex & 0xFF) / 255.0f);
}

unsigned char color_channel_to_byte(float c) {
    if (c <= 0.0f) {
        return 0;
    }
    if (c >= 1.0f) {
        return 255;
    }
    return (unsigned char)(c * 255.0f);
}
