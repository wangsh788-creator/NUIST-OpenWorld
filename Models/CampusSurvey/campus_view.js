// On-demand rendering of the same N219 exterior data shipped with the Windows build.
import * as T from 'three';

const coord = new T.Vector3();
const rotation = new T.Matrix4();
const green = new T.Color();
const lut = Float32Array.from({ length: 256 }, (_, i) => new T.Color(i * 0x010101).r);

function geometry(bytes, offset, rec) {
    const first = offset + rec.offset,
        n = rec.count;
    const geo = new T.BufferGeometry();
    for (const [name, w, step] of [
        ['position', 3, 0],
        ['normal', 3, 12],
        ['uv', 2, 24],
    ]) {
        geo.setAttribute(
            name,
            new T.BufferAttribute(new Float32Array(bytes, first + n * step, n * w), w)
        );
    }
    const rgb = new Uint8Array(n * 3);
    const c = new Uint8Array(bytes, first + n * 32, n * 4);
    for (let i = 0, j = 0, k = 0; i < n; i++, j += 3, k += 4) {
        rgb[j] = Math.round(255 * lut[c[k]]);
        rgb[j + 1] = Math.round(255 * lut[c[k + 1]]);
        rgb[j + 2] = Math.round(255 * lut[c[k + 2]]);
    }
    geo.setAttribute('color', new T.BufferAttribute(rgb, 3, true));
    const idx = new Uint32Array(bytes, first + 36 * n, rec.numIdx);
    geo.setIndex(new T.BufferAttribute(n <= 65535 ? new Uint16Array(idx) : idx, 1));
    const b = rec.bounds;
    geo.boundingBox = new T.Box3(new T.Vector3(...b.slice(0, 3)), new T.Vector3(...b.slice(3)));
    geo.boundingSphere = geo.boundingBox.getBoundingSphere(new T.Sphere());
    return geo;
}

function material(key, maps) {
    const args = { map: maps[key] || null, vertexColors: true };
    if (key === 'branch' || key === 'plane') {
        return new T.MeshLambertMaterial({ ...args, side: T.DoubleSide, alphaTest: 0.38 });
    }
    if (key === 'glass' || key === 'skylight') {
        const clear = new T.MeshPhongMaterial({
            ...args,
            transparent: true,
            opacity: key === 'glass' ? 0.29 : 0.64,
            side: T.DoubleSide,
            specular: 0x6b8b98,
            depthWrite: false,
        });
        clear.forceSinglePass = true;
        return clear;
    }
    if (key === 'water') return new T.MeshPhongMaterial({ ...args, shininess: 60, specular: 0x869b9a });
    if (key === 'window' || key === 'metal' || key === 'landmarkglass') {
        return new T.MeshPhongMaterial({
            ...args,
            shininess: 32,
            specular: 0x434645,
            side: T.DoubleSide,
        });
    }
    if (key === 'landmark') return new T.MeshLambertMaterial({ ...args, side: T.DoubleSide });
    if (key === 'signboard' || key === 'glow') {
        return new T.MeshBasicMaterial({ ...args, alphaTest: 0.45 });
    }
    return new T.MeshLambertMaterial(args);
}

function makeRows(rows) {
    const result = [];
    for (const [x, y, z, yaw, u, v, w, r = 255, g = 255, b = 255] of rows) {
        rotation
            .makeRotationY(-yaw)
            .scale(coord.set(u, v, w))
            .setPosition(x, y, z);
        green.setRGB(0.28 + 0.72 * lut[r], 0.28 + 0.72 * lut[g], 0.28 + 0.72 * lut[b]);
        result.push({ x, z, mat: Float32Array.from(rotation.elements), color: green.toArray() });
    }
    return result;
}

export function worldScene(buffers, maps) {
    const group = new T.Group(),
        materials = new Map(),
        instanced = [],
        fixed = [];
    const noShadow = new Set([
        'water',
        'glow',
        'signboard',
        'paint',
        'distant',
        'glass',
        'plane',
        'skylight',
    ]);
    for (const bytes of buffers) {
        const view = new DataView(bytes);
        if (view.getUint32(0) !== 0x4e323139) throw Error('N219 header');
        const n = view.getUint32(4, true);
        const pack = JSON.parse(new TextDecoder().decode(new Uint8Array(bytes, 8, n)));
        const farTypes = new Set(pack.batches.filter((g) => g.lod).map((g) => g.group));
        const rows = new Map(
            Object.entries(pack.instances).map(([id, points]) => [id, makeRows(points)])
        );
        for (const rec of pack.batches) {
            const { group: kind, mat } = rec,
                items = rows.get(kind);
            if (kind !== 'world' && !items) continue;
            if (!materials.has(mat)) materials.set(mat, material(mat, maps));
            const geo = geometry(bytes, n + 8, rec);
            let obj;
            if (items) {
                obj = new T.InstancedMesh(geo, materials.get(mat), items.length);
                obj.instanceColor = new T.InstancedBufferAttribute(
                    new Float32Array(items.length * 3),
                    3
                );
                obj.instanceMatrix.setUsage(T.DynamicDrawUsage);
                obj.instanceColor.setUsage(T.DynamicDrawUsage);
                obj.frustumCulled = false;
                instanced.push({ obj, items, kind, far: rec.lod === 1, tree: farTypes.has(kind) });
            } else {
                obj = new T.Mesh(geo, materials.get(mat));
                fixed.push({ obj, mat });
            }
            obj.name = kind + '_' + mat;
            obj.matrixAutoUpdate = false;
            obj.castShadow = !noShadow.has(mat);
            obj.receiveShadow = !noShadow.has(mat);
            group.add(obj);
        }
    }
    let x = Infinity,
        z = Infinity,
        height = Infinity;
    function update(camera) {
        const p = camera.position;
        if (Math.hypot(x - p.x, height - p.y, z - p.z) < 5) return;
        x = p.x;
        z = p.z;
        height = p.y;
        const worldFar = Math.max(780, height * 2.7);
        for (const { obj, mat } of fixed) {
            const limit = mat === 'signboard' ? 520 : mat === 'paint' ? 800 : worldFar;
            obj.visible = obj.geometry.boundingBox.distanceToPoint(p) < limit;
        }
        for (const { obj, items, kind, tree, far } of instanced) {
            let count = 0;
            const min = far ? 122 ** 2 : 0;
            const max = tree
                ? far
                    ? worldFar ** 2
                    : 122 ** 2
                : (kind === 'shrub' ? 290 : kind === 'lamp' ? 610 : 855) ** 2;
            for (const item of items) {
                const dist = (x - item.x) ** 2 + (z - item.z) ** 2 + height ** 2;
                if (dist < min || dist >= max) continue;
                obj.instanceMatrix.array.set(item.mat, count * 16);
                obj.instanceColor.array.set(item.color, count * 3);
                count++;
            }
            obj.visible = count > 0;
            obj.count = count;
            if (!count) continue;
            for (const [attr, size] of [
                [obj.instanceMatrix, 16],
                [obj.instanceColor, 3],
            ]) {
                attr.clearUpdateRanges();
                attr.addUpdateRange(0, count * size);
                attr.needsUpdate = true;
            }
        }
    }
    return { group, update };
}
