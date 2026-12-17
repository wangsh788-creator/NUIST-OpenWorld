"""Validate the JSON meshes, sampled entrance paths and relative tread heights.
Offline. Run from Models/Landmarks with python verify_sites.py.
Add --play to run the built C++ movement probe against routes.dat.
Add --detail to also render the four ground-reference landmarks locally.
Add --drive-gate to compile an isolated MSVC probe and pass through the old gate.
"""

from geometry import *
from shapely.geometry import Point, LineString
from shapely.ops import unary_union
from shapely import contains_xy


def verify_reference_meshes(objects):
    """Measure actual geometry in addition to collision polygons."""
    from weather import panels
    from old_gate import AZ, CENTER
    from collections import Counter

    panelset = list(panels())
    assert Counter(len(r) for _, r in panelset) == {5: 12, 6: 110}
    verts = Counter(tuple(round(k, 6) for k in v) for n, ring in panelset for v in ring)
    assert len(verts) == 240 and set(verts.values()) == {3}
    weather = objects["weather"][2]
    assert (
        sum(len(p["i"]) // 3 for p in weather["parts"] if p["name"] in ("RadomeShell", "RadomeLining"))
        == 720
    )
    gate = objects["old_gate"][2]
    assert tuple(gate["origin"]) == CENTER and not gate["replace"]
    # A gatehouse must never visually obstruct a route that is clear in physics.
    # Each triangle is conservatively projected onto the transverse X-Z section.
    aa = math.radians(AZ)
    spans = []
    for part in gate["parts"]:
        v = np.array(part["v"]).reshape(-1, 3)
        xx = v[:, 0] * cos(aa) + v[:, 1] * sin(aa)
        ids = np.array(part["i"]).reshape(-1, 3)
        spans.append(
            np.column_stack(
                (
                    xx[ids].min(axis=1),
                    xx[ids].max(axis=1),
                    v[:, 2][ids].min(axis=1),
                    v[:, 2][ids].max(axis=1),
                )
            )
        )
    a = np.vstack(spans)
    for x, r in ((0, 2.71), (-4.63, 0.96), (4.63, 0.96)):
        hit = (a[:, 0] < x + r) & (a[:, 1] > x - r) & (a[:, 3] > 0.135)
        clearance = a[hit, 2].min() - 0.09
        assert clearance > 5.60, (x, r, clearance)
        print(f"Old gate strip X={x:5.2f}: clear width {2 * r:.2f} m, headroom {clearance:.2f} m")
    for name, parts in [
        ("old_gate", {"BlackLacquer", "AgedGold"}),
        ("library", {"GoldLeaf", "Fluting"}),
        ("shangxian", {"GoldCharacters", "LampPost", "BronzeStatue"}),
        ("weather", {"EnamelLetter", "CobaltTube", "AmberDownlight"}),
    ]:
        available = {p["name"] for p in objects[name][2]["parts"]}
        assert parts.issubset(available), (name, parts - available)
    print("Roof check: 12 pentagons and 110 hexagons meeting at 240 sealed junctions")


def inspect_mesh(obj):
    vcount = 0
    tcount = 0
    for part in obj["parts"]:
        v = np.array(part["v"]).reshape((-1, 3))
        n = np.array(part["n"]).reshape((-1, 3))
        i = np.array(part["i"]).reshape((-1, 3))
        assert np.isfinite(v).all() and v.shape == n.shape
        assert np.max(np.abs(np.linalg.norm(n, axis=1) - 1.0)) < 0.00002
        assert i.min() >= 0 and i.max() < len(v)
        p = v[i]
        a = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0])
        assert np.min((n[i[:, 0]] * a).sum(axis=1)) > 0, part["name"]
        assert part["group"] == "body" and part["paint"] in ["", "metal", "glass", "glow"]
        assert re.fullmatch("#[0-9a-fA-F]{6}", part["color"])
        tcount += len(i)
        vcount += len(v)
    return vcount, tcount


def main():
    total = 0
    vx = 0
    areas = 0
    stairs = 0
    rep = set()
    objects = {}
    for f in sorted(base.glob("*.json")):
        d = json.loads(f.read_text(encoding="utf8"))
        name = f.stem
        for ident in d["replace"]:
            assert ident not in rep, (name, ident)
            rep.add(ident)
        vcount, tcount = inspect_mesh(d)
        total += tcount
        vx += vcount
        if d["replace"]:
            assert (
                d.get("buildingBlockers")
                or d.get("overheads")
                or d.get("canopies")
                or d.get("blockers")
            ), name
        s = [(Polygon(p), h) for p, h in d.get("steps", [])]
        bs = [Polygon(p) for p in d.get("buildingBlockers", []) + d.get("blockers", [])]
        if name == "sports":
            bs += [Polygon(p) for p, top, bottom in d["overheads"] if top > 0.16 and bottom < 1.85]
        bs += [Point(x, y).buffer(r, quad_segs=24) for x, y, r in d.get("columns", [])]
        assert all(p.is_valid and p.area > 0.01 for p in bs + [p for p, h in s])
        assert all(h > 0 and math.isfinite(h) for p, h in s)
        areas += len(bs)
        stairs += len(s)
        coll = unary_union(bs)
        objects[name] = (coll, s, d)
        print(f"{name:14} {tcount:6,} tris, {len(bs):2d} obstacles, {len(s):3d} floor patches")
    print(
        f"TOTAL {len(objects)} meshes / {len(rep)} replaced footprints / {total:,} triangles / {vx:,} vertices / {areas} obstacles / {stairs} floor patches"
    )
    verify_reference_meshes(objects)

    def yifu_approach(d):
        return -13.49 + sin(0.177) * d, -14.88 - cos(0.177) * d

    tests = [
        ("yifu", 7.5, [yifu_approach(16), yifu_approach(10.18)], 0.37, 0.38),
        ("academy_nw", 7.5, [(-40, 0.51), (11, 0.51)], 1.5, 0.055),
        ("academy_ne", 7.5, [(-40, -0.54), (11, -0.54)], 1.5, 0.055),
        ("academy_se", 7.5, [(-40, 2.83), (11, 2.83)], 1.5, 0.055),
        ("east_gate", 77.023, [(14.68, -13), (14.68, 13)], 1.35, 0.055),
        ("east_gate", 77.023, [(-14.68, -13), (-14.68, 13)], 1.35, 0.055),
        ("old_gate", 7.47, [(0, -9.5), (0, 9.5)], 2.76, 0.055),
        ("old_gate", 7.47, [(-4.63, -9.5), (-4.63, 9.5)], 0.96, 0.055),
        ("old_gate", 7.47, [(4.63, -9.5), (4.63, 9.5)], 0.96, 0.055),
        ("weather", 7.956, [(0, -38), (0, -21.2)], 0.29, 0.61),
        ("library", 6.953, [(0, -54), (0, -18.85)], 1.09, 0.683),
        ("library", 6.953, [(0, 27), (0, 22.72)], 0.29, 0.681),
        ("office", 9.5, [(0, -29), (0, 25)], 1.07, 0.072),
        ("binjiang", 30, [(0.5, 38), (0.5, -30)], 1.33, 0.055),
        ("wende", 9.56, [(50, -1.02), (8.26, -1.02)], 1.025, 4.26),
        ("wende", 9.56, [(50, 65.67), (27.71, 65.67)], 0.29, 3.9),
        ("wende", 9.56, [(50, -67.73), (27.71, -67.73)], 0.29, 3.9),
        ("shangxian", 9.87, [(10, -16.5), (10, -10.72)], 0.29, 0.93),
        ("shangxian", 9.87, [(7.20, -65.00), (7.20, -20.51)], 1.34, 0.055),
        ("shangxian", 9.87, [(15.48, -65.00), (15.48, -20.51)], 1.34, 0.055),
        ("mingde", 8.9, [(-1.66, -32), (-1.66, -27.32)], 0.29, 0.51),
        ("technology", 29.87, [(37, 46), (24, 46), (24, -51), (37, -51)], 0.88, 4.069),
        ("technology", 29.87, [(37, 46), (18.86, 46), (18.86, 58.2)], 0.29, 8.319),
        ("technology", 29.87, [(37, -1.21), (24, -1.21)], 0.88, 4.069),
        ("technology", 29.87, [(-3.92, 84.67), (-3.92, 80.6)], 0.29, 0.52),
    ]
    scenarios = []
    for name, angle, path, required, expected in tests:
        coll, patches, d = objects[name]
        q = Model("test", d["origin"], angle)
        line = LineString([q.uv(*p) for p in path])
        n = int(line.length / 0.023) + 1
        points = np.array(
            [(s.x, s.y) for s in [line.interpolate(t) for t in np.linspace(0, line.length, n)]]
        )
        clearance = line.distance(coll)
        heights = np.full(n, 0.055)
        for pg, h in patches:
            wh = contains_xy(pg, points[:, 0], points[:, 1])
            heights[wh] = np.maximum(heights[wh], h)
        changes = np.abs(np.diff(heights))
        print(
            f"{name:14} length {line.length:6.2f}, clearance {clearance:.3f}, max step {changes.max():.4f}, highest {heights.max():.3f} (expect {expected:.3f})"
        )
        assert (
            clearance >= required and abs(heights.max() - expected) < 0.008 and changes.max() < 0.4
        ), (name, path)
        coords = " ".join(f"{x:.3f} {z:.3f}" for x, z in line.coords)
        scenarios.append(f"{name} {expected:.4f} {len(path)} {coords}")
    if "--detail" in sys.argv:
        detail_views()
    routes = base.parents[1] / "Unreal" / "Content" / "Campus" / "assets" / "routes.dat"
    if (
        "--play" in sys.argv
        and len(sys.argv) > sys.argv.index("--play") + 1
        and not sys.argv[sys.argv.index("--play") + 1].startswith("--")
    ):
        routes = Path(sys.argv[sys.argv.index("--play") + 1]).resolve()
    if "--drive-gate" in sys.argv:
        gate_probe(routes)
    if "--play" in sys.argv:
        import subprocess

        exe = base / "review" / "site_test.exe"
        if not exe.exists():
            raise SystemExit("Compile site_test.exe first with test-play.cmd")
        sys.stdout.flush()
        subprocess.run(
            [str(exe), str(routes)],
            input=str(stairs) + "\n" + "\n".join(scenarios) + "\n",
            text=True,
            check=True,
        )


def gate_probe(routes):
    """Drive the real simulation in both directions. Never writes routes or saves."""
    import subprocess, tempfile, shutil
    from old_gate import CENTER, AZ

    source = r"""
#include "BikeFleet.h"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace nl;
int main(int argc,char **argv) {
    if(argc!=5) return 2;
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)),{});
    City c;
    if(!f||!c.load(d.data(),d.size()))return 2;
    const V centre{std::stod(argv[2]),std::stod(argv[3])};
    const double h=std::stod(argv[4])*tau/360;
    const V east{std::cos(h),-std::sin(h)},north{-std::sin(h),-std::cos(h)};
    int count=0,fail=0,registered=0;
    for(int kind:{0,1,2}) for(int lane:{-1,0,1}) for(int dir:{-1,1})
    for(int fps:{30,60,144}) for(double rain:{0.,1.}) for(double pace:{3.9,8.7}) {
        Run r(c);BikeFleet bikes;bikes.init(r);
        // Sedan, unlicensed private scooter and campus rental respectively.
        r.driving=kind==0?0:kind==1?BikeFleet::own:4;
        if(!kind&&r.cars[0].type!=Type::Sedan)return 3;
        if(kind==2)bikes.scanned=r.driving;
        int approvals=0;
        const V axis=north*dir;
        const V start=centre+east*(lane*(kind?4.63:1.12))-axis*10.;
        auto& car=r.cars[r.driving];car.pose={start,c.ground(start).h,axis.yaw()};
        ++count;bool clear=false;
        for(int frame=0;frame<fps*19;frame++){
            Commands k;k.view=axis.yaw();k.throttle=car.speed<pace?1.:.09;
            bikes.before(r,k);r.tick(1./fps,k,rain);bikes.tick(r,1./fps);
            if(r.guardStop>=0){
                if(kind!=1||approvals||!c.guards[r.guardStop].internal()||
                   bikes.hasPermit(r.driving)||std::abs(car.speed)>.01||
                   !bikes.registerWalk(r,r.guardStop))break;
                ++approvals;++registered;
            }
            if(bikes.pushing(r)&&std::abs(car.speed)>1.851)break;
            const V dist=car.pose.p-start;
            if(r.impact>.001||std::abs(dist.dot(east))>.021||r.inWater)break;
            if(dist.dot(axis)>=20.){clear=approvals==(kind==1)&&r.escort<0;break;}
        }
        if(!clear){
            ++fail;
            if(fail<=4)std::cout<<"FAIL kind="<<kind<<" lane="<<lane<<" dir="<<dir
                <<" fps="<<fps<<" end="<<car.pose.p.x<<","<<car.pose.p.z<<"\n";
        }
    }
    std::cout<<"Former main gate: "<<count<<" sedan, private and shared passes, "<<registered<<" private registrations, "<<fail<<" failures\n";
    return fail?1:0;
}
"""
    review = (base / "review").resolve()
    review.mkdir(exist_ok=True)
    engine = base.parents[1] / "Unreal" / "Source" / "Ningliu"
    env = dict(os.environ)
    if not shutil.which("cl.exe"):
        # Use the same toolchain search order as test-play.cmd.
        if env.get("NINGLIU_VCVARS"):
            vc = Path(env["NINGLIU_VCVARS"]).resolve()
        else:
            vs = Path(env["ProgramFiles(x86)"]) / "Microsoft Visual Studio"
            vswhere = vs / "Installer/vswhere.exe"
            install = ""
            if vswhere.is_file():
                install = subprocess.check_output(
                    [
                        str(vswhere),
                        "-utf8",
                        "-latest",
                        "-products",
                        "*",
                        "-requires",
                        "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                        "-property",
                        "installationPath",
                    ],
                    encoding="utf-8-sig",
                    creationflags=subprocess.CREATE_NO_WINDOW,
                ).strip()
            vc = (
                Path(install) if install else vs / "18/BuildTools"
            ) / "VC/Auxiliary/Build/vcvars64.bat"
        if not vc.is_file():
            raise RuntimeError(
                "Set NINGLIU_VCVARS to vcvars64.bat or use an x64 developer command prompt."
            )
        # cmd /u preserves non-ASCII installation and checkout paths in SET output.
        data = subprocess.check_output(
            ["cmd.exe", "/d", "/u", "/c", "call", str(vc), ">nul", "&&", "set"],
            cwd=review,
            encoding="utf-16le",
            creationflags=subprocess.CREATE_NO_WINDOW,
        )
        for line in data.splitlines():
            if "=" not in line or line.startswith("="):
                continue
            k, v = line.split("=", 1)
            env[k.upper()] = v
    compiler = shutil.which("cl.exe", path=env["PATH"])
    if compiler is None:
        raise RuntimeError("MSVC x64 compiler not found")
    with tempfile.TemporaryDirectory(prefix="gate-check-", dir=review) as name:
        folder = Path(name).resolve()
        assert folder.parent == review
        env.update(TEMP=str(folder), TMP=str(folder))
        sourcepath = folder / "probe.cpp"
        sourcepath.write_text(source, encoding="utf8")
        cmd = [
            compiler,
            "/nologo",
            "/O2",
            "/EHsc",
            "/std:c++20",
            "/utf-8",
            "/W4",
            "/I" + str(engine),
            str(sourcepath),
            str(engine / "City.cpp"),
            str(engine / "Movement.cpp"),
            str(engine / "BikeFleet.cpp"),
            "/Fe:probe.exe",
        ]

        def runcheck(argv):
            proc = subprocess.run(
                argv,
                cwd=folder,
                env=env,
                creationflags=subprocess.CREATE_NO_WINDOW,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                encoding="mbcs",
                errors="replace",
            )
            print(proc.stdout.rstrip())
            proc.check_returncode()

        runcheck(cmd)
        runcheck([str(folder / "probe.exe"), str(routes), str(CENTER[0]), str(CENTER[1]), str(AZ)])


def detail_views():
    """Headless geometry checks. The previewer reads only the exported JSON."""
    import subprocess

    program = r"""
const fs=require('fs'), path=require('path');
const mods=path.resolve('../../.work/tools/node_modules');
const es=require(path.join(mods,'esbuild')), {chromium}=require(path.join(mods,'playwright-core'));
const views={
 old_gate:[7.47,
   [[0,-29,4.77],[0,0,4.18],41],
   [[-12,-18.7,1.72],[-1,-.6,4.3],43],
   [[.98,-13.72,1.7],[0,-.15,4.33],46]],
 weather:[7.956,
   [[0,-159,27],[0,0,32],39],
   [[-131,164,8],[0,0,50.6],17.1],
   [[-79,-86,52],[0,0,61.5],18.4]],
 library:[6.953,
   [[8,-155,30],[0,0,13],34],
   [[14.1,-32.36,2.1],[1.9,-22.3,17.4],44],
   [[0,-78,18],[0,-22.3,14.8],38.9]],
 shangxian:[9.87,
   [[4,-126,18],[0,-5,22.9],36],
   [[-32,-78,3.11],[4.61,-10,18.66],33],
   [[-9,-43,3.59],[9.95,-10.58,5.79],20],
   [[7.98,-58.72,1.61],[11.49,-51.57,2.28],41]]
};
(async()=>{
 const js=(await es.build({stdin:{contents:"import * as T from 'three';window.T=T;",resolveDir:mods},bundle:true,write:false,minify:true})).outputFiles[0].text;
 const b=await chromium.launch({channel:'msedge',headless:true,args:['--no-first-run','--disable-background-networking','--disable-sync']});
 try {
   const p=await b.newPage({viewport:{width:1560,height:940}});
   await p.route('**/*',r=>r.abort());
   await p.setContent('<style>body{margin:0}</style>');
   await p.addScriptTag({content:js});
   await p.evaluate(()=>{
     const T=window.T;
     const ren=new T.WebGLRenderer({antialias:true,preserveDrawingBuffer:true,powerPreference:"high-performance"});
     ren.setSize(1560,940); ren.shadowMap.enabled=true;ren.shadowMap.type=T.PCFSoftShadowMap;
     document.body.appendChild(ren.domElement);
     window.prepare=(mesh,yaw,night,span)=>{
       const sc=new T.Scene(), obj=new T.Group();
       obj.rotation.z=-yaw*Math.PI/180;sc.add(obj);
       sc.background=new T.Color(night?'#28364d':'#acd2e6');
       for(const part of mesh.parts){
         const g=new T.BufferGeometry();
         g.setAttribute('position',new T.Float32BufferAttribute(part.v,3));
         g.setAttribute('normal',new T.Float32BufferAttribute(part.n,3));g.setIndex(part.i);
         const m=new T.MeshStandardMaterial({color:part.color,roughness:part.paint==='glass'?.28:.76,metalness:part.paint==='metal'?.13:0});
         if(night&&part.paint==='glow'){m.emissive=new T.Color(part.color);m.emissiveIntensity=3.3;}
         const o=new T.Mesh(g,m);o.castShadow=o.receiveShadow=true;obj.add(o);
       }
       const plane=new T.Mesh(new T.PlaneGeometry(2000,2000),new T.MeshStandardMaterial({color:'#b4b7b4'}));
       plane.receiveShadow=true;plane.position.z=-.025;sc.add(plane);
       const sun=new T.DirectionalLight(night?0x5062ac:0xffefdd,night?.52:2.1);
       sun.position.set(-60,night?70:-70,113);sun.castShadow=true;sun.shadow.mapSize.set(2048,2048);
       Object.assign(sun.shadow.camera,{left:-span,right:span,top:span,bottom:-span,near:1,far:389});
       sun.shadow.bias=-.00006;sun.shadow.normalBias=.025;sc.add(sun);
       const hemi=new T.HemisphereLight(night?'#cde6ff':'#f9fdff',night?'#818ba0':'#c0c5ca',night?.73:1.72);
       hemi.position.set(0,0,1);sc.add(hemi);
       const rim=new T.DirectionalLight(night?0x9caff8:0xabc5ff,night?.45:1.1);
       rim.position.set(5,10,5);sc.add(rim);
       window.draw=([pos,aim,fov])=>{
         const cam=new T.PerspectiveCamera(fov,1560/940,.89,1000);
         cam.up.set(0,0,1);cam.position.set(...pos);cam.lookAt(...aim);ren.render(sc,cam);
       };
       window.free=()=>{sc.traverse(o=>{o.geometry?.dispose();o.material?.dispose()});sun.shadow.dispose();};
     };
   });
   fs.mkdirSync('review',{recursive:true});
   for(const [file,[yaw,...cams]] of Object.entries(views)){
     const mesh=JSON.parse(fs.readFileSync(file+'.json','utf8'));
     for(const dark of file==='weather'?[false,true]:[false]){
       await p.evaluate(([d,a,n,span])=>window.prepare(d,a,n,span),[mesh,yaw,dark,file==='old_gate'?21:84]);
       for(let j=0;j<cams.length;j++){
         await p.evaluate(v=>window.draw(v),cams[j]);
         const name=file+(dark?'-dusk':'')+j+'.jpg';
         await p.screenshot({path:path.resolve('review',name),quality:94,type:'jpeg'});
       }
       await p.evaluate(()=>window.free());
     }
     console.log(file,'render OK');
   }
 } finally {await b.close();}
})().catch(e=>{console.error(e);process.exitCode=1})
"""
    subprocess.run(["node.exe", "-"], input=program, text=True, cwd=base, check=True)


if __name__ == "__main__":
    main()
