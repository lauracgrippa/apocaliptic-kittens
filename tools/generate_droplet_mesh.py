#!/usr/bin/env python3
"""Gera a malha 3D procedural de gota (data/droplet.obj) por superficie de revolucao.

Curva piriforme/gota parametrizada por theta in [0, pi]:
  y(theta) = -0.5 * cos(theta)                     (base arredondada em y=-0.5, ponta em y=+0.5)
  r(theta) =  0.42 * sin(theta) * cos(theta / 2)   (bulbo suave embaixo, ponta afilada em +Y)

Normais analiticas (vn) e coordenadas de textura (vt) sao gravadas diretamente no .obj.
Asset procedural original do projeto Apocaliptic Kittens (INF01047 / UFRGS).
"""

import math
from pathlib import Path

OUT_PATH = Path(__file__).resolve().parent.parent / "data" / "droplet.obj"

SLICES = 12
STACKS = 10


def profile(theta: float) -> tuple[float, float, float, float]:
    """Retorna (r, y, dr_dtheta, dy_dtheta) da curva da gota."""
    s = math.sin(theta)
    c = math.cos(theta)
    ch = math.cos(0.5 * theta)
    sh = math.sin(0.5 * theta)
    r = 0.42 * s * ch
    y = -0.5 * c
    dr = 0.42 * (c * ch - 0.5 * s * sh)
    dy = 0.5 * s
    return r, y, dr, dy


def build_droplet() -> str:
    lines = [
        "# Gota 3D procedural gerada por tools/generate_droplet_mesh.py",
        "# FONTE: asset procedural original do projeto Apocaliptic Kittens (INF01047 / UFRGS)",
        "o droplet",
    ]

    verts: list[tuple[float, float, float]] = []
    norms: list[tuple[float, float, float]] = []
    uvs: list[tuple[float, float]] = []
    faces: list[tuple[int, int, int]] = []

    # Anel intermediario: j = 1 .. STACKS-1; polos em j = 0 (base) e j = STACKS (ponta +Y).
    # Polos ficam nos indices 1 (base) e 2 (ponta) em base-1 do OBJ.
    verts.append((0.0, -0.5, 0.0))
    norms.append((0.0, -1.0, 0.0))
    uvs.append((0.5, 0.0))

    verts.append((0.0, 0.5, 0.0))
    norms.append((0.0, 1.0, 0.0))
    uvs.append((0.5, 1.0))

    ring_start: list[int] = []
    for j in range(1, STACKS):
        theta = math.pi * j / STACKS
        r, y, dr, dy = profile(theta)
        # Normal externa na secao meridiana (r, y): (dy, -dr) normalizado
        nr_raw, ny_raw = dy, -dr
        nlen = math.hypot(nr_raw, ny_raw)
        nr, ny = (nr_raw / nlen, ny_raw / nlen) if nlen > 1e-8 else (1.0, 0.0)
        v_coord = j / STACKS

        ring_start.append(len(verts) + 1)  # indice 1-based no OBJ
        for i in range(SLICES + 1):
            phi = 2.0 * math.pi * i / SLICES
            cp, sp = math.cos(phi), math.sin(phi)
            verts.append((r * cp, y, r * sp))
            norms.append((nr * cp, ny, nr * sp))
            uvs.append((i / SLICES, v_coord))

    # Calota inferior (liga polo base=1 ao primeiro anel, orientacao CCW vista de fora)
    r0 = ring_start[0]
    for i in range(SLICES):
        faces.append((1, r0 + i, r0 + i + 1))

    # Faixas intermediarias
    for ridx in range(len(ring_start) - 1):
        a = ring_start[ridx]
        b = ring_start[ridx + 1]
        for i in range(SLICES):
            faces.append((a + i, b + i, b + i + 1))
            faces.append((a + i, b + i + 1, a + i + 1))

    # Ponta superior (liga ultimo anel ao polo ponta=2)
    rlast = ring_start[-1]
    for i in range(SLICES):
        faces.append((rlast + i, 2, rlast + i + 1))

    for vx, vy, vz in verts:
        lines.append(f"v {vx:.5f} {vy:.5f} {vz:.5f}")
    for nx, ny, nz in norms:
        lines.append(f"vn {nx:.5f} {ny:.5f} {nz:.5f}")
    for u, v in uvs:
        lines.append(f"vt {u:.5f} {v:.5f}")
    for f0, f1, f2 in faces:
        lines.append(f"f {f0}/{f0}/{f0} {f1}/{f1}/{f1} {f2}/{f2}/{f2}")

    return "\n".join(lines) + "\n"


def main() -> None:
    OUT_PATH.write_text(build_droplet(), encoding="utf-8")
    print(f"Gerado {OUT_PATH} ({OUT_PATH.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
