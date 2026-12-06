/*
 * Scene file format (whitespace separated; '#' starts a comment):
 *
 *   width height
 *   viewport_height
 *   focal_length
 *   light_x light_y light_z light_brightness
 *   color_count
 *   0xRRGGBB ...                (color_count entries)
 *   background_color_index
 *   sphere_count
 *   x y z radius color_index    (sphere_count lines)
 *
 * Color indices refer to the palette in the order it is written.
 */
#include "scene.h"

#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "color.h"

#define MAX_DIMENSION 16384
#define MAX_COLORS    4096
#define MAX_SPHERES   100000
#define TOKEN_MAX     64

typedef struct {
    FILE       *fp;
    const char *path;
    int         line;
    char        token[TOKEN_MAX];
} Reader;

static int parse_error(const Reader *r, const char *what) {
    fprintf(stderr, "%s:%d: %s\n", r->path, r->line, what);
    return -1;
}

/* Reads the next whitespace-delimited token, skipping '#' comments.
 * Returns 1 on success, 0 at end of file, -1 if the token is too long. */
static int next_token(Reader *r) {
    int c;
    for (;;) {
        c = fgetc(r->fp);
        if (c == EOF) {
            return 0;
        }
        if (c == '\n') {
            r->line++;
        } else if (c == '#') {
            while ((c = fgetc(r->fp)) != EOF && c != '\n') {
            }
            if (c == EOF) {
                return 0;
            }
            r->line++;
        } else if (!isspace(c)) {
            break;
        }
    }

    size_t len = 0;
    while (c != EOF && !isspace(c) && c != '#') {
        if (len + 1 >= TOKEN_MAX) {
            return -1;
        }
        r->token[len++] = (char)c;
        c = fgetc(r->fp);
    }
    r->token[len] = '\0';
    if (c != EOF) {
        ungetc(c, r->fp);
    }
    return 1;
}

static int read_token(Reader *r, const char *name) {
    int status = next_token(r);
    if (status == 1) {
        return 0;
    }
    char msg[128];
    snprintf(msg, sizeof msg, status == 0 ? "unexpected end of file, expected %s"
                                          : "token too long while reading %s",
             name);
    return parse_error(r, msg);
}

static int read_float(Reader *r, const char *name, float *out) {
    if (read_token(r, name) != 0) {
        return -1;
    }
    char *end;
    errno = 0;
    double v = strtod(r->token, &end);
    if (end == r->token || *end != '\0' || errno == ERANGE || !isfinite(v) ||
        v > FLT_MAX || v < -FLT_MAX) {
        char msg[160];
        snprintf(msg, sizeof msg, "expected a finite number for %s, got '%s'", name, r->token);
        return parse_error(r, msg);
    }
    *out = (float)v;
    return 0;
}

static int read_long(Reader *r, const char *name, int base, long min, long max, long *out) {
    if (read_token(r, name) != 0) {
        return -1;
    }
    char *end;
    errno = 0;
    long v = strtol(r->token, &end, base);
    char msg[192];
    if (end == r->token || *end != '\0' || errno == ERANGE) {
        snprintf(msg, sizeof msg, "expected an integer for %s, got '%s'", name, r->token);
        return parse_error(r, msg);
    }
    if (v < min || v > max) {
        if (base == 16) {
            snprintf(msg, sizeof msg, "%s must be between 0x%06lX and 0x%06lX, got '%s'",
                     name, min, max, r->token);
        } else {
            snprintf(msg, sizeof msg, "%s must be between %ld and %ld, got %ld", name, min, max, v);
        }
        return parse_error(r, msg);
    }
    *out = v;
    return 0;
}

static int read_positive_float(Reader *r, const char *name, float *out) {
    if (read_float(r, name, out) != 0) {
        return -1;
    }
    if (*out <= 0.0f) {
        char msg[128];
        snprintf(msg, sizeof msg, "%s must be greater than 0", name);
        return parse_error(r, msg);
    }
    return 0;
}

static int read_vec3(Reader *r, const char *name, Vec3 *out) {
    return (read_float(r, name, &out->x) == 0 &&
            read_float(r, name, &out->y) == 0 &&
            read_float(r, name, &out->z) == 0) ? 0 : -1;
}

static int parse(Reader *r, Scene *scene, Vec3 **palette_out) {
    long width, height, color_count, bg_index, sphere_count;

    if (read_long(r, "image width", 10, 1, MAX_DIMENSION, &width) != 0 ||
        read_long(r, "image height", 10, 1, MAX_DIMENSION, &height) != 0 ||
        read_positive_float(r, "viewport height", &scene->viewport_height) != 0 ||
        read_positive_float(r, "focal length", &scene->focal_length) != 0 ||
        read_vec3(r, "light position", &scene->light_pos) != 0 ||
        read_float(r, "light brightness", &scene->light_brightness) != 0) {
        return -1;
    }
    if (scene->light_brightness < 0.0f) {
        return parse_error(r, "light brightness must not be negative");
    }
    scene->width = (int)width;
    scene->height = (int)height;

    if (read_long(r, "color count", 10, 1, MAX_COLORS, &color_count) != 0) {
        return -1;
    }
    Vec3 *palette = malloc((size_t)color_count * sizeof *palette);
    if (palette == NULL) {
        return parse_error(r, "out of memory");
    }
    *palette_out = palette; /* freed by the caller on every path */

    for (long i = 0; i < color_count; i++) {
        long hex;
        if (read_long(r, "color (0xRRGGBB)", 16, 0, 0xFFFFFF, &hex) != 0) {
            return -1;
        }
        palette[i] = color_from_hex((unsigned long)hex);
    }

    if (read_long(r, "background color index", 10, 0, color_count - 1, &bg_index) != 0) {
        return -1;
    }
    scene->background = palette[bg_index];

    if (read_long(r, "sphere count", 10, 0, MAX_SPHERES, &sphere_count) != 0) {
        return -1;
    }
    if (sphere_count > 0) {
        scene->spheres = malloc((size_t)sphere_count * sizeof *scene->spheres);
        if (scene->spheres == NULL) {
            return parse_error(r, "out of memory");
        }
    }

    for (long i = 0; i < sphere_count; i++) {
        Sphere *s = &scene->spheres[i];
        long color_index;
        if (read_vec3(r, "sphere center", &s->center) != 0 ||
            read_positive_float(r, "sphere radius", &s->radius) != 0 ||
            read_long(r, "sphere color index", 10, 0, color_count - 1, &color_index) != 0) {
            return -1;
        }
        s->color = palette[color_index];
        scene->sphere_count++;
    }

    int extra = next_token(r);
    if (extra != 0) {
        return parse_error(r, "unexpected data after the last sphere");
    }
    return 0;
}

int scene_load(const char *path, Scene *scene) {
    memset(scene, 0, sizeof *scene);

    Reader r = {0};
    r.path = path;
    r.line = 1;
    r.fp = fopen(path, "r");
    if (r.fp == NULL) {
        fprintf(stderr, "%s: %s\n", path, strerror(errno));
        return -1;
    }

    Vec3 *palette = NULL;
    int status = parse(&r, scene, &palette);
    if (status == 0 && ferror(r.fp)) {
        fprintf(stderr, "%s: read error\n", path);
        status = -1;
    }

    free(palette);
    fclose(r.fp);
    if (status != 0) {
        scene_free(scene);
    }
    return status;
}

void scene_free(Scene *scene) {
    free(scene->spheres);
    scene->spheres = NULL;
    scene->sphere_count = 0;
}
