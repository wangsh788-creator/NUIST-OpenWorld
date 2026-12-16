'use strict';
// The offscreen game is intentionally silent. Assemble its own PCM clips locally
// at the exact input cues in CampusFilm.cpp. No system loopback or microphone.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const base=path.resolve(__dirname,'..'),dir=path.join(base,'.work');
const rate=24000,seconds=150,total=seconds*rate;
const left=new Float32Array(total),right=new Float32Array(total),clips=new Map();
function source(key){
  if(clips.has(key))return clips.get(key);
  const bytes=fs.readFileSync(path.join(base,'Play/sound',key+'.wav'));
  assert.equal(bytes.subarray(36,40).toString(),'data');
  assert.deepEqual([bytes.readUInt16LE(20),bytes.readUInt16LE(22),bytes.readUInt32LE(24),bytes.readUInt16LE(34)],[1,1,rate,16]);
  const samples=new Float32Array((bytes.length-44)/2);
  for(let i=0;i<samples.length;i++)samples[i]=bytes.readInt16LE(44+2*i)/32768;
  clips.set(key,samples);return samples;
}
const bound=x=>Math.min(1,Math.max(x,0));
const smooth=x=>bound(x)**2*(3-2*bound(x));
function play(key,at,gain,duration=null,fadeIn=.004,fadeOut=.024,pan=0,pitch=1){
  const wav=source(key),len=duration??wav.length/rate/pitch;
  const start=Math.round(rate*at),stop=Math.min(total,Math.round(rate*(at+len)));
  const a=Math.sqrt(1-pan),b=Math.sqrt(1+pan);
  let phase=0;
  for(let i=start;i<stop;i++){
    const t=(i-start)/rate,f=phase%1,k=Math.floor(phase)%wav.length;
    const sig=(1-f)*wav[k]+f*wav[(k+1)%wav.length];
    const v=sig*smooth(t/fadeIn)*smooth((len-t)/fadeOut)*(typeof gain==='number'?gain:gain(t));
    left[i]+=a*v;right[i]+=b*v;
    phase+=typeof pitch==='number'?pitch:pitch(t);
  }
}
play('music',0,t=>.75-.43*smooth((t-4.92)/.65)*(1-smooth((t-19)/1.1)),seconds,.12,2.12);
play('train',5.32,t=>.36-.23*smooth((t-8)/6.4),13.77,.56,1.84,-.13,t=>1.04-.36*smooth((t-5.55)/4.7));
play('next',5.61,.87);
play('arrive',12.32,.87);
play('door',16.26,.33,null,.01,.11,.17);
play('campus',18.28,t=>.18+.28*smooth((t-12.8)/.75),seconds-18.28,.56,2.02,.09);
for(let i=0;i<26;i++)play(i%2?'step':'step_alt',18.77+i*.25,.23,null,.004,.028,i%2?.13:-.13,.98+(i%5)*.012);
// Turnstile, then the walk through to the overpass.
play('message',25.5+77/30,.32,null,.004,.03,.16,1.32);
play('latch',25.5+77/30+.39,.28,null,.004,.03,.12,1.39);
for(let i=0;i<10;i++)play(i%2?'step':'step_alt',28.97+i*.25,.22,null,.004,.03,i%2?.13:-.13,1.01);
play('message',37.38,.32);play('message',40.11,.35);play('start',41.34,.35);
play('bike',41.42,.39,2.68,.15,.39,-.08,t=>.68+.166*t);
for(let i=0;i<7;i++)play('grass',44.12+i*.405,.27,null,.005,.06,i%2?.18:-.18,.98+i*.009);
for(let i=0;i<6;i++)play('grass',47.07+i*.428,.19,null,.004,.06,i%2?.15:-.15,1.13);
play('latch',49.5,.29);
for(let i=0;i<5;i++)play(i%2?'step':'step_alt',49.89+i*.52,.18,null,.008,.045,i%2?.18:-.18);
play('latch',54.1,.18);
play('message',52.5+76/30,.22,null,.004,.03,-.13,.93);
play('horn',58.1,.27,null,.004,.03,.1,1.23);
play('bike',58.14,.39,3.86,.19,.34,-.08,t=>.64+Math.min(.48,.198*t));
// All times refer to the fixed 30 Hz take. Use the actual shot noises
// on their contact frames. Vary stereo position as bodies move in frame.
play('latch',62+43/30,.21,null,.004,.018,-.14,1.51);
for(let i=0;i<9;i++)play(i%2?'step':'step_alt',63.57+i*.38,.2,null,.005,.024,i%2?.17:-.14,1.04);
play('latch',67+11/30,.36,null,.002,.03,-.26,.79);
play('grass',67+43/30,.47,null,.008,.03,-.09,1.7);
play('grass',70.08,.38,null,.005,.02,.39,.78);
play('latch',70.11,.31,null,.003,.04,.39,.77);
play('bike',70.96,.4,2.65,.11,.36,-.07,t=>.81+Math.min(.41,t*.271));
play('bike',73.48,.31,1.28,.22,.15,-.33,t=>1.26-.181*t);
play('timber',2241/30,.65,null,.002,.045,.32,.97);
play('latch',2241/30+.046,.29,null,.003,.025,.31,1.15);
play('bike',75.59,.21,.94,.16,.27,-.05,.71);
play('bus',76.46,.48,2.69,.25,.3,.08,t=>.72+.105*t);
play('bell',81.56,.31,null,.08,.48,-.32);
for(let i=0;i<15;i++)play(i%2?'step':'step_alt',90.63+i*.244,.24,null,.002,.024,i%2?.13:-.13,1.02+(i%5)*.021);
for(let i=4;i<13;i++)play(i%2?'step':'step_alt',90.714+i*.244,.064,null,.002,.024,i%2?-.32:.32,.95);
const under=t=>smooth((t-2.4)/1.8)*(1-smooth((t-7.48)/1.77));
const rev=t=>1.024+.024*Math.sin(t*1.31)+.107*smooth((t-6.)/3.);
play('car',94.44,t=>.394+.096*under(t),13.18,.26,.44,-.08,rev);
play('car',94.505,t=>.174*under(t),13.18,.17,.4,.42,rev);
play('car',94.606,t=>.093*under(t),13.18,.11,.42,-.58,rev);
for(let i=0;i<8;i++)play(i%2?'step':'step_alt',110.14+i*.369,.23,null,.002,.021,i%2?.16:-.16,.911+i*.016);
play('message',119+23/30,.14,null,.002,.03,-.07,1.21);
play('message',119+63/30,.14,null,.002,.03,-.07,1.21);
play('bounce',127.1,.37,null,.002,.047,.22,.91);
play('grass',128.18,.11,null,.018,.03,.09,1.1);
play('swish',(3810+73)/30,.70,null,.002,.083,.01,1.01);
play('bounce',3896/30,.53,null,.002,.051,.13,1.10);
play('swing',3945/30,.48,null,.002,.046,-.11,.97);
play('touch',3949/30,.48,null,.002,.036,.13,.97);
play('guard',3998/30,.51,null,.002,.026,.14,1.);
play('touch',4058/30,.31,null,.002,.032,-.16,.88);
play('stamp',136.4,.59,null,.001,.048,.1,.98);
play('splash',138,.31);
for(let i=0;i<5;i++)play('splash',138.37+i*.56,.21,null,.014,.074,i%2?-.26:.26,1.11+(i%3)*.066);
play('bike',140.94,.22,3.2,.2,.58,-.07,t=>.73+.071*t);
play('shutter',144+42/30,.56);
play('bell',147.25,.18,null,.044,.46,.3,.89);
let peak=0,rms=0;
for(let i=0;i<total;i++){
  peak=Math.max(peak,Math.abs(left[i]),Math.abs(right[i]));
  rms+=left[i]*left[i]+right[i]*right[i];
}
rms=Math.sqrt(rms/total/2);
const normalize=Math.min(.835/peak,.120/rms);
const out=Buffer.alloc(44+total*4);
out.write('RIFF');out.writeUInt32LE(out.length-8,4);out.write('WAVEfmt ',8);
out.writeUInt32LE(16,16);out.writeUInt16LE(1,20);out.writeUInt16LE(2,22);
out.writeUInt32LE(rate,24);out.writeUInt32LE(rate*4,28);out.writeUInt16LE(4,32);out.writeUInt16LE(16,34);
out.write('data',36);out.writeUInt32LE(total*4,40);
for(let i=0;i<total;i++){
  out.writeInt16LE(Math.round(left[i]*normalize*32767),44+i*4);
  out.writeInt16LE(Math.round(right[i]*normalize*32767),46+i*4);
}
fs.writeFileSync(path.join(dir,'reel.wav'),out);
const chapters=[
  [0,"准备报到"],
  [5.5,"S8 线 · 信息工程大学站"],
  [18.5,"从站台走向 2 号口"],
  [25.5,"交通卡与闸机"],
  [34,"扫码、换车与骑行"],
  [44,"九柱门、围栏与推车回校"],
  [52.5,"自由漫游 · 校门挑战"],
  [62,"取回自有车 · 等待时机与抛车"],
  [71,"右转压弯与碰撞回弹"],
  [76.5,"小公交与中苑街道"],
  [81,"从中苑老校门到中国气象谷"],
  [88,"文畅地下通道 · 人行楼梯"],
  [94.5,"文畅隧道 · S 形双向车道"],
  [107.5,"上课前 · 尚贤楼与文德楼"],
  [116,"南阶教室与投影课件"],
  [122,"体育馆 · 看台与主场"],
  [127,"运球与投篮"],
  [131.5,"自由对练与主线处分"],
  [138,"从水面到空中"],
  [144,"合影与雷达球下的夜色"]
];
let meta=';FFMETADATA1\ntitle=宁六路 219 号 · 校园实机演示\ncomment=本地 Windows 版定步长实机录制。声音按游戏素材混制。\n';
for(let j=0;j<chapters.length;j++){
 const [begin,title]=chapters[j],end=chapters[j+1]?.[0]??seconds;
 meta+='[CHAPTER]\nTIMEBASE=1/1000\nSTART='+Math.round(1000*begin)+'\nEND='+Math.round(1000*end)+'\ntitle='+title+'\n';
}
fs.writeFileSync(path.join(dir,'reel.ffmeta'),meta);
console.log('Audio master',seconds+'s',clips.size,'local sounds',chapters.length,'chapters',20*Math.log10(normalize*peak),'dBFS peak',20*Math.log10(normalize*rms),'RMS');
