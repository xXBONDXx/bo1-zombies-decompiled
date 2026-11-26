#!/usr/bin/env python3
"""weaponkit - turns free (CC0) gun models into a Black Ops weapon pack (mods/freeguns). Not part of the original game.

    python3 tools/weaponkit/weaponkit.py                    build everything into mods/freeguns/modtools and the lists
    python3 tools/weaponkit/weaponkit.py --preview DIR      also a side view of every gun with its anchor and muzzle

Input: tools/weaponkit/pack.json (the guns) and the OBJ / MTL / PNG sources under tools/weaponkit/sources.
Output:
  mods/freeguns/modtools/model_export/freeguns/<model>.xmodel_export   the models, Black Ops' text model format
  mods/freeguns/modtools/texture_assets/freeguns/<image>.tga           their textures
  mods/freeguns/modtools/source_data/freeguns.gdt                      the model and material assets for the converter
  mods/freeguns/modtools/mod.csv                                       what the linker puts in mod.ff
  mods/freeguns/weaponclones.txt                                       the weapons the engine makes (src/bgame/bg_mod_weapons.cpp)
  mods/freeguns/maps/freeguns/_list.gsc                                the same list for the mod's script
mods/freeguns/build_weapons.ps1 (on the player's PC) runs the Black Ops Mod Tools on modtools/ and installs mod.ff.

Each gun is a clone of a Black Ops gun (its animations, sounds, damage, reloads) with the new model. The model gets the
bones Black Ops weapon models start with: tag_weapon (the root, where the base gun's animations hold it: the "anchor")
and tag_flash (the muzzle, where the flash and the shots come from). Units are inches, X forward, Y left, Z up. Every
triangle is written twice, once each way round, so the gun is solid whichever winding the engine culls.
"""
import json
import math
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
MOD = os.path.join(ROOT, 'mods', 'freeguns')


def load_obj(path):
    """vertices, uvs, normals, faces [(material, [(v, vt, vn), ...])], mtllib"""
    V, T, N, F = [], [], [], []
    mtl = None
    mtllib = None
    for line in open(path, encoding='latin-1'):
        s = line.split()
        if not s:
            continue
        if s[0] == 'v':
            V.append(tuple(float(x) for x in s[1:4]))
        elif s[0] == 'vt':
            T.append((float(s[1]), float(s[2]) if len(s) > 2 else 0.0))
        elif s[0] == 'vn':
            N.append(tuple(float(x) for x in s[1:4]))
        elif s[0] == 'usemtl':
            mtl = s[1]
        elif s[0] == 'mtllib':
            mtllib = line.split(None, 1)[1].strip()
        elif s[0] == 'f':
            corners = []
            for c in s[1:]:
                p = c.split('/')
                vi = int(p[0])
                ti = int(p[1]) if len(p) > 1 and p[1] else 0
                ni = int(p[2]) if len(p) > 2 and p[2] else 0
                corners.append((vi - 1 if vi > 0 else len(V) + vi, ti - 1 if ti > 0 else (len(T) + ti if ti else -1),
                                ni - 1 if ni > 0 else (len(N) + ni if ni else -1)))
            F.append((mtl, corners))
    return V, T, N, F, mtllib


def load_mtl(path):
    mats = {}
    cur = None
    if not path or not os.path.exists(path):
        return mats
    for line in open(path, encoding='latin-1'):
        s = line.split()
        if not s:
            continue
        if s[0] == 'newmtl':
            cur = s[1]
            mats[cur] = {'Kd': (0.8, 0.8, 0.8), 'map': None}
        elif cur and s[0] == 'Kd':
            mats[cur]['Kd'] = tuple(float(x) for x in s[1:4])
        elif cur and s[0] == 'map_Kd':
            mats[cur]['map'] = line.split(None, 1)[1].strip()
    return mats


def linear_to_srgb(c):
    c = max(0.0, min(1.0, c))
    return 12.92 * c if c <= 0.0031308 else 1.055 * c ** (1 / 2.4) - 0.055


def write_tga(path, w, h, pixels):
    """pixels: rows top to bottom of (r, g, b) bytes; 24-bit uncompressed, top-left origin"""
    with open(path, 'wb') as f:
        f.write(struct.pack('<BBBHHBHHHHBB', 0, 0, 2, 0, 0, 0, 0, 0, w, h, 24, 0x20))
        for row in pixels:
            f.write(bytes(b for (r, g, bl) in row for b in (bl, g, r)))


def png_to_tga(src, dst):
    from PIL import Image
    im = Image.open(src).convert('RGB')
    w, h = im.size
    px = im.load()
    write_tga(dst, w, h, [[px[x, y] for x in range(w)] for y in range(h)])


AXES = {
    # source axes -> (X forward, Y left, Z up)
    'kenney': lambda v: (-v[2], -v[0], v[1]),      # Y up, muzzle towards -Z
    'quaternius': lambda v: (v[0], -v[2], v[1]),   # Y up, muzzle towards +X
}


def convert(gun, kits, out_models, out_images, preview_dir=None):
    src = os.path.join(HERE, 'sources', gun['source'])
    V, T, N, F, mtllib = load_obj(src)
    mats = load_mtl(os.path.join(os.path.dirname(src), mtllib) if mtllib else None)
    kit = kits[gun['kit']]
    axis = AXES[kit['axes']]
    P = [axis(v) for v in V]
    Nn = [axis(n) for n in N]
    xs = [p[0] for p in P]; zs = [p[2] for p in P]
    length = max(xs) - min(xs)
    scale = gun['length'] / length
    rear, front = min(xs), max(xs)
    bottom, top = min(zs), max(zs)
    ys = [p[1] for p in P]
    midy = (min(ys) + max(ys)) / 2
    # the anchor (tag_weapon): fractions of the length from the rear and of the height from the bottom
    ax = rear + gun.get('anchor', kit['anchor'])[0] * (front - rear)
    az = bottom + gun.get('anchor', kit['anchor'])[1] * (top - bottom)
    P = [((p[0] - ax) * scale, (p[1] - midy) * scale, (p[2] - az) * scale) for p in P]
    # the muzzle (tag_flash): the front end, at the mean height of the front 4%
    xs = [p[0] for p in P]
    fx = max(xs)
    front_z = [p[2] for p in P if p[0] > fx - 0.04 * (fx - min(xs))]
    flash = (fx, 0.0, sum(front_z) / len(front_z))

    # the material: Kenney's shared colour map, or a palette of the MTL colours (one texel block per material)
    name = gun['model']
    if kit['texture'] == 'map':
        material = kit['material']
        image = kit['image']
        uv_of = lambda mtl, t: (T[t][0], 1.0 - T[t][1]) if t >= 0 else (0.5, 0.5)
        if not os.path.exists(os.path.join(out_images, image + '.tga')):
            source = os.path.join(HERE, 'sources', kit['image_source'])
            if source.lower().endswith('.tga'):
                import shutil
                shutil.copyfile(source, os.path.join(out_images, image + '.tga'))
            else:
                png_to_tga(source, os.path.join(out_images, image + '.tga'))
    else:
        used = sorted({m for m, _ in F})
        cells = max(2, math.ceil(math.sqrt(len(used))))
        size = 8 * cells
        rows = [[(128, 128, 128)] * size for _ in range(size)]
        cell_uv = {}
        for i, m in enumerate(used):
            kd = mats.get(m, {'Kd': (0.6, 0.6, 0.6)})['Kd']
            rgb = tuple(int(round(255 * linear_to_srgb(c))) for c in kd)
            cx, cy = i % cells, i // cells
            for yy in range(cy * 8, cy * 8 + 8):
                for xx in range(cx * 8, cx * 8 + 8):
                    rows[yy][xx] = rgb
            cell_uv[m] = ((cx + 0.5) / cells, (cy + 0.5) / cells)
        material = 'mtl_' + name
        image = name + '_col'
        write_tga(os.path.join(out_images, image + '.tga'), size, size, rows)
        uv_of = lambda mtl, t: cell_uv[mtl]

    # triangles (fan-split polygons), each written both ways round
    tris = []
    for mtl, corners in F:
        for k in range(1, len(corners) - 1):
            tri = [corners[0], corners[k], corners[k + 1]]
            a, b, c = (P[x[0]] for x in tri)
            e1 = [b[i] - a[i] for i in range(3)]; e2 = [c[i] - a[i] for i in range(3)]
            fn = (e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0])
            ln = math.sqrt(sum(x * x for x in fn)) or 1.0
            fn = tuple(x / ln for x in fn)
            vs = []
            for vi, ti, ni in tri:
                n = Nn[ni] if ni >= 0 else fn
                vs.append((vi, n, uv_of(mtl, ti)))
            tris.append(vs)
            tris.append([(vi, tuple(-x for x in n), uv) for vi, n, uv in reversed(vs)])

    out = []
    w = out.append
    w('// %s - made by tools/weaponkit/weaponkit.py from %s (%s, CC0)' % (name, gun['source'], kit['credit']))
    w('MODEL')
    w('VERSION 6')
    w('')
    w('NUMBONES 2')
    w('BONE 0 -1 "tag_weapon"')
    w('BONE 1 0 "tag_flash"')
    w('')
    for i, o in enumerate([(0.0, 0.0, 0.0), flash]):
        w('BONE %d' % i)
        w('OFFSET %.6f, %.6f, %.6f' % o)
        w('SCALE 1.000000, 1.000000, 1.000000')
        w('X 1.000000, 0.000000, 0.000000')
        w('Y 0.000000, 1.000000, 0.000000')
        w('Z 0.000000, 0.000000, 1.000000')
        w('')
    w('NUMVERTS %d' % len(P))
    for i, p in enumerate(P):
        w('VERT %d' % i)
        w('OFFSET %.6f, %.6f, %.6f' % p)
        w('BONES 1')
        w('BONE 0 1.000000')
        w('')
    w('NUMFACES %d' % len(tris))
    for t in tris:
        w('TRI 0 0 0 0')
        for vi, n, uv in t:
            w('VERT %d' % vi)
            w('NORMAL %.6f, %.6f, %.6f' % n)
            w('COLOR 1.000000 1.000000 1.000000 1.000000')
            w('UV 1 %.6f %.6f' % uv)
        w('')
    w('NUMOBJECTS 1')
    w('OBJECT 0 "%s"' % name)
    w('')
    w('NUMMATERIALS 1')
    w('MATERIAL 0 "%s" "Phong" "%s.tga"' % (material, image))
    for line in ['COLOR 0.000000 0.000000 0.000000 1.000000', 'TRANSPARENCY 0.000000 0.000000 0.000000 1.000000',
                 'AMBIENTCOLOR 0.000000 0.000000 0.000000 1.000000', 'INCANDESCENCE 0.000000 0.000000 0.000000 1.000000',
                 'COEFFS 0.800000 0.000000', 'GLOW 0.000000 0', 'REFRACTIVE 6 1.000000',
                 'SPECULARCOLOR -1.000000 -1.000000 -1.000000 1.000000', 'REFLECTIVECOLOR -1.000000 -1.000000 -1.000000 1.000000',
                 'REFLECTIVE -1 -1.000000', 'BLINN -1.000000 -1.000000', 'PHONG -1.000000']:
        w(line)
    w('')
    with open(os.path.join(out_models, name + '.xmodel_export'), 'w', newline='\r\n') as f:
        f.write('\n'.join(out))

    if preview_dir:
        from PIL import Image, ImageDraw
        W = 420
        xs = [p[0] for p in P]; zs = [p[2] for p in P]
        sc = (W - 40) / max(max(xs) - min(xs), max(zs) - min(zs))
        X = lambda x: 20 + (x - min(xs)) * sc
        Z = lambda z: W - 20 - (z - min(zs)) * sc
        im = Image.new('RGB', (W, W), 'white'); d = ImageDraw.Draw(im)
        for t in tris[::2]:
            d.polygon([(X(P[vi][0]), Z(P[vi][2])) for vi, _, _ in t], fill=(150, 150, 150), outline=(60, 60, 60))
        d.ellipse([X(0) - 5, Z(0) - 5, X(0) + 5, Z(0) + 5], fill=(0, 160, 0))
        d.ellipse([X(flash[0]) - 5, Z(flash[2]) - 5, X(flash[0]) + 5, Z(flash[2]) + 5], fill=(220, 0, 0))
        d.text((5, 5), '%s  %.1f in  (green: tag_weapon, red: tag_flash)' % (name, gun['length']), fill=(0, 0, 0))
        im.save(os.path.join(preview_dir, name + '.png'))
    return {'material': material, 'image': image, 'tris': len(tris), 'verts': len(P)}


def main():
    preview = None
    if '--preview' in sys.argv:
        preview = sys.argv[sys.argv.index('--preview') + 1]
        os.makedirs(preview, exist_ok=True)
    pack = json.load(open(os.path.join(HERE, 'pack.json')))
    kits = pack['kits']
    out = os.path.join(MOD, 'modtools')
    out_models = os.path.join(out, 'model_export', 'freeguns')
    out_images = os.path.join(out, 'texture_assets', 'freeguns')
    out_gdt = os.path.join(out, 'source_data')
    for d in (out_models, out_images, out_gdt):
        os.makedirs(d, exist_ok=True)
        for f in os.listdir(d):
            os.remove(os.path.join(d, f))
    materials = {}
    for gun in pack['guns']:
        info = convert(gun, kits, out_models, out_images, preview)
        materials[info['material']] = info['image']
        print('%-22s %5d verts %5d tris  %s' % (gun['model'], info['verts'], info['tris'], gun['title']))

    # the assets for the Mod Tools converter (source_data\freeguns.gdt)
    g = ['{']
    for gun in pack['guns']:
        g += ['\t"%s" ( "xmodel.gdf" )' % gun['model'], '\t{',
              '\t\t"filename" "model_export\\\\freeguns\\\\%s.xmodel_export"' % gun['model'],
              '\t\t"type" "rigid"', '\t}']
    for mtl, img in sorted(materials.items()):
        g += ['\t"%s" ( "material.gdf" )' % mtl, '\t{',
              '\t\t"template" "material.template"',
              '\t\t"materialType" "model phong"',
              '\t\t"colorMap" "texture_assets\\\\freeguns\\\\%s.tga"' % img,
              '\t\t"surfaceType" "metal"', '\t}']
    g.append('}')
    with open(os.path.join(out_gdt, 'freeguns.gdt'), 'w', newline='\r\n') as f:
        f.write('\n'.join(g) + '\n')
    with open(os.path.join(out, 'mod.csv'), 'w', newline='\r\n') as f:
        f.write('// made by tools/weaponkit/weaponkit.py: the free gun models (the weapons themselves are made by the engine)\n')
        for gun in pack['guns']:
            f.write('xmodel,%s\n' % gun['model'])

    # the engine's weapon clones and the script's list
    with open(os.path.join(MOD, 'weaponclones.txt'), 'w', newline='\n') as f:
        f.write('// made by tools/weaponkit/weaponkit.py from pack.json. Read by the engine (src/bgame/bg_mod_weapons.cpp):\n')
        f.write('// <weapon> <the Black Ops gun it is a copy of> <its model> "<display name>"\n')
        for gun in pack['guns']:
            f.write('%s %s %s "%s"\n' % (gun['name'], gun['base'], gun['model'], gun['title']))
            if gun.get('base_upgraded'):
                f.write('%s_upgraded %s %s "%s (upgraded)"\n' % (gun['name'], gun['base_upgraded'], gun['model'], gun['title']))
    s = ['// made by tools/weaponkit/weaponkit.py from pack.json: the free guns for the weapon catalog', '', 'add_all()', '{']
    for gun in pack['guns']:
        up = '"%s_upgraded"' % gun['name'] if gun.get('base_upgraded') else 'undefined'
        s.append('\tmaps\\_modweapons::cat_add( "%s", %s, "%s", "%s", %d, "%s" );' % (
            gun['name'], up, gun['title'], gun['class'], gun['cost'], gun['vox']))
    s.append('}')
    os.makedirs(os.path.join(MOD, 'maps', 'freeguns'), exist_ok=True)
    with open(os.path.join(MOD, 'maps', 'freeguns', '_list.gsc'), 'w', newline='\n') as f:
        f.write('\n'.join(s) + '\n')


if __name__ == '__main__':
    main()
