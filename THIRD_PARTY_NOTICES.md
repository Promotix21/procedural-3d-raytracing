# Third-party notices

## In this repository
The code has no third-party libraries. It uses only the C++ standard library and system threads.

**Pictures of the film.** `assets/film_*.jpg` are frames from *The Connected Agency*, copyright 2026 WebX Expert. They are here to show the finished film. They are **not** covered by the MIT licence. Please ask before you use them.

All other pictures in `assets/` were drawn by the code in this repository and are covered by the MIT licence.

## Methods used in the code
These are published methods. The code was written for this repository.

| Method | Source |
|---|---|
| Ray and triangle test | T. Möller, B. Trumbore, *Fast, Minimum Storage Ray/Triangle Intersection*, 1997 |
| Path tracing | J. T. Kajiya, *The Rendering Equation*, 1986 |
| Mirror strength at flat angles | C. Schlick, *An Inexpensive BRDF Model for Physically-based Rendering*, 1994 |
| Noise filter | H. Dammertz and others, *Edge-Avoiding À-Trous Wavelet Transform for fast Global Illumination Filtering*, 2010 |
| Film-like colour curve | K. Narkowicz, *ACES Filmic Tone Mapping Curve*, 2015 |

## Used by the film, not by this repository
| Resource | Used for | Licence |
|---|---|---|
| [Intel Embree](https://github.com/RenderKit/embree) 4.3.3 | Finding ray hits quickly on the processor | Apache 2.0 |
| [Intel Open Image Denoise](https://github.com/RenderKit/oidn) 2.5 | Removing grain | Apache 2.0 |
| [Poly Haven](https://polyhaven.com/license) | Skies and surface textures | CC0 |
| [ambientCG](https://docs.ambientcg.com/license/) | Surface textures | CC0 |
| [Inter](https://github.com/rsms/inter) | Lettering | SIL Open Font License 1.1 |

## Inspiration
[cpp-3d-styles](https://github.com/petergpt/cpp-3d-styles) by petergpt (MIT licence) was the starting point for the project. No code from it is included here.
