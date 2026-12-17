'use strict';
// Transcode only named frames from isolated review runs. Neither game saves nor
// runtime photo directories are sources for the public gallery.
const fs = require('node:fs'),
  path = require('node:path'),
  cp = require('node:child_process'),
  assert = require('node:assert/strict');
process.chdir(path.resolve(__dirname, '..'));
const frames = {
  final:
    's8 cabin doors platform stairs lobby metromark-clean xie rack bikes scan empty low lost rental towmap pushside gate garage-clean flowers oldgate-clean shangwide-clean librarywide-clean tunnel qixwide-clean bus driver swimidle swimside-clean swimview-clean rain dusk north-clean student maproute phone photo sunset-clean',
  access:
    'turnwide turnauto card turntap turnopen turnleave turnentry turnwrong topup turneast fence fencedusk guard guardnine guardold guardback stopline lanes checkbike noleave findparking parkedbike challengemenu handoff checkpoint permit pushpass rush rushdone parkedshared',
  roam: 'slipwait slipready slipcaught slipgogirl throwroute throwcharge throwair-clean throwland leanright-clean leanrightfront-clean leanleftsharedgirl-clean leanrightfp takeoff fly nightfly',
  impacts:
    'impacttree0-clean impacttreegirlother2-clean impactwalktree1-clean impactwall0-clean impactblockslide0-clean impactpolecar1 impactwallbus1',
  architecture:
    'centraldrive-clean centralmarket-clean valleyold valleycross valley-clean valleyair valleyhall valleywalk-clean valleydusk gymwide-clean gymdoors gym7 gymroof-clean gyminside-clean gymbleachers-clean gymannex-clean gymnight',
  passages:
    'wcair-clean wcstairs-clean wcstep-clean wcwalk-clean wcexit wccurve-clean wcdrivechase wcportal-clean wcunder-clean wcclimb-clean wcshuttlechase-clean wcbikechase-clean',
  academy:
    'studyguide study0menu study0hallfp-clean study0lift study0stairsturnfp-clean study0highwindow-clean study0room study0seat study0board study0seatfpslide-clean study0roomnightdimslide study1room study2room study3roomslide-clean study4room-clean study5room-clean',
  activities:
    'basket0 basketgirl1-clean basket2-clean basket4-clean basketnight5 spar sparhit-clean sparguard spargirldodge sparwin holdwarn stopped teacherdesk teachernote policedesk policenote conduct',
};
const keys = Object.values(frames).flatMap((row) => row.split(' '));
const page = fs.readFileSync('Review/index.html', 'utf8');
const shown = JSON.parse(page.match(/const sets=(\[[\s\S]*?\]);/)[1]).flatMap(([, group]) =>
  group.map(([key]) => key)
);
assert.equal(keys.length, 152);
assert.equal(new Set(keys).size, keys.length);
assert.deepEqual([...shown].sort(), [...keys].sort(), 'Mismatch between the HTML and the capture list');
const tag = process.argv[2] || '';
const dest = 'Review/gallery';
function regular(p) {
  const st = fs.lstatSync(p);
  assert(!st.isSymbolicLink() && st.isFile() && st.size > 1000, p);
}
if (tag) {
  assert(
    /^[a-zA-Z0-9_-]{1,20}$/.test(tag),
    'Pass a numeric or short ASCII suffix, e.g. 8 for Native-final8.'
  );
  assert(!fs.existsSync(dest), 'Preserve the existing gallery first.');
  let ff = 'ffmpeg';
  if (cp.spawnSync(ff, ['-version'], { windowsHide: true }).status !== 0) {
    const folder = '.work/py/imageio_ffmpeg/binaries';
    if (fs.existsSync(folder))
      ff = path.join(
        folder,
        fs.readdirSync(folder).find((f) => /^ffmpeg.+\.exe$/.test(f)) || 'ffmpeg.exe'
      );
  }
  const cap = cp.spawnSync(ff, ['-hide_banner', '-encoders'], { encoding: 'utf8', windowsHide: true });
  assert(cap.status === 0 && / libwebp\s/.test(cap.stdout), 'FFmpeg with libwebp required');
  const inputs = [];
  for (const [dir, group] of Object.entries(frames)) {
    const where = 'Review/Native-' + dir + tag;
    assert(!fs.lstatSync(where).isSymbolicLink());
    for (const key of group.split(' ')) {
      const src = where + '/' + key + '.png';
      regular(src);
      const buf = fs.readFileSync(src);
      assert(buf.readUInt32BE(16) === 1600 && buf.readUInt32BE(20) === 900, src);
      inputs.push([src, key]);
    }
  }
  const temp = fs.mkdtempSync('Review/.gallery-');
  for (const [src, key] of inputs) {
    cp.execFileSync(
      ff,
      [
        '-nostdin',
        '-v',
        'error',
        '-i',
        src,
        '-map_metadata',
        '-1',
        '-frames:v',
        '1',
        '-c:v',
        'libwebp',
        '-quality',
        '89',
        '-compression_level',
        '5',
        temp + '/' + key + '.webp',
      ],
      { windowsHide: true }
    );
  }
  fs.renameSync(temp, dest);
}
assert(!fs.lstatSync(dest).isSymbolicLink());
assert.deepEqual(fs.readdirSync(dest).sort(), keys.map((k) => k + '.webp').sort());
let bytes = 0;
for (const key of keys) {
  const file = dest + '/' + key + '.webp';
  regular(file);
  const buf = fs.readFileSync(file);
  bytes += buf.length;
  assert.equal(buf.toString('ascii', 0, 4), 'RIFF');
  assert.equal(buf.readUInt32LE(4) + 8, buf.length);
  assert.equal(buf.toString('ascii', 8, 16), 'WEBPVP8 ');
  assert.equal(buf.readUInt16LE(26) & 16383, 1600);
  assert.equal(buf.readUInt16LE(28) & 16383, 900);
}
console.log(keys.length, '1600 x 900 images verified,', bytes, 'bytes');
