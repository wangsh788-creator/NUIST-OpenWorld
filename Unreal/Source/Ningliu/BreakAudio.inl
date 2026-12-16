// Mono PCM. Build the modal resonances and debris patterns once, off the
// mixer thread. A hit only interpolates the two velocity layers.
#include "BreakAudio.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace nl::breakaudio {
namespace {
constexpr double step=6.283185307179586/Rate;
struct Pair { PCM light,heavy; };
struct Synth {
    std::uint32_t rng;
    std::vector<double> body,detail;
    explicit Synth(int count,std::uint32_t seed):rng(seed),body(count),detail(count){}
    double pick(double lo,double hi){
        rng=rng*1664525u+1013904223u;
        return lo+(hi-lo)*double(rng>>8)*(1./16777216.);
    }
    // Damped inharmonic modes. The two-pole recurrence keeps the inner
    // loop free of trig calls even for a shower of bouncing fragments.
    void ring(double at,double hz,double gain,double decay,bool fine=false){
        auto& out=fine?detail:body;
        const double r=std::exp(-1./(decay*Rate)),a=2*r*std::cos(step*hz),b=r*r;
        double y=0.,last=-gain*std::sin(step*hz)/r;
        int i=int(at*Rate),end=std::min(int(out.size()),i+int(6*decay*Rate));
        for(;i<end;++i){
            out[i]+=y;
            const double v=a*y-b*last;
            last=y;y=v;
        }
    }
    void grit(double at,double lo,double hi,double gain,double decay,double attack=.0006){
        const double l=1.-std::exp(-step*lo),h=1.-std::exp(-step*hi);
        const double fall=std::exp(-1./(decay*Rate)),rise=std::exp(-1./(attack*Rate));
        double x=0.,z=0.,y=0.,edge=1.;
        int i=int(at*Rate),end=std::min(int(detail.size()),i+int(6*decay*Rate));
        for(;i<end;++i){
            x+=h*(pick(-1.,1.)-x);z+=h*(x-z);y+=l*(z-y);
            detail[i]+=gain*(1.-edge)*(z-y);
            gain*=fall;edge*=rise;
        }
    }
    void thud(double at,double hz,double gain){
        const double r=std::exp(-1./(.072*Rate)),relax=std::exp(-1./(.014*Rate));
        double phase=0.,bend=.43,amp=gain;
        for(int i=int(at*Rate);i<int(body.size())&&amp>.001;++i){
            body[i]+=amp*std::sin(phase);
            phase+=step*hz*(1.+bend);bend*=relax;amp*=r;
        }
        ring(at+.004,hz*1.67,gain*.56,.041);ring(at,hz*2.29,gain*.47,.021);
        grit(at,76,760,gain*2.1,.071);grit(at,140,2510,gain*2.1,.037);
    }
    void timber(){
        thud(0.,107.,.89);
        ring(.009,313.,.56,.04);ring(.013,715.,.37,.023);
        // Fibres tearing under load, then foliage sweeping down to the
        // ground. The second, lower impact matches the 0.8 s tree fall.
        for(int j=0;j<58;++j){
            const double u=pick(0.,1.),t=.01+.67*u*u,g=.44-.26*u;
            grit(t,330,5500,g*2.6,.007);ring(t,pick(225.,1690.),g*.65,.004,true);
        }
        grit(.126,61,450,1.32,.16,.02);grit(.28,130,1740,1.95,.35,.32);
        thud(.79,64.,.84);thud(.856,93.,.37);
        for(int j=0;j<89;++j){
            const double u=pick(0.,1.),t=.75+.93*u*u;
            grit(t,690,5640,.27*(1.-.78*u),.028,.005);
            if(j%6==0)ring(t,pick(223.,866.),.13*(1.-u),.01,true);
        }
    }
    void glass(){
        thud(0.,91.,.76);ring(.004,593.,.29,.059);
        grit(.008,890,9600,1.4,.066);
        for(int j=0;j<112;++j){
            // Initial sheet fracture, then separate fragments landing.
            const double u=pick(0.,1.),hz=pick(1580.,4880.);
            double t=j<31?.004+.129*u:.134+1.047*u*u;
            double gap=pick(.065,.219),g=pick(.05,.154)*(1.-.52*t);
            for(int k=0;k<(j<31?1:3);++k){
                ring(t,hz,g,.024,true);ring(t,hz*1.64,.53*g,.014,true);
                grit(t,1430,8090,g*2.7,.008);
                t+=gap;gap*=.57;g*=.48;
            }
        }
    }
    void masonry(){
        thud(0.,66.,1.);thud(.061,89.,.53);thud(.193,55.,.46);
        grit(.018,42,491,3.4,.28,.022);grit(.04,360,3250,.72,.14,.015);
        thud(.339,74.,.37);thud(.493,118.,.27);thud(.548,83.,.18);
        for(int j=0;j<38;++j){
            const double u=pick(0.,1.),hz=pick(107.,412.);
            double t=.103+1.18*u*u,g=pick(.19,.48)*(1.-.59*u),gap=pick(.074,.208);
            // Each stone has its own resonance and increasingly short
            // bounces. Grit continues as the smaller stones roll to rest.
            for(int k=0;k<6;++k){
                ring(t,hz,g,.011,true);ring(t,hz*2.37,g*.46,.007,true);
                grit(t,107,2070,2.6*g,.022);grit(t,980,3820,.78*g,.009);
                t+=gap;gap*=.63;g*=.66;
            }
        }
    }
    void metal(){
        thud(0.,94.,.94);ring(0.,285.,.22,.17);ring(.004,751.,.13,.22);
        ring(.009,294.,.12,.29);ring(.038,768.,.09,.16);
        ring(.007,1831.,.13,.14,true);grit(.002,1200,6270,.91,.038);
        for(int j=0;j<29;++j){
            const double t=pick(.043,1.18),g=(1.29-t)*.14;
            ring(t,pick(180.,402.),g,.036,true);ring(t,pick(830.,1450.),g*.58,.062,true);
            grit(t,440,5180,g*4.,.018);
        }
    }
    Pair finish(){
        const int n=int(body.size());
        double energy=0.;
        for(int i=0;i<n;++i){
            const double x=body[i]+detail[i];
            energy+=x*x;
        }
        const double gain=.103*std::sqrt(n/energy);
        auto master=[&](double mass,double texture){
            PCM out(n);
            double dc=0.,reflection=0.;
            for(int i=0;i<n;++i){
                const double dry=gain*(body[i]*mass+detail[i]*texture);
                const double echo=((i>=487?out[i-487]*.23:0.)+(i>=1219?out[i-1219]*.13:0.))/32768.;
                reflection+=.42*(echo-reflection);
                const double v=dry+reflection;
                dc+=.0052*(v-dc);
                const double fade=std::min({1.,i/26.,(n-1-i)/940.});
                const double x=(v-dc)*fade;
                out[i]=std::int16_t(32767.*x/std::sqrt(1.+2.56*x*x));
            }
            return out;
        };
        return {master(.58,.27),master(1.,1.)};
    }
};
constexpr unsigned takes=4;
using Bank=std::array<Pair,4*takes>;
const Bank& bank(){
    static const Bank sounds=[](){
        Bank result;
        for(unsigned i=0;i<result.size();++i){
            const auto cue=BreakCue(i/takes);
            Synth s(Rate*(cue==BreakCue::Metal?16:cue==BreakCue::Glass?17:20)/10,0x1a9f21u+i*0xb5297a4du);
            switch(cue){
                case BreakCue::Timber: s.timber();break;
                case BreakCue::Glass: s.glass();break;
                case BreakCue::Masonry: s.masonry();break;
                case BreakCue::Metal: s.metal();break;
            }
            result[i]=s.finish();
        }
        return result;
    }();
    return sounds;
}
}
void prepare(){(void)bank();}
PCM render(BreakCue cue,double speed,std::uint32_t seed){
    if(!std::isfinite(speed)||speed<=0.||cue>BreakCue::Metal)return {};
    const Pair& p=bank()[unsigned(cue)*takes+(seed^(seed>>16))%takes];
    const int w=int(std::clamp((speed-7.)/13.,0.,1.)*256.+.5);
    PCM out(p.light.size());
    for(std::size_t i=0;i<out.size();++i)
        out[i]=std::int16_t((p.light[i]*(256-w)+p.heavy[i]*w)/256);
    return out;
}
}
