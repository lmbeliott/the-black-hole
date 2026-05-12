# The Black Hole

*Two black hole simulations built in parallel by Eliott and Victor.*

![Render](blackhole.png)

---

## Overview

Two independent simulations of light bending around a Schwarzschild black hole, sharing a single `params.json` so any parameter change updates both at once.

| | Sim 2D | Sim 3D |
|---|---|---|
| **Language** | Python | C++23 |
| **Renderer** | pygame | Vulkan compute shader |
| **Physics** | RK4 on null geodesics (equatorial plane) | RK4 on null geodesics (full 3D) |
| **Skybox** | — | NASA SVS 16k EXR star map |

Physics uses geometrized units (G = c = 1). The Schwarzschild radius is r_s = 2M and the photon sphere sits at r = 3M — the unstable circular orbit responsible for the Einstein ring visible in the 3D render.

---

## Structure

```
BlackHole Project/
├── panel.py          # tkinter parameter panel (shared)
├── params.json       # shared live config
├── sim2d/
│   └── blackhole.py  # 2D geodesic tracer
└── sim3d/
    ├── CMakeLists.txt
    ├── src/
    │   ├── main.cpp            # Vulkan engine entry point
    │   ├── engine.cppm         # Camera & movement (C++23 module)
    │   └── vulkan/             # Vulkan abstraction (context, init, resources…)
    └── assets/
        ├── raymarcher.slang    # Compute shader — RK4 geodesic integration
        ├── raytracer.slang
        ├── skybox.slang
        ├── cubemap.slang
        ├── gradient.slang
        ├── spaceline.slang
        └── starmap_2020_16k.exr  # NASA SVS star catalog (Git LFS)
```

---

## Parameters

Adjust values in the panel then press **R** in the 2D window to reload. The 3D renderer polls `params.json` every second.

| Key | Effect | Range |
|-----|--------|-------|
| `mass` | Black hole mass — r_s = 2M | 0.5 – 3.5 |
| `distance_s` | Camera / source distance | 10 – 60 |
| `lambda` | RK4 step size for sim 2D | 0.001 – 0.010 |
| `step_3d` | Step factor for the compute shader | 0.005 – 0.05 |

---

## Running the 2D simulation

**Requirements:** Python 3.10+, `pygame`, `numpy`

```bash
pip install pygame numpy
python sim2d/blackhole.py
```

The parameter panel opens automatically. Ray colors:

| Color | Fate |
|-------|------|
| Cyan | Escaped right |
| Purple | Escaped left (gravitational lensing) |
| Red | Captured by the black hole |
| Green | Truncated (max steps reached) |

---

## Building the 3D simulation

**Requirements:** Vulkan 1.4, SDL3, GLM, VMA, Slang, CMake 4+, Ninja, a C++23 compiler with module support (Clang 19+).

```bash
cd sim3d
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/BlackHole
```

**Controls**

| Key / Mouse | Action |
|-------------|--------|
| W A S D | Move |
| Mouse drag | Look around |
| Scroll | Adjust FOV |

---

## Physics

Null geodesics in the Schwarzschild metric are governed by:

```
dr/dλ   = p_r
dφ/dλ   = L / r²
dp_r/dλ = L² (r − 3M) / r⁴
```

where L is the conserved angular momentum (impact parameter) and λ is an affine parameter. Both simulations integrate this system with a 4th-order Runge-Kutta scheme. The 3D shader uses an equivalent formulation in spherical coordinates with adaptive step size proportional to `(r − r_s)`.

---

## Authors

- **Eliott Lambert-Rome** — 2D simulation, panel, physics derivation
- **Victor** — 3D Vulkan engine, compute shaders, camera system

*School project — Gymnase Jean Sturm, Classe de Première NSI*
