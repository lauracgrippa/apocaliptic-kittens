"""Gera data/detalhe.png: textura procedural original (sem assets externos).

Script gerado com auxilio de IA (ver PROMPTS.md). Usa apenas a biblioteca padrao do Python.

Textura em tons de cinza com blocos de 8x8 pixels (mosqueado "pixelado" do visual retro)
e um ruido fino por pixel. O jogo a usa como textura padrao de todo objeto sem imagem
propria (Chads, detalhes do cenario, marcadores, particulas): a cor do objeto e
multiplicada por ela. Com 64 pixels e repeticao de 1 vez por metro, cada bloco tem
12,5 cm, como o antigo mosqueado calculado no shader.
"""
import random
import struct
import zlib
from pathlib import Path

SIZE, BLOCK = 64, 8
random.seed(4701)
block_value = [[random.uniform(0.84, 1.0) for _ in range(SIZE // BLOCK)] for _ in range(SIZE // BLOCK)]
rows = []
for y in range(SIZE):
    line = []
    for x in range(SIZE):
        v = block_value[y // BLOCK][x // BLOCK] + random.uniform(-0.03, 0.03)
        g = max(0, min(255, int(round(v * 255))))
        line += [g, g, g]
    rows.append(line)

raw = b"".join(b"\x00" + bytes(r) for r in rows)


def chunk(tag, payload):
    return struct.pack(">I", len(payload)) + tag + payload + struct.pack(">I", zlib.crc32(tag + payload))


png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 2, 0, 0, 0))
png += chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
out = Path(__file__).resolve().parent.parent / "data" / "detalhe.png"
out.write_bytes(png)
print(out)
