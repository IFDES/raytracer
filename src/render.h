/* render.h - turns a Scene into pixels and writes them as a PPM image. */
#ifndef RT_RENDER_H
#define RT_RENDER_H

#include "scene.h"

typedef struct {
    int width;
    int height;
    unsigned char *rgb; /* width * height * 3 bytes, row-major, top row first */
} Image;

/* Renders the scene into a newly allocated image. Returns 0 or -1 (out of memory). */
int render_scene(const Scene *scene, Image *out);

/* Writes a plain-text (P3) PPM. Returns 0 or -1 on any I/O error. */
int image_write_ppm(const Image *img, const char *path);

void image_free(Image *img);

#endif
