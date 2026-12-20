// Draw the actual terrain subset with a north-up orthographic camera rotated
// into each photograph. The photograph stays intact underneath the canvas.
import * as T from 'three';

export function roofPreview(target, model) {
    const engine = new T.WebGLRenderer({ canvas: target, antialias: true, alpha: true });
    const scene = new T.Scene();
    scene.add(new T.HemisphereLight(0xf3f8ff, 0xd7cdbb, 1.46));
    const key = new T.DirectionalLight(0xffefdc, 1.95);
    key.position.set(33, 84, -52);
    scene.add(key);
    const copy = new T.Group();
    scene.add(copy);
    let last = null;
    return (entry) => {
        if (last === entry) return;
        copy.clear();
        for (const n of model.children) {
            if (!entry.ids.includes(n.name)) continue;
            const mesh = n.clone(false);
            mesh.visible = true;
            copy.add(mesh);
        }
        const [x, z] = entry.center,
            [w, h] = entry.metres;
        const camera = new T.OrthographicCamera(-w / 2, w / 2, h / 2, -h / 2, 1, 385);
        camera.up.set(-Math.sin(entry.angle), 0, -Math.cos(entry.angle));
        camera.position.set(x, 260, z);
        camera.lookAt(x, 0, z);
        engine.setSize(entry.px[0] * 2, entry.px[1] * 2, false);
        engine.render(scene, camera);
        last = entry;
    };
}
