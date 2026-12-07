"""Separa um modelo .glb com esqueleto em partes rigidas (.obj) para animacao hierarquica.

FONTE: modelo CC0 "Cat" da Quaternius (Poly Pizza); ver data/FONTES.txt.
Script gerado com auxilio de IA (ver PROMPTS.md). Usa apenas a biblioteca padrao do Python
e as funcoes de scripts/converter_glb_obj.py.

Cada vertice vai para a parte da junta (osso) com maior peso de skinning; cada triangulo vai
para a parte da maioria dos seus vertices. A pose, a escala e a orientacao sao as mesmas de
converter_glb_obj.py (pose de repouso, frente para -Z, pes em y = 0), entao as partes juntas
reproduzem a malha inteira. O pivo de cada parte e a posicao da junta de origem na pose de
repouso: o jogo gira a parte em torno desse ponto (T(pivo) * R * T(-pivo)).

Saida: <saida>_<parte>.obj para cada parte (usando o .mtl/.png ja existentes de <saida>) e
<saida>_partes.txt com uma linha "parte x y z" por pivo.

Uso: python scripts/separar_partes_glb.py <entrada.glb> <saida_sem_extensao> altura=N
Exemplo: python scripts/separar_partes_glb.py cat.glb data/teodora altura=1.1
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from converter_glb_obj import Glb, global_matrices, mat_mul, normalize, transform_dir, transform_point  # noqa: E402

# Junta do esqueleto da Quaternius -> parte do jogo. Juntas "_end" pertencem a parte da junta-mae.
PARTS = {
    "FrontLeg.L": "pata_de", "BackLeg.L": "pata_te",
    "FrontLeg.R": "pata_dd", "BackLeg.R": "pata_td",
    "Head": "cabeca", "Tail": "cauda",
}
# Ordem do arquivo de pivos: o corpo primeiro (raiz da hierarquia).
ORDER = ["corpo", "cabeca", "cauda", "pata_de", "pata_dd", "pata_te", "pata_td"]


def part_of(joint_name):
    base = joint_name[:-4] if joint_name.endswith("_end") else joint_name
    return PARTS.get(base, "corpo")


def main():
    if len(sys.argv) != 4 or not sys.argv[3].startswith("altura="):
        print(__doc__)
        sys.exit(1)
    src, dst = sys.argv[1], sys.argv[2]
    height = float(sys.argv[3].split("=")[1])
    glb = Glb(src)
    nodes = glb.json["nodes"]
    glob = global_matrices(glb)

    verts, tris = [], []  # verts: (pos, normal, uv, parte); tris: (a, b, c)
    pivots = {}
    for ni, node in enumerate(nodes):
        if "mesh" not in node or "skin" not in node:
            continue
        skin = glb.json["skins"][node["skin"]]
        joint_nodes = skin["joints"]
        inv = glb.accessor(skin["inverseBindMatrices"])
        joint_mats = [mat_mul(glob[j], inv[k]) for k, j in enumerate(joint_nodes)]
        for k, j in enumerate(joint_nodes):
            name = nodes[j].get("name", "")
            if name in PARTS:
                pivots[PARTS[name]] = glob[j][12:15]
        for prim in glb.json["meshes"][node["mesh"]]["primitives"]:
            attrs = prim["attributes"]
            pos = glb.accessor(attrs["POSITION"])
            nrm = glb.accessor(attrs["NORMAL"])
            uv = glb.accessor(attrs["TEXCOORD_0"])
            joints = glb.accessor(attrs["JOINTS_0"])
            weights = glb.accessor(attrs["WEIGHTS_0"])
            idx = [i[0] for i in glb.accessor(prim["indices"])]
            base = len(verts)
            for v in range(len(pos)):
                m = [0.0] * 16
                for j, w in zip(joints[v], weights[v]):
                    if w:
                        for k in range(16):
                            m[k] += w * joint_mats[int(j)][k]
                strongest = max(range(4), key=lambda c: weights[v][c])
                part = part_of(nodes[joint_nodes[int(joints[v][strongest])]].get("name", ""))
                verts.append([transform_point(m, pos[v]), normalize(transform_dir(m, nrm[v])), uv[v], part])
            for t in range(0, len(idx), 3):
                tris.append(tuple(base + idx[t + k] for k in range(3)))
    pivots["corpo"] = None

    # Mesma normalizacao de converter_glb_obj.py: gira 180 graus em Y (frente para -Z),
    # pes em y = 0, centro em x = z = 0 e escala pela altura pedida.
    def turn(p):
        return [-p[0], p[1], -p[2]]
    for v in verts:
        v[0], v[1] = turn(v[0]), turn(v[1])
    lo = [min(v[0][k] for v in verts) for k in range(3)]
    hi = [max(v[0][k] for v in verts) for k in range(3)]
    s = height / (hi[1] - lo[1])
    cx, cz = (lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2

    def place(p):
        return [(p[0] - cx) * s, (p[1] - lo[1]) * s, (p[2] - cz) * s]
    for v in verts:
        v[0] = place(v[0])
    for name, p in pivots.items():
        if p is not None:
            pivots[name] = place(turn(p))

    groups = {name: [] for name in ORDER}
    for t in tris:
        parts = [verts[i][3] for i in t]
        groups[max(set(parts), key=parts.count)].append(t)

    # Corpo: pivo no centro do tronco (media das juntas das patas e da cabeca/cauda na altura delas).
    legs = [pivots[p] for p in ("pata_de", "pata_dd", "pata_te", "pata_td")]
    pivots["corpo"] = [sum(p[k] for p in legs) / 4 for k in range(3)]

    name = os.path.basename(dst)
    for part in ORDER:
        used = sorted({i for t in groups[part] for i in t})
        remap = {old: new + 1 for new, old in enumerate(used)}
        with open("%s_%s.obj" % (dst, part), "w", newline="\n") as f:
            f.write("# Gerado por scripts/separar_partes_glb.py a partir de %s (parte %s)\n" % (os.path.basename(src), part))
            f.write("# FONTE e licenca: ver data/FONTES.txt\n")
            f.write("mtllib %s.mtl\nusemtl atlas\n" % name)
            for i in used:
                p, n, uv, _ = verts[i]
                f.write("v %.5f %.5f %.5f\n" % tuple(p))
                f.write("vn %.4f %.4f %.4f\n" % tuple(n))
                f.write("vt %.5f %.5f\n" % (uv[0], 1 - uv[1]))
            for t in groups[part]:
                a, b, c = (remap[i] for i in t)
                f.write("f %d/%d/%d %d/%d/%d %d/%d/%d\n" % (a, a, a, b, b, b, c, c, c))
        print("%-8s %4d triangulos, pivo (%.3f, %.3f, %.3f)" % ((part, len(groups[part])) + tuple(pivots[part])))
    with open(dst + "_partes.txt", "w", newline="\n") as f:
        f.write("# Pivos (metros, espaco do modelo) das partes de %s; gerado por scripts/separar_partes_glb.py\n" % name)
        for part in ORDER:
            f.write("%s %.5f %.5f %.5f\n" % ((part,) + tuple(pivots[part])))


if __name__ == "__main__":
    main()
