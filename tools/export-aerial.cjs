// Prepare copies for the optional full-resolution aerial archive. Only read
// the 49 inputs of the campus survey, never enumerate a user's Pictures folder.
// Image data is copied verbatim without re-encoding. No EXIF/XMP/IPTC, DJI,
// MPF auxiliary images, filenames, comments, GPS or timestamps in the copies.
'use strict';
const fs = require('node:fs'),
  path = require('node:path'),
  crypto = require('node:crypto'),
  assert = require('node:assert/strict');
const root = path.join(__dirname, '..');
const target = path.join(root, '.work', 'aerial-export');
const sources = JSON.parse(fs.readFileSync(path.join(root, '.work', 'photos.json'), 'utf8'));
assert.equal(sources.length, 49);
const sha = (buf) => crypto.createHash('sha256').update(buf).digest('hex');
function jpeg(data) {
  const parts = [data.subarray(0, 2)];
  let pos = 2,
    scan = false;
  for (;;) {
    assert.equal(data[pos], 0xff);
    const tag = data[pos + 1];
    if (tag === 0xd9) {
      assert(scan);
      parts.push(data.subarray(pos, pos + 2));
      break;
    }
    const end = pos + 2 + data.readUInt16BE(pos + 2);
    assert(end <= data.length && end > pos + 3);
    // Keep the encoding tables, frame and colour-management segments.
    const colour =
      (tag === 0xe2 && data.toString('ascii', pos + 4, pos + 15) === 'ICC_PROFILE') ||
      (tag === 0xee && data.toString('ascii', pos + 4, pos + 9) === 'Adobe');
    if (tag < 0xe0 || colour) parts.push(data.subarray(pos, end));
    pos = end;
    if (tag === 0xda) {
      scan = true;
      let n = pos;
      do {
        n = data.indexOf(0xff, n);
        assert(n >= pos && n + 1 < data.length);
        const b = data[n + 1];
        if (b === 0 || (b >= 0xd0 && b <= 0xd7)) n += 2;
        else if (b === 0xff) n++;
        else break;
      } while (true);
      parts.push(data.subarray(pos, n));
      pos = n;
    }
  }
  return Buffer.concat(parts);
}
function png(data) {
  const parts = [data.subarray(0, 8)];
  let pos = 8;
  for (;;) {
    const tag = data.toString('ascii', pos + 4, pos + 8),
      end = pos + 12 + data.readUInt32BE(pos);
    assert(end <= data.length);
    if (['IHDR', 'PLTE', 'iCCP', 'sRGB', 'gAMA', 'cHRM', 'IDAT', 'tRNS', 'IEND'].includes(tag))
      parts.push(data.subarray(pos, end));
    pos = end;
    if (tag === 'IEND') break;
  }
  return Buffer.concat(parts);
}
fs.mkdirSync(target, { recursive: true });
const entries = sources.map(({ id, path: source, size, isNear }, i) => {
  assert.equal(i, id);
  assert(isNear);
  const orig = fs.readFileSync(source);
  const isJpeg = orig.readUInt16BE(0) === 0xffd8;
  if (!isJpeg) assert.equal(orig.readUInt32BE(0), 0x89504e47);
  const data = isJpeg ? jpeg(orig) : png(orig);
  for (const magic of [
    'Exif\0',
    'http://ns.adobe.com/',
    'drone-dji:',
    'DJI-DEBUG',
    '<x:xmpmeta',
    'GPSLatitude',
    'GPSLongitude',
    'CameraSerialNumber',
  ])
    assert(!data.includes(magic), magic);
  const name = 'NUIST-' + String(i + 1).padStart(2, '0') + (isJpeg ? '.jpg' : '.png');
  const file = path.join(target, name);
  fs.writeFileSync(file, data);
  return { name, width: size[0], height: size[1], bytes: data.length, sha256: sha(data) };
});
fs.writeFileSync(
  path.join(target, 'SHA256SUMS.txt'),
  entries.map((e) => e.sha256 + '  ' + e.name + '\n').join('')
);
fs.writeFileSync(path.join(target, 'index.json'), JSON.stringify(entries, null, 2) + '\n');
console.log(
  'Survey images',
  entries.length,
  'bytes',
  entries.reduce((n, e) => n + e.bytes, 0)
);
