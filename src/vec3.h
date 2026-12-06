/* vec3.h - minimal 3D vector math used by the ray tracer. */
#ifndef RT_VEC3_H
#define RT_VEC3_H

typedef struct {
    float x, y, z;
} Vec3;

Vec3  vec3(float x, float y, float z);
Vec3  vec3_add(Vec3 a, Vec3 b);
Vec3  vec3_sub(Vec3 a, Vec3 b);
Vec3  vec3_scale(Vec3 v, float s);
float vec3_dot(Vec3 a, Vec3 b);
float vec3_length_sq(Vec3 v);
float vec3_length(Vec3 v);
/* Returns the zero vector when v has (near) zero length. */
Vec3  vec3_normalize(Vec3 v);

#endif
