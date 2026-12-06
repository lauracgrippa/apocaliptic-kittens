"""Converte modelos .glb (glTF binario) em .obj + .mtl + textura .png para o jogo.

FONTE: modelos CC0 baixados da Poly Pizza (https://poly.pizza); ver data/FONTES.txt.
Script gerado com auxilio de IA (ver PROMPTS.md). Usa apenas a biblioteca padrao do Python.

O que o script faz com cada modelo:
- poe as malhas com esqueleto (skin) na pose de repouso: cada vertice e transformado
  pela soma ponderada de (matriz global da junta x matriz inversa de bind), como no
  vertex skinning do glTF;
- aplica as transformacoes dos nos nas malhas sem esqueleto;
- normaliza: frente do modelo para -Z (convencao do jogo), origem no centro dos pes
  (y = 0) e escala para a altura (ou comprimento) pedida em metros;
- textura: se o glTF traz a imagem (atlas de cores), ela e exportada como esta;
  se o modelo so tem cores de material, gera um atlas de cores (uma celula por
  material) e aponta o UV de cada vertice para o centro da celula do seu material.
  E o mesmo esquema de textura-paleta que a Quaternius usa nos modelos texturizados.

Uso: python scripts/converter_glb_obj.py <entrada.glb> <saida_sem_extensao> <altura|comprimento=N> [girar=graus]
     [cor=R,G,B:R,G,B ...]   troca cores exatas da textura embutida (ex.: deixar a gata laranja)
Exemplo: python scripts/converter_glb_obj.py cat.glb data/teodora comprimento=1.7
"""
import json
import math
import os
import struct
import sys
import zlib

COMPONENTS = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}
CTYPES = {5120: "b", 5121: "B", 5122: "h", 5123: "H", 5125: "I", 5126: "f"}


def mat_mul(a, b):
    """Produto de matrizes 4x4 em ordem coluna (como o glTF)."""
    r = [0.0] * 16
    for c in range(4):
        for row in range(4):
            r[c * 4 + row] = sum(a[k * 4 + row] * b[c * 4 + k] for k in range(4))
    return r


def mat_trs(t, q, s):
    x, y, z, w = q
    rot = [
        1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w), 0,
        2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w), 0,
        2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y), 0,
        0, 0, 0, 1,
    ]
    for c in range(3):
        for row in range(3):
            rot[c * 4 + row] *= s[c]
    rot[12], rot[13], rot[14] = t
    return rot


def transform_point(m, p):
    return [m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12],
            m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13],
            m[2] * p[0] + m[6] * p[1] + m[10] * p[2] + m[14]]


def transform_dir(m, d):
    return [m[0] * d[0] + m[4] * d[1] + m[8] * d[2],
            m[1] * d[0] + m[5] * d[1] + m[9] * d[2],
            m[2] * d[0] + m[6] * d[1] + m[10] * d[2]]


def normalize(v):
    n = math.sqrt(sum(c * c for c in v)) or 1.0
    return [c / n for c in v]


class Glb:
    def __init__(self, path):
        data = open(path, "rb").read()
        if data[:4] != b"glTF":
            raise ValueError("nao e um arquivo .glb: " + path)
        json_len = struct.unpack_from("<I", data, 12)[0]
        self.json = json.loads(data[20:20 + json_len])
        bin_off = 20 + json_len
        bin_len = struct.unpack_from("<I", data, bin_off)[0]
        self.bin = data[bin_off + 8:bin_off + 8 + bin_len]

    def accessor(self, index):
        acc = self.json["accessors"][index]
        view = self.json["bufferViews"][acc["bufferView"]]
        n = COMPONENTS[acc["type"]]
        fmt = CTYPES[acc["componentType"]]
        size = struct.calcsize("<" + fmt)
        stride = view.get("byteStride", size * n)
        base = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
        out = []
        for i in range(acc["count"]):
            vals = struct.unpack_from("<" + fmt * n, self.bin, base + i * stride)
            if acc.get("normalized"):
                top = {5121: 255.0, 5123: 65535.0, 5120: 127.0, 5122: 32767.0}[acc["componentType"]]
                vals = [v / top for v in vals]
            out.append(list(vals))
        return out

    def image_bytes(self, index):
        img = self.json["images"][index]
        view = self.json["bufferViews"][img["bufferView"]]
        start = view.get("byteOffset", 0)
        return self.bin[start:start + view["byteLength"]], img.get("mimeType", "image/png")


def global_matrices(glb):
    nodes = glb.json["nodes"]
    local = []
    for n in nodes:
        if "matrix" in n:
            local.append(list(n["matrix"]))
        else:
            local.append(mat_trs(n.get("translation", [0, 0, 0]), n.get("rotation", [0, 0, 0, 1]),
                                 n.get("scale", [1, 1, 1])))
    glob = [None] * len(nodes)

    def visit(i, parent):
        glob[i] = mat_mul(parent, local[i])
        for c in nodes[i].get("children", []):
            visit(c, glob[i])

    identity = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1]
    for root in glb.json["scenes"][glb.json.get("scene", 0)]["nodes"]:
        visit(root, identity)
    return glob


def collect(glb):
    """Retorna lista de (material, posicoes, normais, uvs, indices) ja na pose de repouso."""
    glob = global_matrices(glb)
    parts = []
    for ni, node in enumerate(glb.json["nodes"]):
        if "mesh" not in node or glob[ni] is None:
            continue
        skin = glb.json["skins"][node["skin"]] if "skin" in node else None
        joint_mats = None
        if skin:
            inv = glb.accessor(skin["inverseBindMatrices"])
            joint_mats = [mat_mul(glob[j], inv[k]) for k, j in enumerate(skin["joints"])]
        for prim in glb.json["meshes"][node["mesh"]]["primitives"]:
            attrs = prim["attributes"]
            pos = glb.accessor(attrs["POSITION"])
            nrm = glb.accessor(attrs["NORMAL"]) if "NORMAL" in attrs else None
            uv = glb.accessor(attrs["TEXCOORD_0"]) if "TEXCOORD_0" in attrs else None
            idx = [i[0] for i in glb.accessor(prim["indices"])] if "indices" in prim else list(range(len(pos)))
            if joint_mats:
                joints = glb.accessor(attrs["JOINTS_0"])
                weights = glb.accessor(attrs["WEIGHTS_0"])
            out_p, out_n = [], []
            for v in range(len(pos)):
                if joint_mats:
                    m = [0.0] * 16
                    for j, w in zip(joints[v], weights[v]):
                        if w:
                            for k in range(16):
                                m[k] += w * joint_mats[int(j)][k]
                else:
                    m = glob[ni]
                out_p.append(transform_point(m, pos[v]))
                out_n.append(normalize(transform_dir(m, nrm[v])) if nrm else None)
            parts.append((prim.get("material", 0), out_p, out_n, uv, idx))
    return parts


def write_png(path, w, h, rgb_rows):
    raw = b"".join(b"\x00" + bytes(row) for row in rgb_rows)
    def chunk(tag, payload):
        return struct.pack(">I", len(payload)) + tag + payload + struct.pack(">I", zlib.crc32(tag + payload))
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    open(path, "wb").write(png)


def read_png(path):
    """Le PNG RGB/RGBA de 8 bits sem entrelacamento; retorna (largura, altura, canais, linhas)."""
    data = open(path, "rb").read()
    i, idat = 8, b""
    while i < len(data):
        n = struct.unpack(">I", data[i:i + 4])[0]
        tag, body = data[i + 4:i + 8], data[i + 8:i + 8 + n]
        i += 12 + n
        if tag == b"IHDR":
            w, h, depth, ctype = struct.unpack(">IIBB", body[:10])
            if depth != 8 or ctype not in (2, 6):
                raise ValueError("PNG nao suportado para troca de cor")
        elif tag == b"IDAT":
            idat += body
    raw = zlib.decompress(idat)
    bpp = 3 if ctype == 2 else 4
    rows, prev, k = [], bytes(w * bpp), 0
    for _ in range(h):
        filt, line = raw[k], bytearray(raw[k + 1:k + 1 + w * bpp])
        k += 1 + w * bpp
        for x in range(len(line)):
            a = line[x - bpp] if x >= bpp else 0
            up = prev[x]
            c = prev[x - bpp] if x >= bpp else 0
            if filt == 1:
                line[x] = (line[x] + a) & 255
            elif filt == 2:
                line[x] = (line[x] + up) & 255
            elif filt == 3:
                line[x] = (line[x] + (a + up) // 2) & 255
            elif filt == 4:
                pa, pb, pc = abs(up - c), abs(a - c), abs(a + up - 2 * c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else up if pb <= pc else c)) & 255
        rows.append(bytes(line))
        prev = bytes(line)
    return w, h, bpp, rows


def linear_to_srgb(c):
    c = max(0.0, min(1.0, c))
    return 12.92 * c if c <= 0.0031308 else 1.055 * c ** (1 / 2.4) - 0.055


def main():
    if len(sys.argv) < 4:
        print(__doc__)
        sys.exit(1)
    src, dst = sys.argv[1], sys.argv[2]
    mode, target = sys.argv[3].split("=")
    turn = 180.0
    recolor = {}
    for extra in sys.argv[4:]:
        if extra.startswith("girar="):
            turn = float(extra.split("=")[1])
        elif extra.startswith("cor="):
            old, new = extra[4:].split(":")
            recolor[tuple(int(c) for c in old.split(","))] = [int(c) for c in new.split(",")]
    glb = Glb(src)
    parts = collect(glb)
    materials = glb.json.get("materials", [{}])

    # Frente para -Z: o glTF usa +Z como frente; gira em torno de Y.
    a = math.radians(turn)
    ca, sa = math.cos(a), math.sin(a)
    for _, p, n, _, _ in parts:
        for i in range(len(p)):
            x, y, z = p[i]
            p[i] = [x * ca + z * sa, y, -x * sa + z * ca]
            if n[i]:
                x, y, z = n[i]
                n[i] = [x * ca + z * sa, y, -x * sa + z * ca]

    allp = [v for _, p, _, _, _ in parts for v in p]
    lo = [min(v[k] for v in allp) for k in range(3)]
    hi = [max(v[k] for v in allp) for k in range(3)]
    size = hi[1] - lo[1] if mode == "altura" else max(hi[0] - lo[0], hi[2] - lo[2])
    s = float(target) / size
    cx, cz = (lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2
    for _, p, _, _, _ in parts:
        for i in range(len(p)):
            p[i] = [(p[i][0] - cx) * s, (p[i][1] - lo[1]) * s, (p[i][2] - cz) * s]

    name = os.path.basename(dst)
    tex_name = name + ".png"
    tex_path = dst + ".png"
    image_index = None
    for m in materials:
        t = m.get("pbrMetallicRoughness", {}).get("baseColorTexture")
        if t is not None:
            image_index = glb.json["textures"][t["index"]]["source"]
    used = sorted({mat for mat, *_ in parts})
    cell_uv = {}
    if image_index is not None:
        data, mime = glb.image_bytes(image_index)
        if mime != "image/png":
            raise ValueError("textura embutida nao e PNG: " + mime)
        open(tex_path, "wb").write(data)
        if recolor:
            w, h, bpp, rows = read_png(tex_path)
            out = []
            for row in rows:
                line = []
                for x in range(w):
                    rgb = tuple(row[x * bpp:x * bpp + 3])
                    line += recolor.get(rgb, list(rgb))
                out.append(line)
            write_png(tex_path, w, h, out)
    else:
        # Atlas de cores: celulas de 8x8 pixels, uma por material, em sRGB.
        cell, cols = 8, 4
        rows_n = (len(used) + cols - 1) // cols
        w, h = cols * cell, rows_n * cell
        pix = [[0] * (w * 3) for _ in range(h)]
        for k, mat in enumerate(used):
            col = materials[mat].get("pbrMetallicRoughness", {}).get("baseColorFactor", [1, 1, 1, 1])
            rgb = [int(round(linear_to_srgb(c) * 255)) for c in col[:3]]
            cx0, cy0 = (k % cols) * cell, (k // cols) * cell
            for y in range(cy0, cy0 + cell):
                for x in range(cx0, cx0 + cell):
                    pix[y][x * 3:x * 3 + 3] = rgb
            # UV com origem embaixo (o jogo carrega a imagem invertida, como o OBJ espera).
            cell_uv[mat] = ((cx0 + cell / 2) / w, 1 - (cy0 + cell / 2) / h)
        write_png(tex_path, w, h, pix)

    with open(dst + ".mtl", "w", newline="\n") as f:
        f.write("# Gerado por scripts/converter_glb_obj.py\n")
        f.write("newmtl atlas\nKd 1 1 1\nKs 0 0 0\nmap_Kd %s\n" % tex_name)
    vcount = 0
    tris = 0
    with open(dst + ".obj", "w", newline="\n") as f:
        f.write("# Gerado por scripts/converter_glb_obj.py a partir de %s\n" % os.path.basename(src))
        f.write("# FONTE e licenca: ver data/FONTES.txt\n")
        f.write("mtllib %s.mtl\nusemtl atlas\n" % name)
        for mat, p, n, uv, idx in parts:
            for i in range(len(p)):
                f.write("v %.5f %.5f %.5f\n" % tuple(p[i]))
                f.write("vn %.4f %.4f %.4f\n" % tuple(n[i]))
                # UV do glTF so vale com a imagem embutida; sem ela, aponta para a celula do atlas.
                if uv is not None and image_index is not None:
                    f.write("vt %.5f %.5f\n" % (uv[i][0], 1 - uv[i][1]))
                else:
                    f.write("vt %.5f %.5f\n" % cell_uv[mat])
            for t in range(0, len(idx), 3):
                a, b, c = (vcount + idx[t + k] + 1 for k in range(3))
                f.write("f %d/%d/%d %d/%d/%d %d/%d/%d\n" % (a, a, a, b, b, b, c, c, c))
                tris += 1
            vcount += len(p)
    hi_out = [max(v[k] for _, p, _, _, _ in parts for v in p) for k in range(3)]
    lo_out = [min(v[k] for _, p, _, _, _ in parts for v in p) for k in range(3)]
    print("%s: %d triangulos, caixa x[%.2f,%.2f] y[%.2f,%.2f] z[%.2f,%.2f], textura %s" % (
        name, tris, lo_out[0], hi_out[0], lo_out[1], hi_out[1], lo_out[2], hi_out[2],
        "embutida" if image_index is not None else "atlas de %d cores" % len(used)))


if __name__ == "__main__":
    main()
