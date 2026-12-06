/* sphere.h - sphere primitive and ray intersection. */
#ifndef RT_SPHERE_H
#define RT_SPHERE_H

#include "vec3.h"

typedef struct {
    Vec3  center;
    float radius;
    Vec3  color; /* linear RGB, each channel in [0, 1] */
} Sphere;

/*
 * Intersects the ray origin + t * dir with the sphere.
 * On a hit in front of the origin (t > 0), stores the nearest such t
 * in *t_out and returns 1. Otherwise returns 0 and leaves *t_out alone.
 */
int sphere_intersect(const Sphere *s, Vec3 origin, Vec3 dir, float *t_out);

#endif
