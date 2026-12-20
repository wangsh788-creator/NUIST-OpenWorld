'use strict';
// --stage seals a Windows distribution for pack-native.ps1. The input must
// match the prepared project files. Never include run-specific files or saves.
const path = require('node:path'),
  fs = require('node:fs'),
  assert = require('node:assert/strict'),
  crypto = require('node:crypto');
const root = path.resolve(__dirname, '..');
process.chdir(root);
function files(folder) {
  const result = [];
  for (const d of fs.readdirSync(folder, { withFileTypes: true })) {
    if (d.name === 'Saved' || d.name === 'TemporarySaves') continue;
    const file = folder + '/' + d.name;
    assert(!d.isSymbolicLink(), 'Unexpected link ' + file);
    if (d.isDirectory()) result.push(...files(file));
    if (d.isFile()) result.push(file);
  }
  return result.sort();
}
const hashes = new Map();
function hash(name) {
  if (hashes.has(name)) return hashes.get(name);
  const fd = fs.openSync(name, 'r'),
    sha = crypto.createHash('sha256'),
    buf = Buffer.alloc(1024 * 1024);
  try {
    for (;;) {
      const len = fs.readSync(fd, buf, 0, buf.length, null);
      if (!len) break;
      sha.update(buf.subarray(0, len));
    }
  } finally {
    fs.closeSync(fd);
  }
  const value = sha.digest('hex');
  hashes.set(name, value);
  return value;
}
const choice = process.argv.find((a) => a.startsWith('--candidate='));
const base = 'artifacts/Windows',
  windows = choice ? path.relative(root, choice.slice(12)).replaceAll('\\', '/') : base;
assert(!choice || process.argv.includes('--stage'), 'Use --stage with --candidate.');
assert(
  /^artifacts\/(?:[a-zA-Z0-9_. -]+\/)*Windows$/.test(windows),
  'Use a Windows build under artifacts.'
);
for (let curr = windows; curr !== '.'; curr = path.dirname(curr))
  assert(!fs.lstatSync(curr).isSymbolicLink(), 'Unexpected link ' + curr);
const pack = windows + '/Ningliu/Content/Campus',
  src = 'Unreal/Content/Campus';
const campus = files(src).map((f) => f.slice(src.length + 1));
assert.deepEqual(
  files(pack).map((f) => f.slice(pack.length + 1)),
  campus,
  'packaged asset names changed'
);
assert.equal(campus.length, 131);
assert(campus.includes('art/landmark.jpg'), 'Missing campus landmark texture');
const nonCampus = fs.readFileSync('tools/win64-files.txt', 'utf8').trim().split(/\r?\n/);
assert.equal(nonCampus.length, 44);
const dist = files(windows);
const keys = [...nonCampus, ...campus.map((f) => 'Ningliu/Content/Campus/' + f)]
  .map((f) => windows + '/' + f)
  .sort();
assert.deepEqual(dist, keys, 'Review unexpected distribution entries before packaging');
let bytes = 0;
for (const key of campus) {
  const shipped = pack + '/' + key;
  const stat = fs.statSync(shipped);
  assert(stat.size > 20, 'tiny file ' + shipped);
  bytes += stat.size;
  assert.equal(hash('Play/' + key), hash(shipped), key + ' differs from source');
  assert.equal(hash(src + '/' + key), hash(shipped), key + ' in Windows build differs');
  if (key.startsWith('art/LocalPhotos/')) {
    const jpg = fs.readFileSync(shipped);
    assert.equal(jpg.readUInt16BE(0), 0xffd8);
    assert(
      !jpg.includes(Buffer.from('Exif\0\0')) &&
        !jpg.includes(Buffer.from('http://ns.adobe.com/xap/1.0/')),
      key + ' metadata present'
    );
  }
}
assert.equal(campus.filter((k) => k.startsWith('art/LocalPhotos/')).length, 49);
assert.equal(campus.filter((k) => k.endsWith('.wav')).length, 34);
console.log(
  'Asset parity OK',
  campus.length,
  bytes,
  'bytes staged in Windows. No EXIF or XMP markers on 49 album copies.'
);
const exes = [windows + '/Ningliu.exe', windows + '/Ningliu/Binaries/Win64/Ningliu.exe'];
for (const file of exes) {
  const fd = fs.openSync(file, 'r'),
    head = Buffer.alloc(1024);
  try {
    fs.readSync(fd, head, 0, head.length, 0);
  } finally {
    fs.closeSync(fd);
  }
  assert.equal(head.toString('ascii', 0, 2), 'MZ');
  assert.equal(head.readUInt32LE(head.readUInt32LE(60)), 0x4550, file);
}
assert(fs.existsSync(windows + '/Ningliu/Content/Paks/Ningliu-Windows.pak'));
assert(fs.existsSync(windows + '/Ningliu/Content/Paks/Ningliu-Windows.utoc'));
assert(fs.statSync(windows + '/Ningliu/Content/Paks/Ningliu-Windows.ucas').size > 1e8);
for (const name of ['Assets.txt', 'THREE-LICENSE.txt'])
  assert.equal(hash('docs/' + name), hash(windows + '/' + name));
assert.equal(hash('docs/Native.txt'), hash(windows + '/README.txt'));
assert(fs.statSync(windows + '/NOTICES.txt').size > 50);
console.log('Windows launcher, executable, IoStore, notices OK');
if (process.argv.includes('--stage')) {
  assert(!process.argv.includes('--record'), 'Record only after unpacking the new release.');
  fs.mkdirSync('.work', { recursive: true });
  fs.writeFileSync(
    '.work/Windows.stage.sha256',
    dist.map((name) => hash(name) + '  ' + base + name.slice(windows.length)).join('\n') + '\n'
  );
  console.log('Staged', dist.length, 'files. Original release manifest unchanged.');
}
module.exports = { files, hash, windows, root };
