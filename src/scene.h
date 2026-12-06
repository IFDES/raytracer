/* scene.h - scene description and the text-file loader. */
#ifndef RT_SCENE_H
#define RT_SCENE_H

#include <stddef.h>

#include "sphere.h"
#include "vec3.h"

typedef struct {
    int    width;            /* image size in pixels */
    int    height;
    float  viewport_height;  /* world-space height of the image plane */
    float  focal_length;     /* distance from the camera to the image plane */
    Vec3   light_pos;
    float  light_brightness;
    Vec3   background;
    Sphere *spheres;
    size_t sphere_count;
} Scene;

/*
 * Loads a scene from a text file. On success returns 0 and fills *scene;
 * the caller must release it with scene_free(). On failure returns -1,
 * prints a message to stderr, and leaves *scene empty (safe to free).
 */
int scene_load(const char *path, Scene *scene);

void scene_free(Scene *scene);

#endif
