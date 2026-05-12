
# Made by Eliott

import pygame
import numpy as np
import json
import os
import subprocess
import sys


PANEL_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../panel.py")
PARAMS_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../params.json")

subprocess.Popen([sys.executable, PANEL_PATH])

M = 1.5 # unités géométrisées, G=c=1
distance_source = 26 # en unité de M

h = 0.0015
max_steps = 50000

settings = {
    "mass" : M,
    "distance_s" : distance_source,
    "lambda" : h,
    "max_steps" : max_steps,
    "step_3d" : h * 5,
}

if not os.path.exists(PARAMS_PATH):
    with open(PARAMS_PATH, "w") as f:
        json.dump(settings, f)
else:
    with open(PARAMS_PATH) as f:
        settings = json.load(f)


def polar_to_cartesian(r, phi):
    x = r * np.cos(phi)
    y = r * np.sin(phi)
    return x, y

def cartesian_to_polar(x, y):
    r = np.hypot(x, y)
    phi = np.arctan2(y, x)
    return r, phi

def state_to_velocity(state, L):
    r, phi, p_r = state
    dphi = L / max(r * r, 1e-9)
    dx = p_r * np.cos(phi) - np.sin(phi) * r * dphi
    dy = p_r * np.sin(phi) + np.cos(phi) * r * dphi
    return dx, dy

# comment varie l'état actuel
def rhs(state, L, M):
    r, phi, p_r = state
    dr = p_r
    dphi = L / max(r * r, 1e-9)
    dp_r = (L * L) * (r - 3 * M) / max(r ** 4, 1e-9)
    return (dr, dphi, dp_r)

#paramètres initiaux de chaque rayons
def initialize_geodesic(distance_s, b, M, dx0=1, dy0=0):
    x0, y0 = -distance_s, b
    r0, phi0 = cartesian_to_polar(x0, y0)

    L = x0 * dy0 - y0 * dx0

    radicand = 1 - (1 - (2 * M) / r0) * (L * L) / (r0 * r0)

    if radicand <= 0 or r0 <= 2 * M:
        return None

    radial_projection = dx0 * np.cos(phi0) + dy0 * np.sin(phi0)
    sign = -1.0 if radial_projection < 0.0 else 1.0
    p_r0 = sign * np.sqrt(max(radicand, 1e-12))

    return (r0, phi0, p_r0), L

# runga-kutta 4

def rk4_step(state, L, M, h):
    k1 = rhs(state, L, M)

    s2 = (
        state[0] + 0.5 * h * k1[0],
        state[1] + 0.5 * h * k1[1],
        state[2] + 0.5 * h * k1[2],
    )

    k2 = rhs(s2, L, M)

    s3 = (
        state[0] + 0.5 * h * k2[0],
        state[1] + 0.5 * h * k2[1],
        state[2] + 0.5 * h * k2[2],
    )

    k3 = rhs(s3, L, M)

    s4 = (
        state[0] + h * k3[0],
        state[1] + h * k3[1],
        state[2] + h * k3[2],
    )

    k4 = rhs(s4, L, M)

    return (
        state[0] + h * (k1[0] + 2*k2[0] + 2*k3[0] + k4[0]) / 6,
        state[1] + h * (k1[1] + 2*k2[1] + 2*k3[1] + k4[1]) / 6,
        state[2] + h * (k1[2] + 2*k2[2] + 2*k3[2] + k4[2]) / 6,
    )

def trace_rays(settings, impact_parameter):
    M = settings["mass"]
    distance_source = settings["distance_s"]
    step = settings["lambda"]
    n_step = settings["max_steps"]
    b = impact_parameter

    init = initialize_geodesic(distance_source, b, M)

    if init is None:
        return [], "captured"

    r0, phi0, p_r0 = init[0]
    points = [polar_to_cartesian(r0, phi0)]

    L = init[1]
    fate = "truncated"
    state = (r0, phi0, p_r0)

    for n in range(n_step):
        r, phi, p_r = state
        local_scale = max(0.18, min(1.6, r / (6 * M)))
        effective_step = local_scale * step

        state = rk4_step(state, L, M, effective_step)
        directions = state_to_velocity(state, L)
        coords = polar_to_cartesian(state[0], state[1])

        points.append(coords)

        if state[0] <= (2 * M):
            fate = "captured"
            break

        elif state[0] > distance_source and p_r > 0 and n > 10:
            if directions[0] >= 0:
                fate = "escaped_right"
                break
            else:
                fate = "escaped_left"
                break

    return points, fate

def world_to_screen(coords, screen, world_ref):

    reals = []
    fate = coords[1]

    x_origin = screen.get_width() // 2
    y_origin = screen.get_height() // 2

    scale = screen.get_width() // (2 * world_ref)

    for ray in coords[0]:
        x, y = ray

        x_screen = x_origin + x * scale
        y_screen = y_origin - y * scale

        reals.append((x_screen, y_screen))

    return reals, fate

def main(settings):
    pygame.init()
    clock = pygame.time.Clock()
    width = 1280 * 2
    height = 720 * 2
    screen = pygame.display.set_mode((width, height))
    pygame.display.set_caption('The Blackhole')
    running = True

    bs = np.arange(-10, 10, 0.3).round(1).tolist()
    center = (screen.get_width() // 2, screen.get_height() // 2)

    cols = {
        "captured" : (255, 0, 0),
        "escaped_right" : (0, 221, 255),
        "escaped_left" : (153, 0, 255),
        "truncated" : (136, 255, 0),
    }

    rays = [world_to_screen(trace_rays(settings, b), screen, settings["distance_s"]) for b in bs]
    scale = screen.get_width() // (2 * settings["distance_s"])
    bh_radius = settings["mass"] * scale * 2
    photon_sphere_radius = settings["mass"] * scale * 3

    pulse_phase = 0.0

    while running:
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                running = False
            elif event.type == pygame.KEYDOWN and event.key == pygame.K_r:
                with open(PARAMS_PATH) as f:
                    settings.update(json.load(f))
                rays = [world_to_screen(trace_rays(settings, b), screen, settings["distance_s"]) for b in bs]
                scale = width // (2 * settings["distance_s"])
                bh_radius = settings["mass"] * scale * 2
                photon_sphere_radius = settings["mass"] * scale * 3
                
        pygame.event.pump()

        screen.fill("black")
        dt = clock.tick(60) / 1000
        pulse_phase += dt * 0.3

        for i, ray in enumerate(rays):
            points, fate = ray

            ratio = pulse_phase % 1
            index = int(len(points) * ratio)

            pygame.draw.lines(screen, cols[fate], False, points)
            pygame.draw.circle(screen, "white", points[index], 3)

        pygame.draw.circle(screen, "red", center, bh_radius, width=1)
        pygame.draw.circle(screen, (255, 190, 95), center, photon_sphere_radius, width=1)

        pygame.display.flip()

    pygame.quit()

main(settings)
