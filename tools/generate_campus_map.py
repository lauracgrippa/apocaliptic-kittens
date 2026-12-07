#!/usr/bin/env python3
"""
FONTE: Gerador autoral de geometria 3D (.obj por material), colisoes (src/campus_walls.inc)
e texturas procedurais em paleta DOOM pos-apocaliptica para o Campus do Vale da UFRGS (INF)
no projeto Apocaliptic Kittens (INF01047 - UFRGS).

Execucao a partir da raiz do repositorio:
    python3 tools/generate_campus_map.py

Gera:
  - data/campus_tijolo.obj     (paredes de tijolo dos 4 blocos penetraveis + entorno)
  - data/campus_concreto.obj   (pilares, vigas, lajes em ruinas, bancos, escadas, entorno)
  - data/campus_piso.obj       (asfalto rachado, calcadas, patio e pisos internos)
  - data/campus_metal.obj      (passarelas metalicas, esquadrias, carcasas de carros, totens)
  - data/campus_vegetacao.obj  (tufos de mato alto e trepadeiras em cross-quads, sem colisao)
  - data/campus_placa_inf.obj  (painel .inf / INSTITUTO DE INFORMATICA UFRGS / CEI)
  - data/campus_placas.obj     (placas numeradas dos predios 43412 e 43424 sobre as portas)
  - data/campus_tronco.obj, data/campus_copa.obj (arvores low-poly do Campus do Vale)
  - data/campus_tijolo.png, data/campus_concreto.png, data/campus_asfalto.png,
    data/campus_metal.png, data/campus_mato.png (RGBA), data/placa_inf.png,
    data/placas_predios.png, data/campus_casca.png, data/campus_copa.png
  - src/campus_walls.inc       (lista de WallAABB sincronizada 1:1 com a geometria solida)
"""

from __future__ import annotations

import math
import os
import random
from pathlib import Path
from typing import List, Tuple

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
DATA_DIR = ROOT / "data"
SRC_DIR = ROOT / "src"

# Limites jogaveis da arena central do INF / Bloco IV (44 m x 48 m)
MAP_MIN_X = -22.0
MAP_MAX_X = 22.0
MAP_MIN_Z = -25.5
MAP_MAX_Z = 21.5


class ObjBuilder:
    """Acumula caixas e cross-quads com normais (vn) e UVs proporcionais em metros (vt)."""

    def __init__(self, name: str, uv_scale: float = 0.5) -> None:
        self.name = name
        self.uv_scale = uv_scale
        self.verts: List[Tuple[float, float, float]] = []
        self.norms: List[Tuple[float, float, float]] = []
        self.uvs: List[Tuple[float, float]] = []
        self.faces: List[Tuple[Tuple[int, int, int], Tuple[int, int, int], Tuple[int, int, int]]] = []

    def _add_quad(
        self,
        p0: Tuple[float, float, float],
        p1: Tuple[float, float, float],
        p2: Tuple[float, float, float],
        p3: Tuple[float, float, float],
        n: Tuple[float, float, float],
        uv0: Tuple[float, float],
        uv1: Tuple[float, float],
        uv2: Tuple[float, float],
        uv3: Tuple[float, float],
    ) -> None:
        ni = len(self.norms) + 1
        self.norms.append(n)
        vi = len(self.verts) + 1
        self.verts.extend([p0, p1, p2, p3])
        ti = len(self.uvs) + 1
        self.uvs.extend([uv0, uv1, uv2, uv3])
        # CCW winding looking from outside along normal n
        self.faces.append(((vi, ti, ni), (vi + 1, ti + 1, ni), (vi + 2, ti + 2, ni)))
        self.faces.append(((vi, ti, ni), (vi + 2, ti + 2, ni), (vi + 3, ti + 3, ni)))

    def add_box(
        self,
        x0: float,
        y0: float,
        z0: float,
        x1: float,
        y1: float,
        z1: float,
        uv_scale: float | None = None,
        skip_bottom: bool = True,
    ) -> None:
        if x0 > x1:
            x0, x1 = x1, x0
        if y0 > y1:
            y0, y1 = y1, y0
        if z0 > z1:
            z0, z1 = z1, z0
        s = self.uv_scale if uv_scale is None else uv_scale
        dx, dy, dz = x1 - x0, y1 - y0, z1 - z0
        if dx < 1e-4 or dy < 1e-4 or dz < 1e-4:
            return

        # +Z (front)
        self._add_quad(
            (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1),
            (0.0, 0.0, 1.0),
            (0.0, 0.0), (dx * s, 0.0), (dx * s, dy * s), (0.0, dy * s),
        )
        # -Z (back)
        self._add_quad(
            (x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0),
            (0.0, 0.0, -1.0),
            (0.0, 0.0), (dx * s, 0.0), (dx * s, dy * s), (0.0, dy * s),
        )
        # +X (right)
        self._add_quad(
            (x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1),
            (1.0, 0.0, 0.0),
            (0.0, 0.0), (dz * s, 0.0), (dz * s, dy * s), (0.0, dy * s),
        )
        # -X (left)
        self._add_quad(
            (x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0),
            (-1.0, 0.0, 0.0),
            (0.0, 0.0), (dz * s, 0.0), (dz * s, dy * s), (0.0, dy * s),
        )
        # +Y (top)
        self._add_quad(
            (x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0),
            (0.0, 1.0, 0.0),
            (0.0, 0.0), (dx * s, 0.0), (dx * s, dz * s), (0.0, dz * s),
        )
        # -Y (bottom)
        if not skip_bottom:
            self._add_quad(
                (x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1),
                (0.0, -1.0, 0.0),
                (0.0, 0.0), (dx * s, 0.0), (dx * s, dz * s), (0.0, dz * s),
            )

    def add_sign_panel(
        self,
        x0: float,
        y0: float,
        x1: float,
        y1: float,
        z: float,
        facing_pos_z: bool = True,
        v0: float = 0.0,
        v1: float = 1.0,
    ) -> None:
        """Painel frontal com UV exato para textura de placa (v0..v1 escolhe a faixa do atlas)."""
        if facing_pos_z:
            self._add_quad(
                (x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z),
                (0.0, 0.0, 1.0),
                (0.0, v0), (1.0, v0), (1.0, v1), (0.0, v1),
            )
        else:
            self._add_quad(
                (x1, y0, z), (x0, y0, z), (x0, y1, z), (x1, y1, z),
                (0.0, 0.0, -1.0),
                (0.0, v0), (1.0, v0), (1.0, v1), (0.0, v1),
            )

    def add_cross_tuft(self, cx: float, cy: float, cz: float, width: float, height: float, yaw: float) -> None:
        """Par de planos cruzados em X (4 triangulos) para vegetacao com alpha cutout."""
        hw = width * 0.5
        for ang in (yaw, yaw + math.pi * 0.5):
            dx = math.cos(ang) * hw
            dz = math.sin(ang) * hw
            nx = -math.sin(ang)
            nz = math.cos(ang)
            self._add_quad(
                (cx - dx, cy, cz - dz),
                (cx + dx, cy, cz + dz),
                (cx + dx, cy + height, cz + dz),
                (cx - dx, cy + height, cz - dz),
                (nx, 0.25, nz),
                (0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0),
            )

    def add_vine_sheet(
        self, x0: float, y0: float, z0: float, x1: float, y1: float, z1: float, n: Tuple[float, float, float]
    ) -> None:
        """Trepadeira plana pendurada rente a parede/pilar."""
        self._add_quad(
            (x0, y0, z0), (x1, y0, z1), (x1, y1, z1), (x0, y1, z0),
            n,
            (0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0),
        )

    def write(self, path: Path) -> None:
        lines = [f"# Gerado por tools/generate_campus_map.py ({self.name})\n"]
        lines.append(f"o {self.name}\n")
        for x, y, z in self.verts:
            lines.append(f"v {x:.4f} {y:.4f} {z:.4f}\n")
        for u, v in self.uvs:
            lines.append(f"vt {u:.4f} {v:.4f}\n")
        for nx, ny, nz in self.norms:
            ln = math.sqrt(nx * nx + ny * ny + nz * nz) or 1.0
            lines.append(f"vn {nx/ln:.4f} {ny/ln:.4f} {nz/ln:.4f}\n")
        for a, b, c in self.faces:
            lines.append(f"f {a[0]}/{a[1]}/{a[2]} {b[0]}/{b[1]}/{b[2]} {c[0]}/{c[1]}/{c[2]}\n")
        path.write_text("".join(lines), encoding="utf-8", newline="\n")


# ---------------------------------------------------------------------------
# Texturas procedurais em paleta DOOM pos-apocaliptica (100% autorais)
# ---------------------------------------------------------------------------

def generate_textures() -> None:
    rng = random.Random(1993)

    # 1) Tijolo desgastado Campus do Vale (paleta DOOM laranja-ferrugem/marrom alto contraste)
    w = h = 128
    img = Image.new("RGB", (w, h))
    px = img.load()
    rows = 8
    cols = 4
    rh = h // rows
    cw = w // cols
    for y in range(h):
        row = y // rh
        offset = (cw // 2) if (row % 2 == 1) else 0
        for x in range(w):
            mortar = (y % rh <= 1) or (((x + offset) % cw) <= 1)
            n = rng.randint(-14, 14)
            if mortar:
                c = (54 + n // 2, 46 + n // 2, 42 + n // 2)
            else:
                bseed = ((row * 31 + ((x + offset) // cw) * 17) % 11) - 5
                # Gritty DOOM terracotta brick with grime & soot streaks
                soot = -24 if (y < 22 and rng.random() < 0.35) else 0
                r = 152 + bseed * 5 + n + soot
                g = 72 + bseed * 3 + n // 2 + soot
                b = 44 + bseed * 2 + n // 3 + soot
                # Occasional moss fleck at bottom of brick wall
                if y > 100 and rng.random() < 0.08:
                    r, g, b = 52 + n // 2, 74 + n // 2, 34 + n // 2
                c = (max(18, min(225, r)), max(14, min(180, g)), max(12, min(140, b)))
            px[x, y] = c
    img.save(DATA_DIR / "campus_tijolo.png")

    # 2) Concreto brutalista rachado e manchado (paleta DOOM cinza-carvao/ocre)
    img = Image.new("RGB", (128, 128))
    px = img.load()
    for y in range(128):
        for x in range(128):
            base = 92 + int(10 * math.sin(x * 0.14) * math.cos(y * 0.11))
            grime = -18 if (y % 32 < 3 or x % 64 < 2) else 0
            rust = 14 if (y < 20 and ((x * 7 + y * 3) % 19 == 0)) else 0
            n = rng.randint(-12, 12)
            r = max(24, min(185, base + grime + rust + n))
            g = max(24, min(180, base + grime + rust // 3 + n - 3))
            b = max(22, min(172, base + grime - 6 + n))
            px[x, y] = (r, g, b)
    draw = ImageDraw.Draw(img)
    # Rachaduras escuras estilizadas
    for pts in [
        [(18, 10), (26, 32), (22, 54), (35, 78)],
        [(84, 24), (96, 48), (90, 74), (104, 108)],
        [(40, 96), (62, 104), (78, 118)],
    ]:
        draw.line(pts, fill=(32, 28, 26), width=2)
    img.save(DATA_DIR / "campus_concreto.png")

    # 3) Asfalto rachado / piso do campus com manchas de musgo e poeira (paleta DOOM)
    img = Image.new("RGB", (128, 128))
    px = img.load()
    for y in range(128):
        for x in range(128):
            n = rng.randint(-14, 14)
            tile_seam = (x % 32 == 0) or (y % 32 == 0)
            base = 64 + n - (16 if tile_seam else 0)
            # Manchas discretas de musgo oliva nas frestas
            moss = ((x // 8 + y // 8) % 7 == 0) and (x % 32 < 4 or y % 32 < 4)
            if moss:
                c = (max(20, 52 + n // 2), max(24, 68 + n // 2), max(14, 32 + n // 2))
            else:
                c = (max(22, base + 4), max(22, base + 1), max(20, base - 3))
            px[x, y] = c
    draw = ImageDraw.Draw(img)
    draw.line([(12, 16), (48, 36), (72, 28), (110, 62)], fill=(26, 24, 22), width=2)
    draw.line([(20, 92), (56, 84), (92, 106)], fill=(28, 25, 22), width=2)
    img.save(DATA_DIR / "campus_asfalto.png")

    # 4) Metal enferrujado escuro (passarelas, trelicas e carcasas de carros)
    img = Image.new("RGB", (128, 128))
    px = img.load()
    for y in range(128):
        for x in range(128):
            n = rng.randint(-14, 14)
            patch = math.sin(x * 0.12 + y * 0.08) + math.cos(x * 0.05 - y * 0.15)
            if patch > 0.35:
                # Ferrugem DOOM (marrom-alaranjado queimado)
                r, g, b = 118 + n, 58 + n // 2, 32 + n // 3
            else:
                # Aco oxidado escuro
                r, g, b = 62 + n, 60 + n, 58 + n
            if y % 16 == 0:
                r, g, b = r - 14, g - 14, b - 14
            px[x, y] = (max(16, min(190, r)), max(14, min(150, g)), max(12, min(135, b)))
    img.save(DATA_DIR / "campus_metal.png")

    # 5) Vegetacao RGBA (mato alto / arbustos / trepadeiras em paleta oliva DOOM)
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    # 18 hastes de mato alto com folhas recortadas em pixel art
    blade_specs = [
        (6, 36, -4), (10, 46, -6), (14, 52, -3), (18, 42, 2),
        (22, 56, -4), (26, 48, 3), (30, 58, -2), (34, 54, 4),
        (38, 46, -3), (42, 57, 3), (46, 50, -2), (50, 44, 5),
        (54, 38, 6), (58, 30, 4), (16, 34, 5), (28, 40, -5),
        (40, 38, 5), (48, 32, -4),
    ]
    for bx, bh, lean in blade_specs:
        y_top = 63 - bh
        for step in range(bh):
            t = step / max(1, bh - 1)
            yy = 63 - step
            xx = int(bx + lean * (t * t))
            thick = 2 if t < 0.55 else 1
            # Paleta DOOM oliva-musgo/ocre desgastado (sem verde neon)
            if t < 0.35:
                col = (40, 54, 22, 255)
            elif t < 0.72:
                col = (64, 82, 30, 255)
            else:
                col = (98, 104, 42, 255)
            for dx in range(-thick, thick + 1):
                if 0 <= xx + dx < 64:
                    img.putpixel((xx + dx, yy), col)
    # Tufos de folhas na base para dar volume
    for cx, cy, rad, col in [
        (14, 54, 6, (44, 60, 24, 255)),
        (28, 52, 7, (56, 74, 28, 255)),
        (44, 54, 6, (48, 64, 24, 255)),
        (34, 44, 5, (72, 86, 34, 255)),
        (20, 46, 5, (68, 82, 32, 255)),
    ]:
        draw.ellipse((cx - rad, cy - rad, cx + rad, cy + rad), fill=col)
    img.save(DATA_DIR / "campus_mato.png")

    # 6) Placa oficial do INF / UFRGS / CEI desgastada (fiel a attached-image-03 e gemini-campus-04)
    pw, ph = 512, 256
    sign = Image.new("RGB", (pw, ph), (176, 174, 166))
    spx = sign.load()
    for y in range(ph):
        for x in range(pw):
            n = rng.randint(-8, 8)
            # Sujeira e desgaste pos-apocaliptico nas bordas
            edge = min(x, y, pw - 1 - x, ph - 1 - y)
            dirt = -26 if edge < 14 else (-10 if edge < 28 else 0)
            spx[x, y] = (
                max(60, min(215, 176 + dirt + n)),
                max(60, min(212, 174 + dirt + n)),
                max(56, min(204, 166 + dirt + n)),
            )
    sd = ImageDraw.Draw(sign)
    # Moldura cinza escura
    sd.rectangle((0, 0, pw - 1, ph - 1), outline=(72, 70, 66), width=6)

    # Logo ".inf" (ponto vermelho + "inf" em blocos negros fortes, igual foto oficial)
    sd.ellipse((34, 96, 62, 124), fill=(184, 26, 24))
    # letra 'i' (haste vertical)
    sd.rectangle((70, 48, 88, 124), fill=(24, 24, 24))
    # letra 'n' (arco estilizado)
    sd.rectangle((96, 48, 114, 124), fill=(24, 24, 24))
    sd.rectangle((96, 48, 146, 64), fill=(24, 24, 24))
    sd.rectangle((128, 48, 146, 124), fill=(24, 24, 24))
    # letra 'f'
    sd.rectangle((154, 34, 172, 124), fill=(24, 24, 24))
    sd.rectangle((154, 34, 194, 50), fill=(24, 24, 24))
    sd.rectangle((154, 72, 186, 86), fill=(24, 24, 24))

    # Carrega fonte legivel (fallback seguro para default)
    font_big = font_med = font_sm = None
    for candidate in (
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    ):
        if os.path.exists(candidate):
            try:
                font_big = ImageFont.truetype(candidate, 24)
                font_med = ImageFont.truetype(candidate, 19)
                font_sm = ImageFont.truetype(candidate, 16)
                break
            except OSError:
                pass
    if font_big is None:
        font_big = font_med = font_sm = ImageFont.load_default()

    sd.text((70, 134), "INSTITUTO", fill=(32, 34, 36), font=font_med)
    sd.text((70, 156), "DE INFORMATICA", fill=(32, 34, 36), font=font_med)
    sd.text((70, 182), "UFRGS", fill=(20, 20, 22), font=font_big)
    sd.rectangle((70, 210, 168, 216), fill=(184, 26, 24))
    sd.text((70, 220), "CEI", fill=(184, 26, 24), font=font_med)

    # Divisor vertical e texto da direita (com quebra limpa dentro da margem)
    sd.rectangle((272, 62, 276, 198), fill=(96, 98, 100))
    sd.text((290, 74), "CENTRO DE", fill=(48, 52, 56), font=font_sm)
    sd.text((290, 96), "EMPREENDIMENTOS", fill=(48, 52, 56), font=font_sm)
    sd.text((290, 118), "EM INFORMATICA", fill=(48, 52, 56), font=font_sm)
    sd.text((290, 156), "BLOCO IV - 43412", fill=(78, 42, 34), font=font_sm)

    # Rachaduras e musgo pixel-art pos-apocaliptico sobre a placa
    sd.line([(16, 232), (56, 202), (76, 212), (108, 174)], fill=(46, 44, 40), width=3)
    sd.line([(432, 18), (464, 58), (450, 92), (484, 122)], fill=(46, 44, 40), width=3)
    for mx, my, mw, mh in [
        (4, 4, 24, 16), (22, 4, 18, 10), (4, 18, 14, 16),
        (478, 4, 30, 18), (462, 4, 20, 12), (492, 20, 16, 20),
        (4, 234, 28, 18), (28, 242, 22, 10), (4, 216, 14, 22),
        (476, 232, 32, 20), (456, 242, 24, 10), (492, 212, 16, 24),
    ]:
        for py in range(my, min(ph, my + mh), 4):
            for px_i in range(mx, min(pw, mx + mw), 4):
                if rng.random() < 0.78:
                    mc = (54 + rng.randint(-8, 8), 68 + rng.randint(-8, 10), 28 + rng.randint(-5, 6))
                    sd.rectangle((px_i, py, min(pw - 1, px_i + 3), min(ph - 1, py + 3)), fill=mc)

    sign.save(DATA_DIR / "placa_inf.png")

    generate_extra_textures()


# Fonte bitmap 5x7 propria (so os caracteres usados), para as placas nao dependerem de fontes do sistema.
GLYPHS = {
    "0": ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
    "1": ["00100", "01100", "00100", "00100", "00100", "00100", "01110"],
    "2": ["01110", "10001", "00001", "00010", "00100", "01000", "11111"],
    "3": ["11110", "00001", "00001", "01110", "00001", "00001", "11110"],
    "4": ["00010", "00110", "01010", "10010", "11111", "00010", "00010"],
    "D": ["11110", "10001", "10001", "10001", "10001", "10001", "11110"],
    "E": ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    "F": ["11111", "10000", "10000", "11110", "10000", "10000", "10000"],
    "I": ["01110", "00100", "00100", "00100", "00100", "00100", "01110"],
    "N": ["10001", "11001", "10101", "10011", "10001", "10001", "10001"],
    "O": ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    "P": ["11110", "10001", "10001", "11110", "10000", "10000", "10000"],
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    "-": ["00000", "00000", "00000", "11111", "00000", "00000", "00000"],
    " ": ["00000"] * 7,
}


def draw_bitmap_text(draw, x: int, y: int, text: str, cell: int, color) -> None:
    for ch in text:
        for row, bits in enumerate(GLYPHS[ch]):
            for col, bit in enumerate(bits):
                if bit == "1":
                    draw.rectangle((x + col * cell, y + row * cell, x + (col + 1) * cell - 1, y + (row + 1) * cell - 1),
                                   fill=color)
        x += 6 * cell


def generate_extra_textures() -> None:
    """Texturas das placas numeradas e das arvores (semente propria: nao altera as anteriores)."""
    rng = random.Random(43424)

    # 7) Placas numeradas dos predios (atlas 2 faixas: 43412 em cima, 43424 embaixo).
    #    Esmalte azul-acinzentado desbotado com numero branco, moldura e ferrugem nas bordas.
    pw, ph = 256, 128
    img = Image.new("RGB", (pw, ph))
    px = img.load()
    for y in range(ph):
        for x in range(pw):
            n = rng.randint(-7, 7)
            edge = min(x, (y % 64), pw - 1 - x, 63 - (y % 64))
            rust = edge < 5 and rng.random() < 0.55
            px[x, y] = (128 + n, 62 + n // 2, 30) if rust else (58 + n, 92 + n, 132 + n)
    draw = ImageDraw.Draw(img)
    for band, numero in ((0, "43412"), (1, "43424")):
        y0 = band * 64
        draw.rectangle((4, y0 + 4, pw - 5, y0 + 59), outline=(196, 198, 190), width=2)
        draw_bitmap_text(draw, 93, y0 + 9, "PREDIO", 2, (196, 198, 190))
        draw_bitmap_text(draw, 70, y0 + 26, numero, 4, (248, 248, 240))
    # Respingos de sujeira e uma rachadura em cada placa
    for _ in range(60):
        x, y = rng.randrange(pw), rng.randrange(ph)
        draw.rectangle((x, y, x + 2, y + 2), fill=(38, 40, 44))
    draw.line([(200, 6), (214, 22), (208, 40)], fill=(30, 30, 34), width=2)
    draw.line([(22, 120), (40, 100), (36, 84)], fill=(30, 30, 34), width=2)
    img.save(DATA_DIR / "placas_predios.png")

    # 8) Casca de arvore (eucalipto ressecado: faixas verticais marrom-cinza com veios escuros)
    img = Image.new("RGB", (64, 64))
    px = img.load()
    for y in range(64):
        for x in range(64):
            n = rng.randint(-10, 10)
            stripe = int(14 * math.sin(x * 0.9 + math.sin(y * 0.15) * 2.0))
            vein = -30 if (x * 5 + y // 6) % 13 == 0 else 0
            px[x, y] = (max(18, 92 + stripe + n + vein), max(16, 74 + stripe + n + vein), max(14, 58 + stripe // 2 + n + vein))
    img.save(DATA_DIR / "campus_casca.png")

    # 9) Copa (folhagem queimada pelo apocalipse: oliva escuro, ocre seco e manchas de folha morta)
    img = Image.new("RGB", (64, 64))
    px = img.load()
    for y in range(64):
        for x in range(64):
            n = rng.randint(-12, 12)
            blob = math.sin(x * 0.45) * math.cos(y * 0.5) + math.sin((x + y) * 0.21)
            if blob > 0.9:
                c = (118 + n, 92 + n, 40 + n // 2)       # folha seca ocre
            elif blob > -0.4:
                c = (62 + n, 76 + n, 32 + n // 2)        # oliva
            else:
                c = (34 + n // 2, 44 + n // 2, 22 + n // 3)  # sombra interna
            px[x, y] = c
    img.save(DATA_DIR / "campus_copa.png")


# ---------------------------------------------------------------------------
# Construcao do Campus do Vale (4 blocos penetraveis + 7 blocos de entorno)
# ---------------------------------------------------------------------------

def build_campus() -> None:
    tijolo = ObjBuilder("campus_tijolo", uv_scale=0.55)
    concreto = ObjBuilder("campus_concreto", uv_scale=0.45)
    piso = ObjBuilder("campus_piso", uv_scale=0.32)
    metal = ObjBuilder("campus_metal", uv_scale=0.55)
    vegetacao = ObjBuilder("campus_vegetacao", uv_scale=1.0)
    placa_inf = ObjBuilder("campus_placa_inf", uv_scale=1.0)
    placas = ObjBuilder("campus_placas", uv_scale=1.0)
    tronco = ObjBuilder("campus_tronco", uv_scale=0.9)
    copa = ObjBuilder("campus_copa", uv_scale=0.6)
    # Faixa v do atlas data/placas_predios.png (o OBJ conta v de baixo para cima).
    PLACA_V = {"43412": (0.5, 1.0), "43424": (0.0, 0.5)}

    # Lista de WallAABB sincronizada 1:1 com a geometria solida.
    # IMPORTANTE: Os 4 primeiros AABBs sao SEMPRE as 4 paredes perimetrais externas
    # (usadas por walkableMapArea(walls) em src/preview.cpp).
    walls: List[Tuple[float, float, float, float, str]] = [
        (MAP_MIN_X - 1.0, MAP_MIN_X, MAP_MIN_Z - 1.0, MAP_MAX_Z + 1.0, "perimetro oeste"),
        (MAP_MAX_X, MAP_MAX_X + 1.0, MAP_MIN_Z - 1.0, MAP_MAX_Z + 1.0, "perimetro leste"),
        (MAP_MIN_X - 1.0, MAP_MAX_X + 1.0, MAP_MIN_Z - 1.0, MAP_MIN_Z, "perimetro norte"),
        (MAP_MIN_X - 1.0, MAP_MAX_X + 1.0, MAP_MAX_Z, MAP_MAX_Z + 1.0, "perimetro sul"),
    ]

    def add_solid_box(
        builder: ObjBuilder,
        x0: float,
        y0: float,
        z0: float,
        x1: float,
        y1: float,
        z1: float,
        label: str,
        collide: bool = True,
    ) -> None:
        builder.add_box(x0, y0, z0, x1, y1, z1)
        if collide:
            walls.append((min(x0, x1), max(x0, x1), min(z0, z1), max(z0, z1), label))

    # --- 1) Chao principal (asfalto rachado + passeio central + pisos internos) ---
    piso.add_box(MAP_MIN_X - 28.0, -0.45, MAP_MIN_Z - 26.0, MAP_MAX_X + 28.0, 0.0, MAP_MAX_Z + 26.0, uv_scale=0.22)
    # Calcadão central mais elevado discretamente (1.5 cm)
    concreto.add_box(-5.2, 0.0, MAP_MIN_Z + 0.5, 5.2, 0.02, MAP_MAX_Z - 0.5, uv_scale=0.38)
    # Faixa transversal central (corredor Leste-Oeste)
    concreto.add_box(MAP_MIN_X + 0.5, 0.0, -4.2, MAP_MAX_X - 0.5, 0.018, 2.2, uv_scale=0.38)

    # --- 2) Muros baixos de contorno da arena jogavel (altura 2.6 m, fechando limites sem bloquear skyline) ---
    # Oeste e Leste: mureta de concreto + grades/pilares
    concreto.add_box(MAP_MIN_X - 1.0, 0.0, MAP_MIN_Z - 1.0, MAP_MIN_X, 2.6, MAP_MAX_Z + 1.0)
    concreto.add_box(MAP_MAX_X, 0.0, MAP_MIN_Z - 1.0, MAP_MAX_X + 1.0, 2.6, MAP_MAX_Z + 1.0)
    # Norte e Sul: parede de tijolo desgastado com coroamento de concreto
    tijolo.add_box(MAP_MIN_X, 0.0, MAP_MIN_Z - 1.0, MAP_MAX_X, 2.4, MAP_MIN_Z)
    concreto.add_box(MAP_MIN_X - 0.5, 2.4, MAP_MIN_Z - 1.05, MAP_MAX_X + 0.5, 2.75, MAP_MIN_Z + 0.05)
    tijolo.add_box(MAP_MIN_X, 0.0, MAP_MAX_Z, MAP_MAX_X, 2.4, MAP_MAX_Z + 1.0)
    concreto.add_box(MAP_MIN_X - 0.5, 2.4, MAP_MAX_Z - 0.05, MAP_MAX_X + 0.5, 2.75, MAP_MAX_Z + 1.05)

    # --- 3) 4 Blocos Penetraveis Centrais do INF / Bloco IV (grade 2 x 2 paralelos no eixo Z) ---
    # Cada bloco tem:
    #   - Galeria de pilotis voltada para o patio central (pilares de concreto + viga superior)
    #   - Nucleo interno de salas de aula em tijolo laranja-avermelhado com 4 vaos amplos (>= 2.6 m)
    #   - Janelas quebradas (peitoril + verga) e laje de teto parcialmente aberta/em ruinas
    #     (permitindo visao top-down para o minimapa ortografico #36 e luz natural!)
    def build_penetrable_block(
        name: str,
        x_outer: float,
        x_inner: float,
        z0: float,
        z1: float,
        has_inf_sign: bool = False,
        numero: str = "43412",
    ) -> None:
        is_west = x_outer < x_inner
        # Galeria de pilotis de 2.6 m na borda voltada ao patio central (x=0)
        if is_west:
            bx0, bx1 = x_outer, x_inner - 2.6
            col_x = x_inner - 0.35
            gal_x0, gal_x1 = bx1, x_inner
        else:
            bx0, bx1 = x_inner + 2.6, x_outer
            col_x = x_inner + 0.35
            gal_x0, gal_x1 = x_inner, bx0

        # Piso da galeria de pilotis
        concreto.add_box(gal_x0, 0.0, z0, gal_x1, 0.03, z1, uv_scale=0.5)

        # Pilares de concreto da galeria (espacados a cada ~4.2 m)
        nz = 4
        for i in range(nz):
            pz = z0 + 0.45 + i * ((z1 - z0 - 0.9) / (nz - 1))
            add_solid_box(
                concreto,
                col_x - 0.35, 0.0, pz - 0.35,
                col_x + 0.35, 5.4, pz + 0.35,
                f"{name}_pilar_{i}",
            )
            # Pequena faixa metalica/sinalizacao no pilar
            metal.add_box(col_x - 0.38, 2.5, pz - 0.38, col_x + 0.38, 2.75, pz + 0.38)

        # Viga longitudinal de concreto da galeria + vigas transversais (teto vazado p/ minimapa)
        concreto.add_box(col_x - 0.38, 4.9, z0, col_x + 0.38, 5.55, z1)
        for i in range(nz):
            pz = z0 + 0.45 + i * ((z1 - z0 - 0.9) / (nz - 1))
            concreto.add_box(min(bx0, col_x), 4.95, pz - 0.28, max(bx1, col_x), 5.45, pz + 0.28)

        # Paredes do nucleo penetravel (espessura 0.55 m, altura 5.4 m, vaos >= 2.8 m)
        t = 0.55
        zm = 0.5 * (z0 + z1)
        xm = 0.5 * (bx0 + bx1)
        door_half = 1.55  # vao de 3.1 m para passagem fluida da gata e Chads

        # Parede Sul (z1) - com vao central de porta (exceto onde vai a placa do INF: porta deslocada)
        if has_inf_sign:
            # Parede sul fechada no trecho da placa (.inf UFRGS) + porta ampla na lateral oeste
            door_x0, door_x1 = bx0 + 0.6, bx0 + 3.4
            add_solid_box(tijolo, bx0, 0.0, z1 - t, door_x0, 5.4, z1, f"{name}_sul_esq")
            add_solid_box(tijolo, door_x1, 0.0, z1 - t, bx1, 5.4, z1, f"{name}_sul_dir")
            # Verga acima da porta
            concreto.add_box(door_x0, 3.0, z1 - t, door_x1, 5.4, z1)
            # Painel cinza-claro do INF voltado para +Z (bem visivel no spawn da Teodora!)
            sx0 = door_x1 + 0.45
            sx1 = bx1 - 0.35
            concreto.add_box(sx0 - 0.08, 0.95, z1, sx1 + 0.08, 3.65, z1 + 0.14)
            placa_inf.add_sign_panel(sx0, 1.05, sx1, 3.55, z1 + 0.16, facing_pos_z=True)
        else:
            add_solid_box(tijolo, bx0, 0.0, z1 - t, xm - door_half, 5.4, z1, f"{name}_sul_esq")
            add_solid_box(tijolo, xm + door_half, 0.0, z1 - t, bx1, 5.4, z1, f"{name}_sul_dir")
            concreto.add_box(xm - door_half, 3.1, z1 - t, xm + door_half, 5.4, z1)

        # Placas numeradas do predio sobre as portas norte e sul (2,4 m x 0,6 m, rente a verga)
        v0, v1 = PLACA_V[numero]
        sul_cx = 0.5 * (door_x0 + door_x1) if has_inf_sign else xm
        placas.add_sign_panel(sul_cx - 1.2, 3.5, sul_cx + 1.2, 4.1, z1 + 0.03, facing_pos_z=True, v0=v0, v1=v1)
        placas.add_sign_panel(xm - 1.2, 3.5, xm + 1.2, 4.1, z0 - 0.03, facing_pos_z=False, v0=v0, v1=v1)

        # Parede Norte (z0) - com vao central de porta
        add_solid_box(tijolo, bx0, 0.0, z0, xm - door_half, 5.4, z0 + t, f"{name}_norte_esq")
        add_solid_box(tijolo, xm + door_half, 0.0, z0, bx1, 5.4, z0 + t, f"{name}_norte_dir")
        concreto.add_box(xm - door_half, 3.1, z0, xm + door_half, 5.4, z0 + t)

        # Parede Oeste (bx0) - com vao central de porta + janelas quebradas nos trechos laterais
        add_solid_box(tijolo, bx0, 0.0, z0 + t, bx0 + t, 1.15, zm - door_half, f"{name}_oeste_s1")
        tijolo.add_box(bx0, 2.85, z0 + t, bx0 + t, 5.4, zm - door_half)
        metal.add_box(bx0 + 0.22, 1.15, z0 + t + 0.8, bx0 + 0.34, 2.85, z0 + t + 0.95)  # esquadria quebrada

        add_solid_box(tijolo, bx0, 0.0, zm + door_half, bx0 + t, 1.15, z1 - t, f"{name}_oeste_s2")
        tijolo.add_box(bx0, 2.85, zm + door_half, bx0 + t, 5.4, z1 - t)
        metal.add_box(bx0 + 0.22, 1.15, z1 - t - 1.0, bx0 + 0.34, 2.85, z1 - t - 0.85)
        concreto.add_box(bx0, 3.1, zm - door_half, bx0 + t, 5.4, zm + door_half)

        # Parede Leste (bx1) - com vao central de porta para a galeria de pilotis + janelas quebradas
        add_solid_box(tijolo, bx1 - t, 0.0, z0 + t, bx1, 1.15, zm - door_half, f"{name}_leste_s1")
        tijolo.add_box(bx1 - t, 2.85, z0 + t, bx1, 5.4, zm - door_half)
        metal.add_box(bx1 - 0.34, 1.15, z0 + t + 0.9, bx1 - 0.22, 2.85, z0 + t + 1.05)

        add_solid_box(tijolo, bx1 - t, 0.0, zm + door_half, bx1, 1.15, z1 - t, f"{name}_leste_s2")
        tijolo.add_box(bx1 - t, 2.85, zm + door_half, bx1, 5.4, z1 - t)
        metal.add_box(bx1 - 0.34, 1.15, z1 - t - 1.1, bx1 - 0.22, 2.85, z1 - t - 0.95)
        concreto.add_box(bx1 - t, 3.1, zm - door_half, bx1, 5.4, zm + door_half)

        # Moldura brutalista de concreto (viga de coroamento e colunas de canto)
        concreto.add_box(bx0 - 0.12, 5.2, z0 - 0.12, bx1 + 0.12, 5.8, z0 + 0.65)
        concreto.add_box(bx0 - 0.12, 5.2, z1 - 0.65, bx1 + 0.12, 5.8, z1 + 0.12)
        concreto.add_box(bx0 - 0.12, 5.2, z0, bx0 + 0.65, 5.8, z1)
        concreto.add_box(bx1 - 0.65, 5.2, z0, bx1 + 0.12, 5.8, z1)
        # Meia-viga/laje em ruinas no 2o andar (deixa o centro aberto p/ minimapa ortografico!)
        concreto.add_box(bx0, 5.45, z0, bx0 + 2.1, 5.75, z0 + 2.4)
        concreto.add_box(bx1 - 2.1, 5.45, z1 - 2.4, bx1, 5.75, z1)
        # Pilar interno solido (cobre emboscadas estilo DOOM dentro do bloco!)
        add_solid_box(concreto, xm - 0.42, 0.0, zm - 0.42, xm + 0.42, 5.4, zm + 0.42, f"{name}_pilar_centro")

    # 4 blocos centrais (2 pares paralelos)
    build_penetrable_block("bloco_43412_sul", -17.5, -5.5, 2.5, 15.5, has_inf_sign=True, numero="43412")
    build_penetrable_block("bloco_43424_sul", 17.5, 5.5, 2.5, 15.5, numero="43424")
    build_penetrable_block("bloco_43412_norte", -17.5, -5.5, -17.5, -4.5, numero="43412")
    build_penetrable_block("bloco_43424_norte", 17.5, 5.5, -17.5, -4.5, numero="43424")

    # --- 4) Passarelas cobertas elevadas (trelica metalica + guarda-corpo, altura y >= 3.8 m) ---
    # Passarela Oeste (liga Bloco 43412 Sul <-> Norte sobre o corredor transversal)
    for px in (-12.8, -9.8):
        metal.add_box(px - 0.15, 3.8, -4.6, px + 0.15, 5.5, 2.6)
    concreto.add_box(-13.0, 3.65, -4.6, -9.6, 3.95, 2.6)
    for pz in (-3.6, -1.6, 0.4, 2.0):
        metal.add_box(-13.0, 5.3, pz - 0.12, -9.6, 5.55, pz + 0.12)

    # Passarela Leste (liga Bloco 43424 Sul <-> Norte)
    for px in (9.8, 12.8):
        metal.add_box(px - 0.15, 3.8, -4.6, px + 0.15, 5.5, 2.6)
    concreto.add_box(9.6, 3.65, -4.6, 13.0, 3.95, 2.6)
    for pz in (-3.6, -1.6, 0.4, 2.0):
        metal.add_box(9.6, 5.3, pz - 0.12, 13.0, 5.55, pz + 0.12)

    # Passarela Central elevada (liga 43412 <-> 43424 cruzando o patio central em z = -10.5)
    concreto.add_box(-5.6, 4.15, -12.0, 5.6, 4.45, -9.2)
    for pz in (-11.9, -9.3):
        metal.add_box(-5.6, 4.45, pz - 0.10, 5.6, 5.65, pz + 0.10)
    for px in (-4.2, -1.4, 1.4, 4.2):
        metal.add_box(px - 0.10, 4.45, -12.0, px + 0.10, 5.75, -9.2)

    # --- 5) Props Heroicos: Carcacas de carros enferrujados, bancos solidos, escadaria e totens ---
    def add_wrecked_car(cx: float, cz: float, along_z: bool, label: str) -> None:
        if along_z:
            hx, hz = 0.95, 2.05
            add_solid_box(metal, cx - hx, 0.18, cz - hz, cx + hx, 0.88, cz + hz, label)
            metal.add_box(cx - 0.82, 0.88, cz - 0.95, cx + 0.82, 1.42, cz + 0.75)  # cabine
            for wx in (-0.88, 0.88):
                for wz in (-1.35, 1.35):
                    concreto.add_box(cx + wx - 0.14, 0.0, cz + wz - 0.28, cx + wx + 0.14, 0.42, cz + wz + 0.28)
        else:
            hx, hz = 2.05, 0.95
            add_solid_box(metal, cx - hx, 0.18, cz - hz, cx + hx, 0.88, cz + hz, label)
            metal.add_box(cx - 0.95, 0.88, cz - 0.82, cx + 0.75, 1.42, cz + 0.82)
            for wx in (-1.35, 1.35):
                for wz in (-0.88, 0.88):
                    concreto.add_box(cx + wx - 0.28, 0.0, cz + wz - 0.14, cx + wx + 0.28, 0.42, cz + wz + 0.14)

    # 3 carcacas de carros enferrujados (coberturas taticas no patio central e estacionamento)
    add_wrecked_car(-2.8, 9.5, along_z=True, label="carro_patio_sul")
    add_wrecked_car(2.6, -1.2, along_z=False, label="carro_praca_central")
    add_wrecked_car(-2.2, -16.5, along_z=False, label="carro_patio_norte")

    # Bancos solidos do Campus do Vale (nas galerias de pilotis e praca)
    for bx, bz, label in [
        (-6.7, 6.2, "banco_43412_sul"),
        (6.7, 6.2, "banco_43424_sul"),
        (-6.7, -11.0, "banco_43412_norte"),
        (6.7, -11.0, "banco_43424_norte"),
    ]:
        # Assento + base de concreto (alinhado ao eixo Z no corredor)
        add_solid_box(concreto, bx - 0.35, 0.0, bz - 0.95, bx + 0.35, 0.48, bz + 0.95, label)
        metal.add_box(bx - 0.38, 0.48, bz - 0.95, bx + 0.38, 0.56, bz + 0.95)

    # Escadaria de concreto em ruinas na parede norte (visual iconico do INF, solida na base)
    for step in range(8):
        sy = step * 0.34
        sz0 = -24.8 + step * 0.48
        concreto.add_box(-3.2, 0.0, sz0, 3.2, sy + 0.34, sz0 + 0.50)
    walls.append((-3.2, 3.2, -24.8, -20.8, "escadaria_norte"))

    # Totens de sinalizacao do Campus ("SALAS DE AULA / INF") na entrada sul e praca central
    for tx, tz, label in [
        (-4.6, 17.6, "totem_entrada_inf"),
        (4.6, 17.6, "totem_entrada_leste"),
        (-4.8, -3.2, "totem_praca_central"),
    ]:
        add_solid_box(concreto, tx - 0.32, 0.0, tz - 0.20, tx + 0.32, 3.4, tz + 0.20, label)
        metal.add_box(tx - 0.36, 1.4, tz - 0.24, tx + 0.36, 3.2, tz + 0.24)

    # Caixas / escombros de concreto nos corredores externos
    for cx, cz, label in [
        (-19.8, 8.5, "escombro_oeste_1"),
        (-19.8, -10.5, "escombro_oeste_2"),
        (19.8, 8.5, "escombro_leste_1"),
        (19.8, -10.5, "escombro_leste_2"),
    ]:
        add_solid_box(concreto, cx - 0.75, 0.0, cz - 0.75, cx + 0.75, 1.05, cz + 0.75, label)

    # --- 6) Entorno Imediato: 7 Blocos Vizinhos Fechados (Skyline Campus do Vale - attached-image-07) ---
    # Blocos fechados fora da arena jogavel (sem colisao necessaria, fecham o horizonte com realismo)
    neighbor_blocks = [
        # 2 blocos paralelos vizinhos a Oeste (Bloco IV oeste)
        (-36.0, -25.5, 2.0, 16.0, 7.6),
        (-36.0, -25.5, -18.0, -4.0, 8.4),
        # 2 blocos paralelos vizinhos a Leste (Bloco IV leste)
        (25.5, 36.0, 2.0, 16.0, 8.0),
        (25.5, 36.0, -18.0, -4.0, 7.4),
        # 2 blocos paralelos ao Norte (extensao do Bloco IV / Biociencias)
        (-19.0, -4.0, -41.0, -29.0, 8.8),
        (4.0, 19.0, -41.0, -29.0, 8.2),
        # 1 predio administrativo transversal do INF ao Sul (barra inferior da planta baixa!)
        (-24.0, 24.0, 25.5, 34.0, 9.0),
    ]
    for nx0, nx1, nz0, nz1, nh in neighbor_blocks:
        tijolo.add_box(nx0, 0.0, nz0, nx1, nh - 0.8, nz1, uv_scale=0.38)
        concreto.add_box(nx0 - 0.25, nh - 0.8, nz0 - 0.25, nx1 + 0.25, nh, nz1 + 0.25, uv_scale=0.35)
        concreto.add_box(nx0 - 0.2, 3.6, nz0 - 0.2, nx1 + 0.2, 4.1, nz1 + 0.2, uv_scale=0.35)

    # --- 6b) Arvores low-poly do Campus do Vale (o campus e cercado de mata) ---
    # Tronco + 2 galhos (casca) e copa em 3 blocos escalonados (folhagem queimada).
    # Dentro da arena so o tronco colide; as de fora ficam entre o muro e os predios vizinhos.
    trng = random.Random(4347)

    def add_tree(x: float, z: float, h: float, label: str | None) -> None:
        tw = 0.18 + 0.03 * h
        trunk_top = h * 0.55
        tronco.add_box(x - tw, 0.0, z - tw, x + tw, trunk_top + 0.4, z + tw)
        if label:
            walls.append((x - tw - 0.05, x + tw + 0.05, z - tw - 0.05, z + tw + 0.05, label))
        a = trng.uniform(0.0, math.pi)
        for k in (0, 1):
            ang = a + k * math.pi
            bx, bz = x + math.cos(ang) * 0.55, z + math.sin(ang) * 0.55
            tronco.add_box(bx - 0.09, trunk_top - 0.6 + k * 0.4, bz - 0.09, bx + 0.09, trunk_top + 0.3 + k * 0.4, bz + 0.09)
        r = 0.9 + 0.16 * h
        y = trunk_top
        for scale_r, scale_h in ((1.0, 0.22), (0.72, 0.16), (0.42, 0.10)):
            rr = r * scale_r * trng.uniform(0.9, 1.08)
            hh = h * scale_h
            ox, oz = trng.uniform(-0.15, 0.15), trng.uniform(-0.15, 0.15)
            copa.add_box(x + ox - rr, y, z + oz - rr, x + ox + rr, y + hh, z + oz + rr)
            y += hh

    # Dentro da arena: cantos dos corredores externos (copa abaixo dos drones, que voam a ~6,2 m)
    for x, z, label in [(-19.6, 18.6, "arvore_sudoeste"), (19.6, 18.6, "arvore_sudeste"),
                        (-19.6, -21.8, "arvore_noroeste"), (19.6, -21.8, "arvore_nordeste")]:
        add_tree(x, z, 4.6, label)
    # Fora da arena: faixas entre o muro perimetral e os predios vizinhos
    for z in [-22.0, -16.5, -11.0, -5.5, 0.0, 5.5, 11.0, 16.5, 21.0]:
        add_tree(-24.0 + trng.uniform(-0.4, 0.4), z + trng.uniform(-1.0, 1.0), trng.uniform(6.5, 9.0), None)
        add_tree(24.0 + trng.uniform(-0.4, 0.4), z + trng.uniform(-1.0, 1.0), trng.uniform(6.5, 9.0), None)
    for x in [-19.0, -12.5, -6.0, 6.0, 12.5, 19.0]:
        add_tree(x + trng.uniform(-1.0, 1.0), 23.6 + trng.uniform(-0.3, 0.3), trng.uniform(6.0, 8.0), None)
        add_tree(x + trng.uniform(-1.0, 1.0), -28.0 + trng.uniform(-0.6, 0.6), trng.uniform(7.0, 9.5), None)

    # --- 7) Vegetacao pos-apocaliptica (cross-quads RGBA sem colisao, mato alto + trepadeiras) ---
    vrng = random.Random(2026)

    def point_inside_any_wall(px: float, pz: float, pad: float = 0.25) -> bool:
        for wx0, wx1, wz0, wz1, _ in walls:
            if wx0 - pad <= px <= wx1 + pad and wz0 - pad <= pz <= wz1 + pad:
                return True
        return False

    # Tufos de mato espalhados rente a paredes, rachaduras do asfalto, carros e canteiros
    tuft_anchors = [
        # Ao redor da entrada / placa do INF
        (-4.2, 16.4), (-3.5, 18.8), (3.8, 18.5), (4.6, 16.0), (-8.5, 16.3), (-11.2, 16.4),
        # Ao longo do patio central e carros
        (-4.5, 11.5), (-1.4, 9.0), (-4.2, 7.2), (4.3, 12.2), (4.5, 5.0),
        (1.2, -0.2), (4.4, -2.0), (-4.4, -1.8), (-4.6, -6.5), (4.6, -7.2),
        (-3.6, -15.2), (3.8, -14.8), (4.4, -18.5), (-4.6, -19.2),
        # Corredores externos e entornos dos 4 blocos
        (-19.2, 14.5), (-20.4, 4.0), (-19.0, -3.0), (-20.5, -14.5), (-18.8, -22.0),
        (19.2, 14.5), (20.4, 4.0), (19.0, -3.0), (20.5, -14.5), (18.8, -22.0),
        (-10.5, -21.5), (10.5, -21.5), (-14.5, 18.8), (14.5, 18.8),
        # Mato invadindo os cantos das salas dos 4 blocos
        (-15.8, 13.8), (-10.0, 4.2), (15.8, 13.8), (10.0, 4.2),
        (-15.8, -15.8), (-10.0, -6.2), (15.8, -15.8), (10.0, -6.2),
    ]
    for ax, az in tuft_anchors:
        for _ in range(4):
            tx = ax + vrng.uniform(-1.3, 1.3)
            tz = az + vrng.uniform(-1.3, 1.3)
            if tx < MAP_MIN_X + 0.5 or tx > MAP_MAX_X - 0.5 or tz < MAP_MIN_Z + 0.5 or tz > MAP_MAX_Z - 0.5:
                continue
            if point_inside_any_wall(tx, tz, pad=0.1):
                continue
            tw = vrng.uniform(0.75, 1.35)
            th = vrng.uniform(0.55, 1.10)
            vegetacao.add_cross_tuft(tx, 0.0, tz, tw, th, vrng.uniform(0.0, math.pi))

    # Trepadeiras caindo das passarelas e vigas do INF
    for vx, vz, nvec in [
        (-5.45, 13.5, (1.0, 0.0, 0.0)),
        (-5.45, 5.2, (1.0, 0.0, 0.0)),
        (5.45, 12.0, (-1.0, 0.0, 0.0)),
        (5.45, -7.5, (-1.0, 0.0, 0.0)),
        (-5.45, -13.0, (1.0, 0.0, 0.0)),
    ]:
        vegetacao.add_vine_sheet(vx, 3.1, vz - 0.85, vx, 5.3, vz + 0.85, nvec)

    # --- Exporta malhas .obj ---
    DATA_DIR.mkdir(parents=True, exist_ok=True)
    tijolo.write(DATA_DIR / "campus_tijolo.obj")
    concreto.write(DATA_DIR / "campus_concreto.obj")
    piso.write(DATA_DIR / "campus_piso.obj")
    metal.write(DATA_DIR / "campus_metal.obj")
    vegetacao.write(DATA_DIR / "campus_vegetacao.obj")
    placa_inf.write(DATA_DIR / "campus_placa_inf.obj")
    placas.write(DATA_DIR / "campus_placas.obj")
    tronco.write(DATA_DIR / "campus_tronco.obj")
    copa.write(DATA_DIR / "campus_copa.obj")

    # --- Exporta src/campus_walls.inc ---
    inc_lines = [
        "// Gerado automaticamente por tools/generate_campus_map.py — NAO editar manualmente.\n",
        "// Os 4 primeiros WallAABB delimitam o perimetro externo da arena (usados em walkableMapArea).\n",
    ]
    for wx0, wx1, wz0, wz1, label in walls:
        inc_lines.append(f"{{{wx0:.3f}f, {wx1:.3f}f, {wz0:.3f}f, {wz1:.3f}f}}, // {label}\n")
    (SRC_DIR / "campus_walls.inc").write_text("".join(inc_lines), encoding="utf-8", newline="\n")

    print(
        f"Campus INF gerado com sucesso:\n"
        f"  tijolo:     {len(tijolo.faces)} tris\n"
        f"  concreto:   {len(concreto.faces)} tris\n"
        f"  piso:       {len(piso.faces)} tris\n"
        f"  metal:      {len(metal.faces)} tris\n"
        f"  vegetacao:  {len(vegetacao.faces)} tris\n"
        f"  placa_inf:  {len(placa_inf.faces)} tris\n"
        f"  placas:     {len(placas.faces)} tris\n"
        f"  arvores:    {len(tronco.faces)} + {len(copa.faces)} tris\n"
        f"  WallAABBs:  {len(walls)} caixas -> src/campus_walls.inc"
    )


if __name__ == "__main__":
    generate_textures()
    build_campus()
