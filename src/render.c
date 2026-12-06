#include "render.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "color.h"

#define SAMPLES_PER_AXIS 3      /* 3x3 supersampling per pixel */
#define SHADOW_FACTOR    0.1f   /* light kept when a point is in shadow */
#define SHADOW_BIAS      0.001f /* offset to stop a surface shadowing itself */

/* Index of the nearest sphere hit by the ray, or -1. Stores the hit distance in *t_out. */
static long nearest_hit(const Scene *scene, Vec3 origin, Vec3 dir, float *t_out) {
    long hit = -1;
    float best = INFINITY;
    for (size_t i = 0; i < scene->sphere_count; i++) {
        float t;
        if (sphere_intersect(&scene->spheres[i], origin, dir, &t) && t < best) {
            best = t;
            hit = (long)i;
        }
    }
    *t_out = best;
    return hit;
}

/* Diffuse light intensity in [0, 1] at a surface point, with hard shadows. */
static float light_intensity(const Scene *scene, Vec3 point, Vec3 normal, long self) {
    Vec3 to_light = vec3_sub(scene->light_pos, point);
    float dist_sq = vec3_length_sq(to_light);
    if (dist_sq == 0.0f) {
        return 1.0f;
    }
    float dist = sqrtf(dist_sq);
    Vec3 light_dir = vec3_scale(to_light, 1.0f / dist);

    float lambert = fmaxf(0.0f, vec3_dot(light_dir, normal));
    float intensity = fminf(1.0f, scene->light_brightness * lambert / dist_sq);

    Vec3 shadow_origin = vec3_add(point, vec3_scale(normal, SHADOW_BIAS));
    for (size_t i = 0; i < scene->sphere_count; i++) {
        float t;
        if ((long)i != self &&
            sphere_intersect(&scene->spheres[i], shadow_origin, light_dir, &t) && t < dist) {
            intensity *= SHADOW_FACTOR;
            break;
        }
    }
    return intensity;
}

/* Color seen along one camera ray (camera sits at the origin, looking down -z). */
static Vec3 trace(const Scene *scene, Vec3 dir) {
    Vec3 origin = vec3(0.0f, 0.0f, 0.0f);
    float t;
    long hit = nearest_hit(scene, origin, dir, &t);
    if (hit < 0) {
        return scene->background;
    }
    const Sphere *s = &scene->spheres[hit];
    Vec3 point = vec3_add(origin, vec3_scale(dir, t));
    Vec3 normal = vec3_normalize(vec3_sub(point, s->center));
    return vec3_scale(s->color, light_intensity(scene, point, normal, hit));
}

int render_scene(const Scene *scene, Image *out) {
    size_t pixels = (size_t)scene->width * (size_t)scene->height;
    out->width = scene->width;
    out->height = scene->height;
    out->rgb = malloc(pixels * 3);
    if (out->rgb == NULL) {
        return -1;
    }

    float vp_h = scene->viewport_height;
    float vp_w = vp_h * ((float)scene->width / (float)scene->height);
    const int n = SAMPLES_PER_AXIS;
    const float inv_samples = 1.0f / (float)(n * n);

    for (int y = 0; y < scene->height; y++) {
        for (int x = 0; x < scene->width; x++) {
            Vec3 sum = vec3(0.0f, 0.0f, 0.0f);
            for (int sy = 0; sy < n; sy++) {
                for (int sx = 0; sx < n; sx++) {
                    /* Sample offsets of -1/3, 0, +1/3 around the pixel center. */
                    float ox = (float)(sx - n / 2) / (float)n;
                    float oy = (float)(sy - n / 2) / (float)n;
                    float px = -vp_w / 2.0f + vp_w * ((float)x + 0.5f + ox) / (float)scene->width;
                    float py =  vp_h / 2.0f - vp_h * ((float)y + 0.5f + oy) / (float)scene->height;
                    Vec3 dir = vec3_normalize(vec3(px, py, -scene->focal_length));
                    sum = vec3_add(sum, trace(scene, dir));
                }
            }
            Vec3 c = vec3_scale(sum, inv_samples);
            unsigned char *p = &out->rgb[((size_t)y * (size_t)scene->width + (size_t)x) * 3];
            p[0] = color_channel_to_byte(c.x);
            p[1] = color_channel_to_byte(c.y);
            p[2] = color_channel_to_byte(c.z);
        }
    }
    return 0;
}

int image_write_ppm(const Image *img, const char *path) {
    FILE *fp = fopen(path, "w");
    if (fp == NULL) {
        fprintf(stderr, "%s: %s\n", path, strerror(errno));
        return -1;
    }

    int ok = fprintf(fp, "P3\n%d %d\n255\n", img->width, img->height) > 0;
    const unsigned char *p = img->rgb;
    for (int y = 0; ok && y < img->height; y++) {
        for (int x = 0; ok && x < img->width; x++, p += 3) {
            ok = fprintf(fp, "%d %d %d%c", p[0], p[1], p[2],
                         x + 1 == img->width ? '\n' : ' ') > 0;
        }
    }

    if (fclose(fp) != 0) {
        ok = 0;
    }
    if (!ok) {
        fprintf(stderr, "%s: write failed\n", path);
        return -1;
    }
    return 0;
}

void image_free(Image *img) {
    free(img->rgb);
    img->rgb = NULL;
}
