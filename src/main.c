/* main.c - command-line entry point: ./raytracer scene.txt out.ppm */
#include <stdio.h>
#include <stdlib.h>

#include "render.h"
#include "scene.h"

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s <scene.txt> <output.ppm>\n", argc > 0 ? argv[0] : "raytracer");
        return EXIT_FAILURE;
    }

    Scene scene;
    if (scene_load(argv[1], &scene) != 0) {
        return EXIT_FAILURE;
    }

    Image img = {0};
    int status = EXIT_FAILURE;
    if (render_scene(&scene, &img) != 0) {
        fprintf(stderr, "out of memory rendering %dx%d image\n", scene.width, scene.height);
    } else if (image_write_ppm(&img, argv[2]) == 0) {
        status = EXIT_SUCCESS;
    }

    image_free(&img);
    scene_free(&scene);
    return status;
}
