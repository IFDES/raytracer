#include "sphere.h"

#include <math.h>

int sphere_intersect(const Sphere *s, Vec3 origin, Vec3 dir, float *t_out) {
    /* Solve |origin + t*dir - center|^2 = r^2 for t. */
    Vec3 oc = vec3_sub(origin, s->center);
    float a = vec3_dot(dir, dir);
    float b = 2.0f * vec3_dot(dir, oc);
    float c = vec3_dot(oc, oc) - s->radius * s->radius;

    float disc = b * b - 4.0f * a * c;
    if (disc < 0.0f || a == 0.0f) {
        return 0;
    }

    float root = sqrtf(disc);
    float t_near = (-b - root) / (2.0f * a);
    float t_far  = (-b + root) / (2.0f * a);

    if (t_near > 0.0f) {
        *t_out = t_near;
        return 1;
    }
    if (t_far > 0.0f) { /* origin is inside the sphere */
        *t_out = t_far;
        return 1;
    }
    return 0;
}
