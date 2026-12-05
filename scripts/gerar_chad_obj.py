import math

def create_mesh_builder():
    return {"verts": [], "uvs": [], "normals": [], "faces": []}

def add_box(m, cx, cy, cz, sx, sy, sz, rx=0.0, ry=0.0, rz=0.0):
    hx, hy, hz = sx * 0.5, sy * 0.5, sz * 0.5
    local_v = [
        (-hx, -hy,  hz), ( hx, -hy,  hz), ( hx,  hy,  hz), (-hx,  hy,  hz),
        ( hx, -hy, -hz), (-hx, -hy, -hz), (-hx,  hy, -hz), ( hx,  hy, -hz),
        (-hx,  hy,  hz), ( hx,  hy,  hz), ( hx,  hy, -hz), (-hx,  hy, -hz),
        (-hx, -hy, -hz), ( hx, -hy, -hz), ( hx, -hy,  hz), (-hx, -hy,  hz),
        ( hx, -hy,  hz), ( hx, -hy, -hz), ( hx,  hy, -hz), ( hx,  hy,  hz),
        (-hx, -hy, -hz), (-hx, -hy,  hz), (-hx,  hy,  hz), (-hx,  hy, -hz),
    ]
    face_norms = [(0,0,1), (0,0,-1), (0,1,0), (0,-1,0), (1,0,0), (-1,0,0)]
    cx_a, sx_a = math.cos(rx), math.sin(rx)
    cy_a, sy_a = math.cos(ry), math.sin(ry)
    cz_a, sz_a = math.cos(rz), math.sin(rz)

    def rot(x, y, z):
        x1, y1, z1 = x*cz_a - y*sz_a, x*sz_a + y*cz_a, z
        x2, y2, z2 = x1, y1*cx_a - z1*sx_a, y1*sx_a + z1*cx_a
        return (x2*cy_a + z2*sy_a, y2, -x2*sy_a + z2*cy_a)

    for f_idx in range(6):
        bv = len(m["verts"]) + 1
        bu = len(m["uvs"]) + 1
        nx, ny, nz = rot(*face_norms[f_idx])
        m["normals"].append((nx, ny, nz))
        ni = len(m["normals"])
        for i in range(4):
            vx, vy, vz = rot(*local_v[f_idx*4 + i])
            m["verts"].append((vx + cx, vy + cy, vz + cz))
            m["uvs"].append((float(i in (1,2)), float(i in (2,3))))
        m["faces"].append(((bv,bu,ni), (bv+1,bu+1,ni), (bv+2,bu+2,ni)))
        m["faces"].append(((bv,bu,ni), (bv+2,bu+2,ni), (bv+3,bu+3,ni)))

def add_tapered(m, cx, cy, cz, wb, wt, db, dt, h):
    hy = h * 0.5
    b = [(-wb*.5,-hy, db*.5), ( wb*.5,-hy, db*.5), ( wb*.5,-hy,-db*.5), (-wb*.5,-hy,-db*.5)]
    t = [(-wt*.5, hy, dt*.5), ( wt*.5, hy, dt*.5), ( wt*.5, hy,-dt*.5), (-wt*.5, hy,-dt*.5)]
    quads = [(b[0],b[1],t[1],t[0]), (b[2],b[3],t[3],t[2]), (t[0],t[1],t[2],t[3]),
             (b[3],b[2],b[1],b[0]), (b[1],b[2],t[2],t[1]), (b[3],b[0],t[0],t[3])]
    for q in quads:
        pts = [(p[0]+cx, p[1]+cy, p[2]+cz) for p in q]
        u = (pts[1][0]-pts[0][0], pts[1][1]-pts[0][1], pts[1][2]-pts[0][2])
        v = (pts[2][0]-pts[0][0], pts[2][1]-pts[0][1], pts[2][2]-pts[0][2])
        nx, ny, nz = u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0]
        ln = math.sqrt(nx*nx+ny*ny+nz*nz) or 1.0
        m["normals"].append((nx/ln, ny/ln, nz/ln))
        ni = len(m["normals"])
        bv, bu = len(m["verts"])+1, len(m["uvs"])+1
        for idx, pt in enumerate(pts):
            m["verts"].append(pt)
            m["uvs"].append((float(idx in (1,2)), float(idx in (2,3))))
        m["faces"].append(((bv,bu,ni), (bv+1,bu+1,ni), (bv+2,bu+2,ni)))
        m["faces"].append(((bv,bu,ni), (bv+2,bu+2,ni), (bv+3,bu+3,ni)))

skin, hair, tank, short = create_mesh_builder(), create_mesh_builder(), create_mesh_builder(), create_mesh_builder()

for s in (-1.0, 1.0):
    add_box(skin, s*0.20, 0.06, -0.05, 0.16, 0.12, 0.28)
    add_box(skin, s*0.20, 0.30,  0.02, 0.18, 0.38, 0.19)
    add_box(skin, s*0.21, 0.65, -0.01, 0.25, 0.42, 0.26, rz=s*0.06)

add_box(short, 0.0, 0.94, 0.0, 0.56, 0.28, 0.32)
add_box(short, -0.21, 0.82, 0.0, 0.27, 0.16, 0.29)
add_box(short,  0.21, 0.82, 0.0, 0.27, 0.16, 0.29)

add_tapered(tank, 0.0, 1.38, 0.0, wb=0.50, wt=0.88, db=0.29, dt=0.42, h=0.62)
add_box(tank, -0.19, 1.50, -0.19, 0.34, 0.24, 0.10)
add_box(tank,  0.19, 1.50, -0.19, 0.34, 0.24, 0.10)
add_box(skin, 0.0, 1.66, -0.16, 0.34, 0.12, 0.14)
add_tapered(skin, 0.0, 1.74, 0.02, wb=0.64, wt=0.28, db=0.32, dt=0.24, h=0.14)
add_box(skin, 0.0, 1.83, -0.01, 0.25, 0.12, 0.24)

add_box(skin, 0.0, 2.02, -0.02, 0.29, 0.30, 0.30)
add_box(skin, 0.0, 1.91, -0.07, 0.28, 0.13, 0.27)
add_box(skin, 0.0, 2.04, -0.18, 0.06, 0.09, 0.07)

add_box(hair, 0.0, 2.18, -0.01, 0.31, 0.09, 0.32)
add_box(hair, 0.0, 2.05,  0.13, 0.30, 0.24, 0.06)
add_box(hair, 0.0, 2.09, -0.17, 0.29, 0.05, 0.06)
add_box(hair, 0.0, 1.91, -0.17, 0.29, 0.12, 0.11)
add_box(hair, -0.145, 1.97, -0.06, 0.04, 0.18, 0.22)
add_box(hair,  0.145, 1.97, -0.06, 0.04, 0.18, 0.22)

add_box(skin,  0.54, 1.60,  0.00, 0.28, 0.28, 0.28)
add_box(skin,  0.76, 1.65, -0.03, 0.34, 0.23, 0.23, rz=0.25)
add_box(skin,  0.90, 1.85, -0.07, 0.18, 0.32, 0.18, rz=-0.38)
add_box(skin,  0.79, 2.02, -0.10, 0.17, 0.16, 0.17)

add_box(skin, -0.54, 1.60,  0.00, 0.28, 0.28, 0.28)
add_box(skin, -0.66, 1.38, -0.03, 0.24, 0.34, 0.24, rz=-0.22)
add_box(skin, -0.71, 1.12, -0.12, 0.20, 0.32, 0.20, rx=0.35)
add_box(skin, -0.71, 0.96, -0.20, 0.18, 0.17, 0.18)

def save_obj(path, m, name):
    with open(path, "w") as f:
        f.write(f"# {name}\no {name}\n")
        for v in m["verts"]: f.write(f"v {v[0]:.4f} {v[1]:.4f} {v[2]:.4f}\n")
        for u in m["uvs"]:   f.write(f"vt {u[0]:.4f} {u[1]:.4f}\n")
        for n in m["normals"]: f.write(f"vn {n[0]:.4f} {n[1]:.4f} {n[2]:.4f}\n")
        for fc in m["faces"]:
            f.write("f " + " ".join(f"{a}/{b}/{c}" for a,b,c in fc) + "\n")

save_obj("data/chad_skin.obj",  skin,  "ChadSkin")
save_obj("data/chad_hair.obj",  hair,  "ChadHair")
save_obj("data/chad_tank.obj",  tank,  "ChadTank")
save_obj("data/chad_short.obj", short, "ChadShort")
print("Arquivos data/chad_*.obj gerados com sucesso!")
