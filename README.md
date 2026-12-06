# raytracer

A small ray tracer written in C99 with no dependencies beyond the C standard library and `libm`. It reads a plain-text scene of spheres, a single point light and a colour palette, and writes a PPM image with diffuse shading, hard shadows and 3x3 supersampled anti-aliasing.

![Five coloured spheres resting on a pale floor under a single light](docs/images/still_life.png)

## Gallery

| | |
|---|---|
| ![Spheres in a row casting long shadows from a low light](docs/images/long_shadows.png) | ![Close-up of three spheres at 96x54, enlarged to show anti-aliased edges](docs/images/edges_closeup.png) |
| `scenes/long_shadows.txt`: a low light to the right stretches the shadows across the floor. | `scenes/edges_closeup.txt`: rendered at 96x54 and enlarged 10x so the blended edge pixels are visible. |

Every image above is produced by the program from a scene file in [`scenes/`](scenes/).

## Build and run

Requires a C compiler (gcc or clang) and `make`.

```sh
make
./raytracer scenes/still_life.txt still_life.ppm
```

The output is an ASCII PPM (`P3`). Most image viewers open it directly. To convert to PNG with ImageMagick:

```sh
convert still_life.ppm still_life.png
```

The 960x540 still life renders in about half a second. `make test` runs the smoke tests in `tests/`.

## Scene format

A scene is a whitespace-separated text file, read in this order. A `#` starts a comment that runs to the end of the line.

```text
960 540                  # image width and height in pixels
2.0                      # viewport height (world units)
2.5                      # focal length: distance from camera to viewport
-4.0 6.0 -6.0 70.0       # light position x y z, then brightness
3                        # number of colours
0xD1495B 0xE8C547 0x1B1F3B   # colours as 24-bit hex RGB
2                        # background colour (index into the list above)
2                        # number of spheres
0.0 -1001.0 -12.0 1000.0 1   # sphere: x y z radius colourIndex
-2.6 0.0 -10.0 1.0 0
```

* The camera sits at the origin looking down the negative z axis, so visible objects need negative z.
* Viewport width is derived from the image's aspect ratio. A shorter focal length gives a wider field of view.
* Colour indices count from 0 in the order the colours are listed.
* A floor is just a very large sphere (the first sphere above).
* Invalid input (non-positive sizes, a colour index out of range, malformed numbers) is rejected with an error naming the line.

## How it works

**Primary rays.** The viewport is a rectangle `focal_length` units in front of the camera. For each pixel the program fires rays from the origin through points on that rectangle and keeps the nearest sphere each ray hits.

**Ray-sphere intersection.** A point on the ray is `P(t) = O + tD`. Substituting into the sphere equation `|P - C|^2 = r^2` gives a quadratic in `t`:

```text
a = D·D    b = 2 D·(O - C)    c = (O - C)·(O - C) - r^2
t = (-b ± sqrt(b^2 - 4ac)) / 2a
```

A negative discriminant means a miss. Otherwise the smallest positive root is the visible hit.

**Diffuse shading.** At the hit point the surface normal is `N = normalize(P - C)` and the direction to the light is `L`. Brightness follows Lambert's cosine law with inverse-square falloff, clamped to 1:

```text
intensity = min(1, brightness * max(0, N·L) / distance_to_light^2)
```

The pixel colour is the sphere's colour scaled by that intensity. This is why the floor in the still life fades with distance from the light.

**Shadows.** From each hit point a second ray is cast toward the light, starting a tiny step (0.001) along the normal so it does not immediately re-hit its own surface. If any other sphere blocks it before it reaches the light, the intensity drops to 10%, which gives the dark but not pure-black shadows in the images.

**Anti-aliasing.** Instead of one ray per pixel, each pixel is split into a 3x3 grid and a ray is fired through each sub-cell at offsets of -1/3, 0 and +1/3 of a pixel. The nine colours are averaged, so a pixel that straddles an edge gets a blend of the two sides rather than a hard step. The enlarged close-up in the gallery shows this along every silhouette.

## Project layout

```text
src/        ray tracer source
scenes/     example scenes used for the images above
docs/images rendered examples (PNG)
tests/      smoke tests
Makefile
```

## Possible extensions

Specular highlights, multiple lights, reflections and a movable camera are the natural next steps; each fits into the existing per-sample shading function.
