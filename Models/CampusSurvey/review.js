import * as T from 'three';
import { OrbitControls } from 'three/addons/controls/OrbitControls.js';
import { worldScene } from './campus_view.js';
import { roofPreview } from './overhead.js';

const $ = (id) => document.getElementById(id);
const raw = JSON.parse($('data').textContent);
$('data').remove();
const jpg = (id) =>
    (id === 'signboard' ? 'data:image/png;base64,' : 'data:image/jpeg;base64,') + raw[id];
async function unpack(id, store = raw) {
    let bytes;
    if (Uint8Array.fromBase64) bytes = Uint8Array.fromBase64(store[id]);
    else {
        const bin = atob(store[id]);
        bytes = new Uint8Array(bin.length);
        for (let i = 0; i < bin.length; i++) bytes[i] = bin.charCodeAt(i);
    }
    delete store[id];
    const stream = new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'));
    return new Response(stream).arrayBuffer();
}
const tabs = [
    {
        title: '大学生活动中心',
        label: '大活',
        zone: '中苑 · 西门',
        ids: ['862952689'],
        air: 39,
        pic: 'union40',
        desc: '从西门的黄色格栅往里看，楼梯在左边，玻璃门偏右。穿过门厅和短廊，就是铺着蓝、黄、红、绿地面的活动内院。',
        source: '校方西门、南侧实景和航拍 40',
        note: '格栅进深、楼梯和紫藤花廊按照片推估。',
        ref: '左侧能看见方格采光顶。其右是彩色内院，最下方的狭长构架是南廊。',
        photos: [
            ['西门', 0],
            ['南廊', 1],
        ],
        view: [-1843.6, 5.5, 350.2, -28, 2, 4],
        details: {
            门厅楼梯: [-1842.1, 2.45, 343.4, 0.45, -0.6, 11.95],
            拼色内院: [-1810, 2.9, 356.8, -12, 5.9, -3.5],
            南廊: [-1830, 4.3, 379, -16, 0.6, 9.3],
        },
        overview: [-1817, 6, 346, -58, 73, 54],
        cameras: {
            unionfront: '大活西门',
            unionglass: '格栅与门楣',
            unionstairs: '门厅楼梯',
            unionyard: '活动内院',
            unionside: '南侧花廊',
            unionhigh: '俯瞰',
            unionnight: '夜景',
        },
    },
    {
        title: '风云剧场',
        label: '风云剧场',
        zone: '中苑 · 大礼堂',
        ids: ['862952697'],
        air: 39,
        pic: 'theatre40',
        desc: '橙黄色外框里排着白色折板。沿正面宽台阶上到五组玻璃门，回头看两侧的花坛与立体字。粉色侧厅有单独的入口。',
        source: '校方正面、侧面实景和航拍 40',
        note: '屋顶保留“大礼堂”题字。立面高度、侧墙和小字按照片推估。',
        ref: '正门朝画面右侧。看双坡屋面、门前分列的两个花坛和北边副厅的独立台阶。',
        photos: [
            ['正面', 2],
            ['侧厅', 3],
        ],
        view: [-2001, 6, 393, 39, 2.6, -3.2],
        details: {
            副厅: [-2006, 5.5, 381, 23, 1.2, -17],
            花坛: [-2000, 1.55, 382, 11, 0.5, -4.4],
            折板: [-2004, 9.1, 393, 21, -2.3, 12],
        },
        overview: [-2023, 6, 392, 66, 51, -44],
        cameras: {
            theatreface: '大礼堂',
            theatreside: '北侧副厅',
            theatreclose: '花坛与立字',
            theatredusk: '黄昏',
            theatreair: '俯瞰',
        },
    },
    {
        title: '阅江楼',
        label: '阅江楼',
        zone: '西苑 · 双层柱廊',
        ids: ['1114843833'],
        air: 47,
        pic: 'pair48',
        desc: '从校徽下方走上台阶，穿过两排方柱进入天井。学院题字旁的竹丛、外楼梯和连廊是内院的辨认线索。',
        source: '校方东入口、内院、西侧实景和航拍 45、48',
        note: '六层围合式楼体。柱间距、石材与庭院图案按图估算。',
        ref: '浅色屋面围合一处大天井。对照旁边深色屋面的揽江楼，能看清两栋楼的位置关系。',
        photos: [
            ['东侧柱廊', 4],
            ['天井', 5],
            ['西侧', 6],
        ],
        view: [-2937, 10, 771, 42, 2.5, 12],
        details: {
            柱廊: [-2935.9, 6, 770.4, 11.3, -2.5, -9.1],
            天井: [-2947, 3, 805.2, 15.9, 9, 8.5],
            西侧: [-2968.5, 10, 817.2, -30, 2, 40],
        },
        overview: [-2945, 10, 804, 77, 87, 59],
        cameras: {
            yuegate: '东入口',
            yueplaza: '柱廊',
            yuecollege: '学院门前',
            yueyard: '天井',
            yuewest: '西侧街道',
            yuehigh: '屋面',
            yuegatenight: '夜景',
        },
    },
    {
        title: '揽江楼',
        label: '揽江楼',
        zone: '西苑 · 双天井',
        ids: ['685183294'],
        air: 44,
        pic: 'district45',
        desc: '东门的金色竖排楼名贴着蓝色玻璃幕墙。门厅南北各通一个天井，北面是与阅江楼相接的条纹广场。',
        source: '校方东门、北广场、沿街实景和航拍 45',
        note: '门厅布置与高差为推估，玻璃树影是固定贴图。',
        ref: '左侧深色屋面上有一条浅色修补带。向右上方看，条纹铺装和两排行道树连接阅江楼。',
        photos: [
            ['东门', 7],
            ['北广场', 8],
            ['沿街', 9],
        ],
        view: [-2867, 10, 894, 37, 1.5, -18],
        details: {
            北广场: [-2907.5, 6.5, 858.5, 15, -1, -42],
            北天井: [-2898.1, 8.1, 882, -6.7, -3, 14.8],
            南天井: [-2876.7, 7, 934.5, -0.3, -2.9, -19],
        },
        overview: [-2888, 10, 906, 121, 119, 70],
        cameras: {
            laneast: '东门',
            lanstreet: '沿街',
            lannorth: '北广场',
            lanblue: '转角幕墙',
            lanfoyer: '门厅',
            lanpatio: '北天井',
            lanquad: '南天井',
            lanwest: '西侧',
            westbars: '西苑双楼',
            lanstreetnight: '夜景',
        },
    },
    {
        title: '基嘉楼',
        label: '基嘉楼',
        zone: '中苑 · 老图书馆',
        ids: ['862952700'],
        air: 43,
        pic: 'view44',
        note: '三层主体参照校史记录。北翼退台和拱高为估算。',
        desc: '沿南立面看，浅蓝拱顶从中段延伸到东端。北侧较高的书库与南翼之间留出内凹庭院，西侧沿用平屋面。',
        source: '校方三维图、校史和航拍 44',
        ref: '看画面中部偏左，与高楼相邻的银蓝色拱顶。',
        view: [-1981, 7, 204, 47, 43, 61],
        cameras: { jijia: '南翼鸟瞰', door: '门前', jijianight: '入夜' },
    },
    {
        title: '水塔公园',
        label: '水塔公园',
        zone: '中苑 · 双塔',
        ids: ['tower-west', 'radar'],
        air: 42,
        pic: 'view43',
        note: '老水塔为估位，塔高、砖色和弧墙样式有推定成分。',
        desc: '保留白色球顶的长望塔，在西偏北方向补上老水塔。砖筒上的浅色圈梁、三扇凹窗和灰白蓄水段参照实景重做。蓝色步道穿过草坪，连接园内环路。',
        source: '校方三维图、校史馆和公园实景',
        ref: '白色球顶是长望塔。航拍用来核对周边位置。老水塔的实景照片见配准依据中的“水塔公园实景”。',
        view: [-2133, 16, 124, -54, 53, 91],
        cameras: { towers: '双塔', brick: '塔身', ground: '塔下', towersdusk: '黄昏' },
    },
    {
        title: '启明楼',
        label: '启明楼',
        zone: '中苑 · 水塔公园北',
        ids: ['1114839563'],
        air: 42,
        pic: 'view43',
        note: '分层、挑檐和窗间距由外观估算。',
        desc: '屋顶改成深灰平顶，门厅正上方的蓝绿色竖窗贯通三个楼层。浅色横向腰线、赭红底层和突出屋面的梯间构成新的轮廓。',
        source: '校方三维图、航拍 43',
        ref: '长望塔右边、靠道路的浅黄色长条楼，可以看到屋顶高差与深色竖窗。',
        view: [-2116, 8, 77, 37, 32, 67],
        cameras: { qiming: '立面' },
    },
    {
        title: '教职工活动中心',
        label: '教工活动中心',
        zone: '中苑 · 草坪东侧',
        ids: ['862952690'],
        air: 39,
        note: '端墙与采光带依据照片。檐口和拱顶高度为估算。',
        desc: '低矮的大跨屋盖上保留一条狭长的白色采光带。主厅上部有高窗，东端改为棕色封墙，南侧接一段较窄的附楼。',
        source: '校方三维图、航拍 40 和 44',
        ref: '照片右上方的深色大屋顶，白色采光带沿屋脊延伸。',
        view: [-1828, 6, 285, 48, 33, -62],
        cameras: { hall: '主厅', union: '两馆关系' },
    },
    {
        title: '硕园 1–3 栋',
        label: '硕园',
        zone: '东苑 · 学生宿舍',
        ids: ['860503919', '860503920', '860503921'],
        air: 42,
        pic: 'detail43',
        note: '热水器分布参照航拍，单组数量和平台深度为近似。',
        desc: '三栋楼采用四坡屋面、南侧弧形窗带和山墙外挑平台。1、2 栋屋顶增设两排集热器，3 栋保留连续的坡面。',
        source: '三维图、航拍 43 和 44',
        ref: '靠球场的三排宿舍。两片蓝色集热器与白色外挑平台是辨认线索。',
        view: [-1567, 12, 55, 108, 87, 95],
        cameras: { east: '楼群', solar: '集热器' },
    },
    {
        title: '文园宿舍区',
        label: '文园',
        zone: '西苑 · 21 栋宿舍',
        ids: [],
        air: 46,
        pic: 'detail47',
        note: '按同类外形复原，端部细节和集热器数量为推定。',
        desc: '划分缓坡红顶、浅色楼梯间与屋顶通透框架。各栋沿用原来的朝向和进深，选择楼号可以近看端墙和屋顶。',
        source: '三维图、航拍 47',
        ref: '照片近处和中部成排的宿舍有白色楼梯间，屋顶有高低不同的框架。',
        view: [-2973, 12, 310, -124, 311, 375],
        cameras: { west: '楼群', stair: '楼梯间' },
    },
];
let meta,
    mode = 'after',
    game = false,
    current = 0,
    cut = 0.5,
    shot = '',
    focus = 'all';
const versions = ['before', 'after'];
const layers = Object.fromEntries(versions.map((k) => [k, new T.Group()]));
const scene = new T.Scene(),
    camera = new T.PerspectiveCamera(39, 1, 0.08, 3400);
const sun = new T.DirectionalLight(0xfff2de, 2.2);
let renderer,
    controls,
    mapPlane,
    shadow,
    pending = false;
let campus,
    district = false,
    landmark;
const sharedMaps = {},
    places = new Map(),
    markers = [];
const stage = $('stage');
function button(target, text, onClick) {
    const btn = document.createElement('button');
    btn.textContent = text;
    btn.onclick = onClick;
    target.appendChild(btn);
    return btn;
}
function pressed(b, on) {
    b.setAttribute('aria-pressed', String(on));
}
function msg(id, text) {
    $(id).textContent = text;
}
function drawMap(canvas, cx, cz, metres, mini = false, fit = false) {
    const { width: w, height: h } = canvas,
        ctx = canvas.getContext('2d');
    const px = w / metres,
        X = (x) => w / 2 + (x - cx) * px,
        Z = (z) => h / 2 + (z - cz) * px;
    const path = (p, fill, line, width = 1) => {
        ctx.beginPath();
        for (const [x, z] of p) ctx.lineTo(X(x), Z(z));
        if (fill) {
            ctx.closePath();
            ctx.fillStyle = fill;
            ctx.fill();
        }
        if (line) {
            ctx.lineWidth = width;
            ctx.strokeStyle = line;
            ctx.stroke();
        }
    };
    const dot = (x, z, r, col) => {
        ctx.beginPath();
        ctx.arc(X(x), Z(z), r, 0, Math.PI * 2);
        ctx.fillStyle = col;
        ctx.fill();
    };
    ctx.fillStyle = mini ? '#f3f5ee' : '#e6eae3';
    ctx.fillRect(0, 0, w, h);
    for (const p of meta.plan.campus) path(p, mini ? '#e1e9dd' : '#dde6dc', '#cad7ce');
    for (const p of meta.plan.water) path(p, mini ? '#9dc4c3' : '#a9cdca');
    for (const [, p] of meta.plan.fields) path(p, '#b2cab7');
    ctx.lineCap = 'round';
    ctx.lineJoin = 'round';
    for (const [width, p] of meta.plan.roads)
        path(p, null, mini ? '#fbfcf7' : '#f8f9f6', Math.max(1, width * px));
    for (const [p, , id] of meta.plan.blocks) {
        const match = tabs[current].ids.includes(id);
        path(p, match && !fit && mini ? '#00645e' : mini ? '#93a9a4' : '#c9d4cf', '#abbcb7', 0.68);
    }
    if (!mini) {
        for (const [x, z] of meta.plan.trees) {
            if (X(x) < 0 || X(x) > w || Z(z) < 0 || Z(z) > h) continue;
            dot(x, z, 1.45 * px, '#9cb99b87');
        }
    } else if (!fit) {
        const [x, , z] = district ? landmark.view : tabs[current].view;
        dot(x, z, 18, '#00645e3d');
        dot(x, z, 11, '#fbfffc');
        dot(x, z, 7, '#00645e');
    }
    return { ctx, X, Z, dot, path };
}
// Widen the lens in a portrait window. Moving the camera backwards instead
// would put it on the far side of the walls of the courtyards.
let minFrameAspect = 1.18;
function updateLens() {
    const aspect = stage.clientWidth / Math.max(stage.clientHeight, 1);
    camera.aspect = aspect;
    const halfAngle = T.MathUtils.degToRad(39 / 2);
    camera.fov = Math.min(
        95,
        2 * T.MathUtils.radToDeg(Math.atan(Math.tan(halfAngle) * Math.max(1, minFrameAspect / aspect)))
    );
    camera.updateProjectionMatrix();
}
function setCamera(top = false, point = '') {
    if (!controls) return;
    const tab = tabs[current];
    const angled = point === '鸟瞰';
    let [x, y, z, dx, dy, dz] =
        (top || angled) && tab.overview ? tab.overview : tab.details?.[point] || tab.view;
    for (const btn of $('angles').children) pressed(btn, !top && btn.textContent === (point || '正面'));

    if (district) {
        [x, y, z, dx, dy, dz] = landmark.view;
        if (top && landmark.street) {
            [x, y, z, dx, dy, dz] = landmark.plan;
        }
        // In plan view keep both buildings and the shop visible on each side of the road.
        if (top && ['明德楼', '德克士', '尚贤楼'].includes(landmark.name)) {
            [x, y, z, dx, dy, dz] = [-1909, 3, 217, 0, 224, 0];
        }
    } else if (focus !== 'all') {
        if (focus === 'radar') {
            [x, z] = [-2106.52, 122.13];
            y = 23;
            dx = 31;
            dy = 20;
            dz = 61;
        } else {
            const v = meta.sites[focus];
            [x, z] = v.anchor;
            y = v.h / 2 || 10;
            const size = Math.max(28, ...v.ring.map(([u, w]) => 2 * Math.hypot(u - x, w - z)));
            dx = 0.64 * size;
            dy = 0.62 * size;
            dz = 0.94 * size;
            if (focus === 'tower-west') {
                dx = 15;
                dy = 8;
                dz = 33;
            }
        }
    }
    const whole = district && landmark.name === '全校';
    const street = district && landmark.street && !top;
    const venue = !district && tab.overview;
    const k = street ? 1 : whole ? 1.13 : venue && top ? 1.34 : venue && angled ? 1.27 : 1.04;
    minFrameAspect = street
        ? dy < 0
            ? 2.65
            : 1.95
        : whole
          ? 1.62
          : venue && top
            ? 1.0
            : venue
              ? 1.5
              : 1.18;
    const dist = Math.hypot(dx, dy, dz);
    controls.target.set(x, y, z);
    controls.minDistance = district && !street ? 12 : 3;
    controls.maxDistance = district ? Math.max(4650, dist * k * 1.25) : Math.max(330, dist * k * 2.2);
    camera.near = district && !street ? 0.55 : 0.08;
    camera.far = district ? 12000 : 3400;
    updateLens();
    controls.maxPolarAngle =
        (venue && dy < 0) || street
            ? Math.acos(Math.max(-0.56, (0.7 - y) / (dist * k)))
            : Math.PI * (district ? 0.458 : 0.488);
    camera.position.set(
        x + (top ? 0 : k * dx),
        y + (top ? dist * k : k * dy),
        z + (top ? 0.001 : k * dz)
    );
    controls.update();
    sun.target.position.copy(controls.target);
    sun.position
        .copy(controls.target)
        .add(
            new T.Vector3(
                (street && dx > 0) || (!district && tab.overview && tab.view[3] > 0) ? 1.66 : -1.36,
                2.27,
                1.04
            ).multiplyScalar(Math.max(60, dist * 0.62))
        );
    const range = street
        ? Math.max(36, dist * 0.82)
        : district
          ? Math.max(109, dist * 0.72)
          : dist * 0.74;
    Object.assign(sun.shadow.camera, {
        left: -range,
        right: range,
        bottom: -range,
        top: range,
        near: 0.5,
        far: Math.max(400, dist * 4),
    });
    sun.shadow.camera.updateProjectionMatrix();
    if (district) {
        drawMap($('map'), -2110, 447, 3100, true);
        draw();
        return;
    }
    const planSize = Math.max(318, dist * 3.3);
    mapPlane.scale.setScalar(planSize);
    mapPlane.position.set(x, -0.035, z);
    drawMap(mapPlane.material.map.image, x, z, planSize);
    mapPlane.material.map.needsUpdate = true;
    draw();
}

function draw() {
    if (!renderer || game || pending) return;
    pending = true;
    requestAnimationFrame(() => {
        pending = false;
        if (game) return;
        const width = stage.clientWidth,
            height = stage.clientHeight;
        $('north').style.transform = 'rotate(' + controls.getAzimuthalAngle() + 'rad)';
        if (district) {
            renderer.setScissorTest(false);
            layers.before.visible = layers.after.visible = false;
            campus.update(camera);
            scene.fog.density = Math.min(0.00084, 0.38 / Math.max(1, camera.position.y));
            renderer.shadowMap.enabled = camera.position.y < 410;
            renderer.render(scene, camera);
            drawLabels(width, height);
            return;
        }
        renderer.shadowMap.enabled = true;
        scene.fog.density = 0.00058;
        renderer.setScissorTest(true);
        for (const ver of versions) {
            if (mode !== 'split' && mode !== ver) continue;
            layers.before.visible = ver === 'before';
            layers.after.visible = ver === 'after';
            const x = mode === 'split' ? Math.round(cut * width) : 0;
            renderer.setScissor(
                ver === 'before' ? 0 : x,
                0,
                x && ver === 'before' ? x : width - x,
                height
            );
            renderer.render(scene, camera);
        }
        renderer.setScissorTest(false);
    });
}

function fillWorld(ver, bytes, textures) {
    const rgb = Float32Array.from({ length: 256 }, (_, i) => new T.Color(i * 0x010101).r);
    const mats = {};
    for (const { key, mat, n, indices, offset: b } of meta[ver]) {
        const geo = new T.BufferGeometry();
        const attr = (name, values, n) => geo.setAttribute(name, new T.BufferAttribute(values, n));
        attr('position', new Float32Array(bytes, b, 3 * n), 3);
        attr('normal', new Float32Array(bytes, b + 12 * n, 3 * n), 3);
        attr('uv', new Float32Array(bytes, b + 24 * n, 2 * n), 2);
        const c = new Uint8Array(bytes, b + 32 * n, n * 4);
        const colors = new Float32Array(n * 3);
        for (let i = 0; i < n; i++) {
            for (let j = 0; j < 3; j++) colors[3 * i + j] = rgb[c[4 * i + j]];
        }
        attr('color', colors, 3);
        geo.setIndex(new T.BufferAttribute(new Uint32Array(bytes, b + 36 * n, indices), 1));
        if (!mats[mat])
            mats[mat] = new T.MeshStandardMaterial({
                vertexColors: true,
                roughness: ['window', 'glass', 'landmarkglass'].includes(mat) ? 0.25 : 0.88,
                transparent: mat === 'glass',
                depthWrite: mat !== 'glass',
                opacity: mat === 'glass' ? 0.28 : 1,
                metalness: mat === 'metal' ? 0.22 : 0.015,
                map: textures[mat] || null,
                alphaTest: mat === 'signboard' ? 0.48 : 0,
                side: T.DoubleSide,
            });
        const mesh = new T.Mesh(geo, mats[mat]);
        mesh.name = key;
        mesh.castShadow = mesh.receiveShadow = mat !== 'glass';
        layers[ver].add(mesh);
    }
    scene.add(layers[ver]);
}

async function init() {
    const assets = await Promise.all(['meta', 'before', 'after'].map((k) => unpack(k)));
    meta = JSON.parse(new TextDecoder().decode(assets[0]));
    tabs.find((t) => t.label === '文园').ids = Object.keys(meta.sites)
        .filter((k) => meta.sites[k].name.startsWith('文'))
        .sort((a, b) => parseInt(meta.sites[a].name.slice(2)) - parseInt(meta.sites[b].name.slice(2)));
    tabs.forEach((t, i) => {
        const btn = button($('sites'), t.label, () => select(i));
        const num = document.createElement('b');
        num.textContent = String(i + 1).padStart(2, '0');
        btn.prepend(num);
    });
    const canvas = $('gl');
    if (!canvas.getContext('webgl2', { antialias: true, alpha: false })) {
        game = true;
        $('districtBtn').disabled = true;
        $('scene').disabled = true;
        $('scene').title = '浏览器未启用 WebGL 2，已切换至实机对比';
    } else {
        renderer = new T.WebGLRenderer({ canvas, antialias: true });
        renderer.setPixelRatio(Math.min(2, window.devicePixelRatio));
        renderer.shadowMap.enabled = true;
        renderer.shadowMap.type = T.PCFShadowMap;
        scene.background = new T.Color(0xdce9ea);
        scene.fog = new T.FogExp2(0xdce9ea, 0.00058);
        scene.add(new T.HemisphereLight(0xeaf4ff, 0xebdecb, 1.83));
        scene.add(sun, sun.target);
        sun.castShadow = true;
        sun.shadow.mapSize.set(2048, 2048);
        sun.shadow.bias = -0.00013;
        sun.shadow.normalBias = 0.041;
        sun.shadow.radius = 2.1;
        controls = new OrbitControls(camera, canvas);
        controls.maxPolarAngle = Math.PI * 0.488;
        controls.minPolarAngle = 0.0001;
        controls.addEventListener('change', draw);
        const img = document.createElement('canvas');
        img.width = img.height = 2048;
        const plan = new T.CanvasTexture(img);
        plan.colorSpace = T.SRGBColorSpace;
        plan.anisotropy = 4;
        mapPlane = new T.Mesh(new T.PlaneGeometry(1, 1), new T.MeshBasicMaterial({ map: plan }));
        mapPlane.rotation.x = -Math.PI / 2;
        scene.add(mapPlane);
        shadow = new T.Mesh(
            new T.PlaneGeometry(5000, 5000),
            new T.ShadowMaterial({ opacity: 0.229, color: 0x102728 })
        );
        shadow.rotation.x = -Math.PI / 2;
        shadow.position.y = -0.025;
        shadow.receiveShadow = true;
        scene.add(shadow);
        const loader = new T.TextureLoader(),
            textures = sharedMaps;
        await Promise.all(
            meta.textures.map(async (name) => {
                const tex = await loader.loadAsync(jpg(name));
                tex.colorSpace = T.SRGBColorSpace;
                tex.anisotropy = Math.min(8, renderer.capabilities.getMaxAnisotropy());
                tex.wrapS = tex.wrapT = T.RepeatWrapping;
                textures[name] = tex;
            })
        );
        textures.landmarkglass = textures.landmark;
        versions.forEach((v, i) => fillWorld(v, assets[i + 1], textures));
        function resize() {
            const w = stage.clientWidth,
                h = stage.clientHeight;
            updateLens();
            renderer.setSize(w, h, false);
            draw();
        }
        resize();
        new ResizeObserver(resize).observe(stage);
    }
    setupPlaces();
    select(0);
    $('loading').hidden = true;
}
function select(i) {
    current = i;
    focus = 'all';
    const entry = tabs[i];
    shot = Object.keys(entry.cameras)[0];
    for (const [j, b] of [...$('sites').children].entries()) pressed(b, i === j);
    $('sites').children[i].scrollIntoView({ block: 'nearest', inline: 'nearest' });
    msg('place', entry.zone);
    msg('seq', String(i + 1).padStart(2, '0') + ' / ' + tabs.length);
    const photos = $('photos');
    photos.replaceChildren();
    $('photoLinks').hidden = !entry.photos;
    for (const [name, idx] of entry.photos || []) {
        const link = document.createElement('a');
        link.href = raw.photoLinks[idx];
        link.textContent = name + ' ↗';
        link.target = '_blank';
        link.rel = 'noopener noreferrer';
        photos.appendChild(link);
    }
    for (const k of ['desc', 'source', 'note']) msg(k, entry[k]);
    msg('name', entry.title);
    $('ref').firstChild.textContent = entry.photos && renderer ? '航拍与模型叠合 ' : '查看参考航拍 ';
    $('building').replaceChildren(new Option('浏览整组建筑', 'all'));
    for (const k of entry.ids)
        $('building').add(new Option(k === 'radar' ? '长望塔' : meta.sites[k].name, k));
    $('capturelist').replaceChildren();
    $('angles').replaceChildren();
    if (entry.details) {
        for (const angle of ['正面', ...Object.keys(entry.details), '鸟瞰'])
            button($('angles'), angle, () => setCamera(false, angle));
    }
    for (const [key, name] of Object.entries(entry.cameras)) {
        const b = button($('capturelist'), name, () => {
            shot = key;
            setMode();
        });
        b.dataset.key = key;
    }
    for (const layer of Object.values(layers))
        for (const obj of layer.children)
            obj.visible =
                entry.ids.includes(obj.name) ||
                (obj.name === 'park' && entry.ids.includes('tower-west'));
    if (district) {
        showGroup();
        return;
    }
    drawMap($('map'), -2110, 447, 3100, true);
    setCamera();
    setMode();
}
function updateLine() {
    const percent = 100 * cut;
    $('line').style.left = percent + '%';
    $('line').setAttribute('aria-valuenow', Math.round(percent));
    $('left').hidden = percent < 17;
    $('right').hidden = percent > 83;
    $('oldImage').style.clipPath = 'inset(0 ' + (100 - percent) + '% 0 0)';
    draw();
}
function setMode() {
    document.body.classList.toggle('world', district);
    $('jump').hidden = $('pins').hidden = !district;
    if (mapPlane) mapPlane.visible = shadow.visible = !district;
    if (campus) campus.group.visible = district;
    pressed($('districtBtn'), district);
    const split = mode === 'split';
    for (const k of ['before', 'after', 'split']) pressed($(k), mode === k);
    pressed($('game'), game);
    pressed($('scene'), !game && !district);
    $('photo').style.display = game ? 'block' : 'none';
    $('gl').hidden = game;
    $('tools').hidden = game;
    $('orient').hidden = game;
    $('divider').style.display = split ? 'block' : 'none';
    $('capturelist').hidden = !game;
    $('angles').hidden = district || game || !tabs[current].details;
    $('building').hidden = district || game || tabs[current].ids.length === 1;
    for (const btn of $('capturelist').children) pressed(btn, btn.dataset.key === shot);
    if (game) {
        $('newImage').src = jpg('after' + shot);
        $('oldImage').src = jpg('before' + shot);
        $('oldImage').hidden = mode === 'after';
        $('newImage').hidden = mode === 'before';
    }
    updateLine();
    if (mode === 'before') $('oldImage').style.clipPath = 'none';
    const note = game
        ? 'UE 5.9 实机 · 同一机位'
        : matchMedia('(pointer:coarse)').matches
          ? '单指旋转 · 双指缩放'
          : '拖动旋转 · 滚轮缩放 · 右键平移';
    msg('hint', district ? '拖动旋转 · 滚轮缩放 · 点击地名定位' : note + (split ? ' · 拖动分隔线' : ''));
}
function slide(v) {
    cut = Math.min(0.98, Math.max(0.02, v));
    updateLine();
}
function mapEvidence() {
    const fit = meta.fit;
    const { ctx, X, Z, dot } = drawMap($('fit'), -2021, 179, 495, true, true);
    ctx.font = '14px "Microsoft YaHei",sans-serif';
    ctx.lineCap = 'round';
    for (const p of fit.controls) {
        const [x, z] = p.xz;
        const [[a, b], [c, d], [e, f]] = fit.transform;
        const [u, v] = [p.pixel[0] - e, p.pixel[1] - f];
        const xp = fit.origin[0] + (u * d - v * c) / (a * d - b * c);
        const zp = fit.origin[1] + (v * a - u * b) / (a * d - b * c);
        ctx.strokeStyle = '#b66735';
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.moveTo(X(x), Z(z));
        ctx.lineTo(X(xp), Z(zp));
        ctx.stroke();
        dot(xp, zp, 4.5, '#c66935');
        dot(x, z, 5.5, 'white');
        dot(x, z, 4, '#00645e');
    }
    for (const [label, x, z] of [
        ['长望塔', -2130, 137],
        ['启明楼', -2132, 94],
        ['长望楼', -2065, 184],
        ['基嘉楼', -1990, 207],
        ['明德楼', -1937, 199],
        ['尚贤楼', -1926, 258],
        ['老水塔', -2186, 101],
        ['德克士', -1864, 204],
    ]) {
        ctx.lineWidth = 4;
        ctx.strokeStyle = '#fbfffbe8';
        ctx.strokeText(label, X(x), Z(z));
        ctx.fillStyle = '#214745';
        ctx.fillText(label, X(x), Z(z));
    }
    dot(...fit.tower_xz, 5, '#c66935');
    dot(...meta.sites['tower-west'].anchor, 6, '#00645e');
    msg(
        'summary',
        '在校方斜视图上手工读取 15 个参照点，用二维仿射变换与游戏地面坐标对齐。拟合均方根偏差 ' +
            fit.rms_m.toFixed(1) +
            ' 米，逐点留出复算约 ' +
            fit.loo_rms_m.toFixed(1) +
            ' 米。该结果只描述中苑这组点的平面差异，无法确定楼高或全校测绘精度。'
    );
    msg(
        'caption',
        '绿点为游戏位置，橙点为三维图换算位置。老水塔未参与拟合，塔心相对推算点南移约 3.3 米，给既有树木留出空间。建筑底图来自项目内的 OpenStreetMap 轮廓。'
    );
}
let paintRoof;
function setOpacity() {
    const value = $('mix').value;
    $('roofCanvas').style.opacity = value / 100;
    msg('blendValue', value + '%');
}
$('mix').oninput = setOpacity;
function flightPhoto(id) {
    const entry = tabs[current];
    const overlay = raw.overhead[id];
    const paired = id === 'district45' || id === 'pair48';
    const show = Boolean(overlay && renderer);
    $('viewImg').src = jpg(id);
    $('blendControls').hidden = !show && !paired;
    $('mix').parentElement.hidden =
        $('blendValue').hidden =
        $('roofCanvas').hidden =
        $('fitDetail').hidden =
            !show;
    $('switchAir').hidden = !paired;
    $('switchAir').textContent = id === 'district45' ? '换斜视航拍' : '看双楼俯拍';
    $('switchAir').onclick = () => flightPhoto(id === 'district45' ? 'pair48' : 'district45');
    if (show) {
        paintRoof ||= roofPreview($('roofCanvas'), layers.after);
        paintRoof(overlay);
        $('mix').value = 50;
        setOpacity();
        const extra = overlay.floor
            ? ' 另核对彩色地面四角，偏差约 ' + overlay.floor.rms.toFixed(1) + ' 米。'
            : '';
        msg(
            'fitDetail',
            '以 ' +
                overlay.fit.observations.length +
                ' 个屋面角点对齐，只做平移、旋转和等比缩放。另取 ' +
                overlay.check.observations.length +
                ' 个点，图上均方根偏差折合约 ' +
                overlay.check.rms.toFixed(1) +
                ' 米。' +
                extra +
                ' 航拍有透视偏移，不能据此确定真实尺寸。'
        );
    }
    const num = paired ? (id === 'district45' ? 45 : 48) : entry.air + 1;
    const ref = paired ? tabs.find((t) => t.pic === id).ref : entry.ref;
    msg('caption', '项目航拍 ' + num + (entry.pic ? ' · 局部。' : '。') + ref);
}
function openDetails(align) {
    $('evidence').hidden = !align;
    $('planePair').hidden = $('blendControls').hidden = $('fitDetail').hidden = align;
    const entry = tabs[current];
    msg('modalTitle', align ? '中苑 · 配准依据' : entry.title + ' · 航拍参照');
    if (align) mapEvidence();
    else {
        const id = entry.pic || 'air' + entry.air;
        flightPhoto(id === 'pair48' ? 'district45' : id);
    }
    $('dialog').showModal();
}
$('line').onpointerdown = (e) => {
    e.preventDefault();
    $('line').setPointerCapture(e.pointerId);
};
$('line').onpointermove = (e) => {
    if (!$('line').hasPointerCapture(e.pointerId)) return;
    const box = stage.getBoundingClientRect();
    slide((e.clientX - box.left) / box.width);
};
$('line').onkeydown = (e) => {
    if (e.key === 'ArrowLeft' || e.key === 'ArrowRight') {
        e.preventDefault();
        slide(cut + (e.key === 'ArrowLeft' ? -0.04 : 0.04));
    }
};
$('top').onclick = () => setCamera(true);
$('home').onclick = () => setCamera();
$('scene').onclick = () => closeCampus(false);
$('game').onclick = () => closeCampus(true);
$('districtBtn').onclick = openCampus;
$('building').onchange = () => {
    focus = $('building').value;
    setCamera();
};
for (const id of ['before', 'split', 'after'])
    $(id).onclick = () => {
        mode = id;
        setMode();
    };
$('method').onclick = () => openDetails(true);
$('ref').onclick = () => openDetails(false);
$('dialog').querySelector('.close').onclick = () => $('dialog').close();
$('dialog').onclick = (e) => {
    if (e.target === $('dialog')) $('dialog').close();
};

// Campus mode is read-only. Lazy decompression leaves the inspection tool
// usable on machines that do not have room for a full district in GPU memory.
const districtViews = {
    全校: [-2112, 0, 399, 0, 1710, 919],
    西苑: [-2820, 12, 350, -69, 627, 480],
    中苑: [-2148, 12, 222, 11, 405, 357],
    东苑: [-1457, 15, 165, 80, 525, 426],
    明德楼: [-1912, 11, 192, 70, 72, 111],
    尚贤楼: [-1911, 10, 249, 72, 83, 125],
    长望楼: [-2039.49, 10, 178.24, 49, 9, -8.45],
    长望塔: [-2106.5211, 22, 122.1347, 61, 35, 35],
    水塔公园: [-2132, 11, 128, -82, 80, 111],
    德克士: [-1869, 4, 202, 28, 18, 28],
};
// These viewpoints show adjacent buildings together in the streamed game scene.
// They are camera bookmarks only. Navigation and collisions live in the game.
const streetViews = [
    ['西苑南门', '从南门向西北看。接下来的机位在揽江楼东门对面。', [-2750, 5, 938, 18, 1, 30]],
    ['东门对面', '从东边看向揽江楼，沿街两排行道树之间是通往东门的路。', [-2854, 9, 903, 63, 8, -31]],
    [
        '揽江楼东门',
        '顺着金色楼名向右，经过蓝色幕墙就到北侧广场。',
        [-2867.3, 9, 894.3, 17.65, -7.25, -9.26],
    ],
    ['楼间广场', '在阅江楼与揽江楼之间看台阶、条纹地面和两排树池。', [-2909, 4, 844, 26, 1.5, -13]],
    [
        '阅江楼柱廊',
        '东门是两层高的柱廊。穿过敞开的门洞，可以看到内院和对面的连廊。',
        [-2937, 9, 771, 22.26, -7.25, 5.04],
    ],
    [
        '滨江楼与双楼',
        '从西苑东侧回看三座楼。白色连桥接起滨江楼的两翼，更远处是阅江楼和揽江楼。',
        [-2907, 10, 836, 191, 158, 82],
    ],
    [
        '大活西门',
        '树下是黄色格栅、白色楼名和偏右的玻璃门。教职工活动中心在北边。',
        [-1844, 5.7, 350, -16.8, -3.95, 2.41],
    ],
    [
        '风云剧场台阶',
        '从东侧斑马线看大礼堂。白色折板下面是宽台阶，右手边为粉色副厅。',
        [-2003.6, 6, 394, 23.2, -4.25, -4.1],
    ],
].map(([name, note, view], i) => ({
    name,
    note,
    view,
    street: true,
    plan: i < 6 ? [-2850, 8, 861, 0, 445, 0] : [-1919, 6, 365, 0, 319, 0],
}));
function chooseStreet(index) {
    if (index >= 0 && index < streetViews.length) land(streetViews[index]);
    else showGroup();
}
function setupPlaces() {
    streetViews.forEach(({ name }, i) =>
        $('streetView').add(new Option(String(i + 1).padStart(2, '0') + '  ' + name, i))
    );
    $('prevStreet').onclick = () => chooseStreet($('streetView').selectedIndex - 2);
    $('nextStreet').onclick = () => chooseStreet($('streetView').selectedIndex);
    $('streetView').onchange = () => chooseStreet($('streetView').selectedIndex - 1);
    for (const [n, x, z] of raw.places)
        places.set(n, { name: n, view: [x, 5, z, 56, 70, 91], height: 7 });
    for (const [p, h, id, name] of meta.plan.blocks) {
        if (!name) continue;
        const box = new T.Box2().setFromPoints(p.map((a) => new T.Vector2(...a)));
        const mid = box.getCenter(new T.Vector2()),
            r = Math.max(74, box.getSize(new T.Vector2()).length() * 1.25, h * 1.9);
        places.set(name, {
            name,
            view: [mid.x, h * 0.42, mid.y, 0.34 * r, 0.78 * r, 0.95 * r],
            height: h + 3,
        });
    }
    for (const [name, view] of Object.entries(districtViews)) {
        places.set(name, { name, view, height: places.get(name)?.height || 7 });
    }
    places.get('长望塔').height = 46.6;
    places.get('老水塔').height = 21.5;
    const top = [
        '大学生活动中心',
        '风云剧场',
        '阅江楼',
        '揽江楼',
        '老水塔',
        '长望塔',
        '明德楼',
        '尚贤楼',
        '德克士',
        '基嘉楼',
        '长望楼',
        '启明楼',
        '图书馆',
        '东苑体育馆',
        '南气园',
        '东苑大门',
        '西苑操场',
        '藕舫园',
        '中苑老校门',
    ];
    const extra = [...places.keys()].filter(
        (n) => !top.includes(n) && !['全校', '中苑', '西苑', '东苑', '水塔公园'].includes(n)
    );
    for (const name of [...top, ...extra]) {
        const p = places.get(name);
        if (!p) continue;
        const pin = button($('pins'), name, () => land(p));
        pin.hidden = true;
        markers.push({ ...p, pin, position: new T.Vector3(p.view[0], p.height, p.view[2]) });
    }
    for (const name of [...places.keys()].sort((a, b) => a.localeCompare(b, 'zh-CN'))) {
        const opt = document.createElement('option');
        opt.value = name;
        $('points').append(opt);
    }
    for (const name of [
        '全校',
        '西苑',
        '中苑',
        '东苑',
        '大学生活动中心',
        '风云剧场',
        '阅江楼',
        '揽江楼',
        '明德楼',
        '德克士',
        '长望楼',
        '水塔公园',
    ]) {
        button($('links'), name, () => land(places.get(name)));
    }
    $('jumpForm').onsubmit = (e) => {
        e.preventDefault();
        const q = $('find').value.trim().replaceAll(' ', '');
        const alias = { 大活: '大学生活动中心', 大礼堂: '风云剧场', 阅江: '阅江楼', 揽江: '揽江楼' };
        const entry = places.get(alias[q] || q) || [...places.values()].find((p) => p.name.includes(q));
        if (!entry || !q) {
            msg('searchNote', '没有找到该地点，可输入“图书馆”或“硕园”。');
            return;
        }
        land(entry);
    };
    $('showNames').onchange = draw;
    $('map').onclick = (e) => {
        if (!district) return;
        const rect = $('map').getBoundingClientRect();
        const x = -2110 + 3100 * ((e.clientX - rect.left) / rect.width - 0.5);
        const z = 447 + ((3100 * 300) / 720) * ((e.clientY - rect.top) / rect.height - 0.5);
        const near = markers
            .map((m) => [Math.hypot(m.view[0] - x, m.view[2] - z), m])
            .sort((a, b) => a[0] - b[0])[0];
        if (near[0] < 38) land(near[1]);
        else land({ name: '自选位置', view: [x, 4, z, 0, 240, 145] });
    };
}
function drawLabels(width, height) {
    const eye = camera.position;
    const nearLimit = controls.getDistance() * 1.9;
    const enabled = $('showNames').checked;
    const occupied = [];
    const pt = new T.Vector3();
    for (const { name, position, pin } of markers) {
        const active = landmark.name === name;
        pin.hidden = true;
        if (
            !enabled ||
            (landmark.street &&
                eye.y < 12 &&
                Math.hypot(landmark.view[0] - position.x, landmark.view[2] - position.z) < 45) ||
            (!active &&
                ((eye.y > 460 && name.startsWith('文园')) || position.distanceTo(eye) > nearLimit))
        )
            continue;
        pt.copy(position).project(camera);
        if (Math.abs(pt.z) > 1 || Math.abs(pt.x) > 0.96 || Math.abs(pt.y) > 0.96) continue;
        const x = ((pt.x + 1) * width) / 2,
            y = ((1 - pt.y) * height) / 2 - 10;
        const half = name.length * 6 + 13;
        if (
            y < 52 ||
            y > height - 55 ||
            x < half + 7 ||
            x > width - half - 7 ||
            (y < 108 && (x < 315 || x > width - 143))
        )
            continue;
        if (
            !active &&
            occupied.some(([a, b, r]) => Math.abs(a - x) < r + half + 9 && Math.abs(b - y) < 48)
        )
            continue;
        if (!active && occupied.length >= Math.max(6, Math.floor((width * height) / 35500))) continue;
        occupied.push([x, y, half]);
        pin.classList.toggle('main', active);
        pin.style.left = x + 'px';
        pin.style.top = y + 'px';
        pin.hidden = false;
    }
}
async function openCampus() {
    if (district) {
        land(places.get('全校'));
        return;
    }
    if (!campus) {
        $('loading').hidden = false;
        msg('loading', '正在展开游戏地形与建筑…');
        try {
            const store = JSON.parse($('district').textContent);
            const files = Object.keys(store).filter((k) => k !== 'terrain' && k !== 'boards');
            const maps = { ...sharedMaps };
            const loader = new T.TextureLoader();
            const data = await Promise.all([unpack('terrain', store), unpack('boards', store)]);
            await Promise.all(
                files.map(async (key) => {
                    const tex = await loader.loadAsync(store[key]);
                    tex.wrapS = tex.wrapT = T.RepeatWrapping;
                    tex.colorSpace = T.SRGBColorSpace;
                    tex.anisotropy = Math.min(renderer.capabilities.getMaxAnisotropy(), 4);
                    maps[key] = tex;
                })
            );
            campus = worldScene(data, maps);
            scene.add(campus.group);
            $('district').remove();
        } catch (err) {
            console.error(err);
            $('loading').hidden = true;
            $('districtBtn').disabled = true;
            msg('hint', '全景加载失败，模型与实机对比仍可使用。');
            return;
        }
        $('loading').hidden = true;
    }
    district = true;
    game = false;
    showGroup();
}
function land(place, group = false) {
    landmark = place;
    const streetIndex = streetViews.indexOf(place);
    $('streetView').selectedIndex = streetIndex + 1;
    $('prevStreet').disabled = streetIndex <= 0;
    $('nextStreet').disabled = streetIndex === streetViews.length - 1;
    for (const [j, b] of [...$('sites').children].entries()) pressed(b, group && j === current);
    for (const b of $('links').children) pressed(b, b.textContent === place.name);
    msg(
        'place',
        place.street ? '沿街看楼 · ' + (streetIndex < 6 ? '西苑' : '中苑') : '游戏地图 · 校园全景'
    );
    msg('seq', place.street ? streetIndex + 1 + ' / ' + streetViews.length : '3D');
    msg('name', place.name);
    const notes = {
        大学生活动中心: '西面是黄色格栅和玻璃门厅，屋顶南侧有一块彩色内院。可从下方切换到西门看入口。',
        风云剧场: '大礼堂面向东侧道路。旋转视角，沿着白色折板下方的台阶找“风云剧场”立体字。',
        阅江楼: '天井内有红色曲线铺装。往南穿过两楼之间的广场就是揽江楼。',
        揽江楼: '深色屋面的双天井楼体。北侧接阅江楼，东门沿街，旁边还可以看到滨江楼。',
        德克士: '小屋在明德楼东侧、尚贤楼东北侧。点击下方“明德楼”，可以把这三处放在同一画面里看。',
        明德楼: '明德楼东侧的小红顶是德克士。点右上角的俯视图标，可按上北下南核对它与尚贤楼的关系。',
        长望楼: '从藕舫园方向向西看，入口两翼之间是半透明拱形雨棚。放大可查看双侧楼梯和信息中心门牌。',
        水塔公园: '红砖老水塔在长望塔西偏北。蓝色步道通向东南侧路口，浅色支路接到长望塔台阶。',
    };
    msg(
        'desc',
        place.note ||
            notes[place.name] ||
            '当前为更新后的游戏场景。点选下方地图或查找地点，可在东、中、西苑之间移动。'
    );
    msg('searchNote', '');
    $('find').value = '';
    $('mini').firstElementChild.textContent = '点击地图跳转';
    setMode();
    setCamera();
}
function showGroup() {
    const t = tabs[current];
    const [x, y, z, dx, dy, dz] = t.overview || t.view;
    land({ name: t.title, view: [x, y, z, dx * 1.18, Math.max(76, dy * 1.53), dz * 1.18] }, true);
}
function closeCampus(shots) {
    game = shots;
    if (!district) {
        setMode();
        return;
    }
    district = false;
    $('mini').firstElementChild.textContent = '校园位置示意';
    select(current);
}

init().catch((err) => {
    console.error(err);
    msg('loading', '载入失败，请使用支持 WebGL 2 和 gzip 的新版 Edge 或 Chrome。');
});
