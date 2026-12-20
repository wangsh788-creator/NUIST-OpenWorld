// Build a self-contained HTML file. Data is local; viewing it does not need a server.
const fs = require('node:fs'),
  path = require('node:path'),
  zlib = require('node:zlib');
const root = path.resolve(__dirname, '../..');
const deps = path.resolve(root, '.work/tools/node_modules');
const esbuild = require(path.join(deps, 'esbuild'));
const read = (...p) => fs.readFileSync(path.join(...p));
const utf = (...p) => read(...p).toString('utf8');
const data = path.resolve(process.argv[2]);
const bundle = esbuild.buildSync({
  entryPoints: [path.join(__dirname, 'review.js')],
  bundle: true,
  write: false,
  minify: true,
  legalComments: 'none',
  nodePaths: [deps],
  format: 'iife',
  platform: 'browser',
  target: 'es2020',
}).outputFiles[0].text;
const meta = JSON.parse(utf(data, 'meta.json'));
const raw = {
  photoLinks: [
    'https://map.nuist.edu.cn/upload/photos/d41e9647d5fc4dc79f7fe9e2c1bbe390.jpg',
    'https://map.nuist.edu.cn/upload/photos/b66b69714c2a451abe23fbe2f6eb293f.jpg',
    'https://map.nuist.edu.cn/upload/photos/3a19e717f12842328c2b50a5a3c8373d.jpg',
    'https://map.nuist.edu.cn/upload/photos/6c593679c3364b6b9baa79e41ad0208f.jpg',
    'https://map.nuist.edu.cn/upload/photos/15c3202a64114c748ec95042b7b1009d.jpg',
    'https://map.nuist.edu.cn/upload/photos/d2bf9ad77b9f432bbe5064b1f7dd4378.jpg',
    'https://map.nuist.edu.cn/upload/photos/e754d66964e947ae826f5db8bc173d17.jpg',
    'https://map.nuist.edu.cn/upload/photos/eedae3890f4740338128e084ca418207.jpg',
    'https://map.nuist.edu.cn/upload/photos/46e4a72b74f645008651413f816904af.jpg',
    'https://map.nuist.edu.cn/upload/photos/624a7faf34804b83ae6c3d055e3c0126.jpg',
  ],
};
const zip = (id, buf) => {
  raw[id] = zlib.gzipSync(buf, { level: 7 }).toString('base64');
};
raw.overhead = JSON.parse(utf(__dirname, 'overhead.json'));
zip('meta', read(data, 'meta.json'));
for (const version of ['before', 'after']) {
  zip(version, read(data, version + '.bin'));
  const cam = path.join(data, version);
  for (const file of fs.readdirSync(cam).filter((f) => /^survey\w+-clean\.jpg$/.test(f))) {
    raw[version + file.slice(6, -10)] = read(cam, file).toString('base64');
  }
}
for (const key of meta.textures)
  raw[key] = read(root, 'Play', 'art', key + (key === 'signboard' ? '.png' : '.jpg')).toString('base64');
for (const id of [
  'view43',
  'view44',
  'detail43',
  'detail47',
  'union40',
  'theatre40',
  'pair48',
  'district45',
])
  raw[id] = read(data, id + '.jpg').toString('base64');
for (const k of [39])
  raw['air' + k] = read(root, 'Play', 'art', 'LocalPhotos', k + '.jpg').toString('base64');
const license = utf(root, 'docs', 'THREE-LICENSE.txt');
const terrain = read(root, 'Play/assets/terrain.bin.gz');
const expected = JSON.parse(utf(root, 'Play/assets/terrain.source.json')).packedSHA256;
if (require('node:crypto').createHash('sha256').update(terrain).digest('hex') !== expected)
  throw Error('Map hash');
const campus = {
  terrain: terrain.toString('base64'),
  boards: zlib.gzipSync(read(root, 'Play/assets/boards.bin')).toString('base64'),
};
for (const key of [
  'asphalt',
  'bark',
  'branch',
  'cement',
  'city',
  'grass',
  'meadow',
  'paving',
  'qinyuan',
  'slabs',
  'streetscape',
  'tarmac',
  'wenyuan',
  'plane',
]) {
  const png = key === 'branch' || key === 'plane';
  campus[key] =
    'data:image/' +
    (png ? 'png' : 'jpeg') +
    ';base64,' +
    read(root, 'Play/art/' + key + (png ? '.png' : '.jpg')).toString('base64');
}
const game = JSON.parse(utf(root, 'Play/assets/campus.json'));
raw.places = game.pois.map(([n, x, z]) => [n, x, z]);
raw.places.push(['老水塔', ...meta.sites['tower-west'].anchor]);
const html = utf(__dirname, 'preview.html').replace('<!--BUNDLE-->', () =>
  [
    '<!--',
    license,
    '-->',
    '<script type="application/json" id="district">',
    JSON.stringify(campus),
    '</script>',
    '<script type="application/json" id="data">',
    JSON.stringify(raw),
    '</script>',
    '<script>',
    bundle.replace(/<\/script/gi, '<\\/script'),
    '</script>',
  ].join('\n')
);
const target = path.join(root, 'artifacts/CampusLandmarks/南信大建筑对照.html');
fs.writeFileSync(target, html);
console.log(
  target,
  (Buffer.byteLength(html) / 1048576).toFixed(1) + ' MiB',
  Object.keys(raw).length,
  'resources'
);
