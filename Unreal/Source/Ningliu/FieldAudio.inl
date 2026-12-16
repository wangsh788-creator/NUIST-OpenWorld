// Included by CampusAtmosphere.cpp. All synthesis runs once during preload.
// Match ticks only select cached 24 kHz mono PCM on the game thread.
#include "FieldAudio.h"
#include "FieldSports.h"
#include <algorithm>
#include <cmath>

namespace nl::fieldaudio {
namespace {
using breakaudio::PCM;
using breakaudio::Rate;
constexpr double step=6.283185307179586/Rate;
struct Shape { int ms; unsigned takes; double rms; };
constexpr Shape shapes[]={
    {204,4,.094}, {386,3,.077}, {174,4,.091}, {223,3,.092}, {330,3,.086},
    {153,2,.085}, {104,3,.104}, {187,1,.099}, {113,5,.093},
    {325,1,.085}, {435,1,.081}
};
static_assert(std::size(shapes)==unsigned(Cue::Size));

struct Voice {
    std::vector<double> air;
    std::uint32_t rng;
    Voice(int ms,std::uint32_t seed):air(ms*Rate/1000),rng(seed){}
    double pick(double lo,double hi){
        rng=1664525u*rng+1013904223u;
        return lo+(hi-lo)*(double(rng>>8)/16777216.);
    }
    // An acoustic mode with an optional short bend as the ball springs back.
    void mode(double at,double hz,double strength,double decay,double bend=0.,double attack=.0013){
        const double rise=std::exp(-1./(attack*Rate)),fall=std::exp(-1./(decay*Rate));
        const double relax=std::exp(-1./(.010*Rate));
        double phase=0.,edge=1.;
        const int first=int(at*Rate),last=std::min(int(air.size()),first+int(decay*Rate*7.));
        for(int i=first;i<last;++i){
            air[i]+=strength*(1.-edge)*std::sin(phase);
            phase+=step*hz*(1.+bend);bend*=relax;
            strength*=fall;edge*=rise;
        }
    }
    // Band-limited bursts for fabric, blades of grass and the goal net.
    void brush(double at,double lo,double hi,double strength,double decay,double attack=.0009){
        const double l=1.-std::exp(-step*lo),h=1.-std::exp(-step*hi);
        const double rise=std::exp(-1./(attack*Rate)),fall=std::exp(-1./(decay*Rate));
        double edge=1.,x=0.,y=0.,z=0.;
        const int first=int(at*Rate),last=std::min(int(air.size()),first+int(decay*Rate*7.));
        for(int i=first;i<last;++i){
            x+=h*(pick(-1.,1.)-x);y+=h*(x-y);z+=l*(y-z);
            air[i]+=strength*(1.-edge)*(y-z);
            strength*=fall;edge*=rise;
        }
    }
    void note(double at,double hz,double strength,double decay){
        mode(at,hz,strength,decay,.013,.004);
        mode(at+.001,hz*2.006,strength*.17,decay*.57,.002,.002);
        mode(at+.002,hz*3.024,strength*.054,decay*.38);
        brush(at,720.,2680.,strength*.18,.011);
    }
    void play(Cue cue,unsigned take){
        const double pitch=pick(.966,1.035);
        switch(cue){
        case Cue::Kick:
            // Boot scuff ahead of a brief, taut skin slap and dropping cavity tone.
            brush(0.,420.,2480.,.54,.013,.003);
            mode(.005,98.*pitch,1.04,.043,.92);
            mode(.004,216.*pitch,.61,.037,.34);
            mode(.005,333.*pitch,.33,.024,.24);
            mode(.005,547.*pitch,.19,.014,.11);
            brush(.004,240.,3770.,1.43,.010);
            brush(.013,960.,3150.,.34,.027);
            break;
        case Cue::Post:
            // Short contact followed by beating modes of the hollow frame.
            mode(0.,124.*pitch,.97,.032,.58);
            brush(0.,285.,3890.,1.17,.014);
            mode(.002,292.*pitch,.59,.086);
            mode(.001,561.*pitch,.52,.101);
            mode(.003,567.*pitch,.24,.090);
            mode(.001,919.*pitch,.31,.075);
            mode(.001,1427.*pitch,.16,.055);
            mode(0.,2240.*pitch,.075,.023);
            break;
        case Cue::Turf:
            mode(0.,81.*pitch,1.09,.032,.49);
            mode(.001,164.*pitch,.47,.022,.32);
            mode(.001,284.*pitch,.22,.021,.14);
            brush(0.,140.,1240.,.85,.024);
            brush(.005,970.,3450.,.57,.017);
            brush(.021,670.,1990.,.34,.026,.007);
            break;
        case Cue::Glove: {
            // Two soft pads close slightly out of phase, then fabric folds.
            const double second=pick(.014,.020);
            mode(0.,172.*pitch,.75,.026,.36);
            mode(.001,363.*pitch,.42,.021,.2);
            brush(0.,315.,3450.,1.84,.013);
            mode(second,137.*pitch,.55,.035,.22);
            mode(second,296.*pitch,.32,.019,.17);
            brush(second,285.,2470.,2.06,.017);
            brush(second+.011,490.,1510.,.86,.043,.009);
            break;
        }
        case Cue::Net:
            // Cloth-like pull, then short ripples along the tensioned cords.
            mode(.003,183.*pitch,.35,.039,.64);
            brush(0.,150.,1920.,1.56,.071,.007);
            brush(.008,680.,3900.,.83,.041,.004);
            for(int k=0;k<13;++k){
                const double at=.009+.014*k+pick(-.004,.004),weight=1.-.058*k;
                mode(at,pick(288.,690.),pick(.08,.18)*weight,.019,.15);
                brush(at,770.,3410.,.91*weight,.011);
            }
            brush(.082,270.,1510.,.76,.048,.016);
            break;
        case Cue::Ready:
            // A soft roll when placing the ball. No whistle on free play.
            brush(0.,160.,1410.,1.26,.031,.004);
            mode(.008,133.*pitch,.46,.028,.25);
            mode(.011,221.*pitch,.25,.023,.22);
            brush(.038,610.,2020.,.41,.029,.006);
            break;
        case Cue::Tick:
            note(0.,392.+take*24.,.82,.025);
            mode(.001,972.,.2,.011);
            break;
        case Cue::Start:
            // A single pitched electronic start signal, above the count-in.
            mode(0.,881.,.78,.063,-.22,.003);
            mode(.001,1762.,.105,.042,-.22,.002);
            brush(0.,480.,2130.,.24,.009);
            break;
        case Cue::Split: {
            constexpr double pitches[]={493.88,587.33,659.26,739.99,880.};
            note(0.,pitches[take],.85,.029);
            break;
        }
        case Cue::Finish:
            note(0.,523.25,.72,.069);
            note(.100,659.26,.86,.078);
            break;
        case Cue::Best:
            note(0.,523.25,.71,.066);
            note(.083,659.26,.76,.068);
            note(.165,783.99,.84,.092);
            break;
        case Cue::Size:break;
        }
    }
    PCM finish(double target){
        // Gentle low-pass, DC removal and short endpoint ramps. Limit peak
        // independently from RMS so two voices leave room for steps and speech.
        double dc=0.,smooth=0.,sum=0.,peak=0.;
        for(std::size_t i=0;i<air.size();++i){
            smooth+=.68*(air[i]-smooth);
            dc+=.006*(smooth-dc);
            const double fade=std::min({1.,double(i)/32.,double(air.size()-1-i)/522.});
            air[i]=(smooth-dc)*fade;
            peak=std::max(peak,std::abs(air[i]));sum+=air[i]*air[i];
        }
        const double scale=std::min(.56/std::max(peak,1.e-7),target/std::sqrt(std::max(sum,1.e-9)/air.size()));
        PCM out(air.size());
        for(std::size_t i=0;i<out.size();++i)out[i]=std::int16_t(air[i]*scale*32767.);
        return out;
    }
};
using Bank=std::array<std::array<PCM,5>,unsigned(Cue::Size)>;
const Bank& bank(){
    static const Bank clips=[](){
        Bank result;
        for(unsigned index=0;index<result.size();++index){
            const auto shape=shapes[index];
            for(unsigned take=0;take<shape.takes;++take){
                Voice layer(shape.ms,0x48ed131u+index*0x57ad49u+take*0x18b95d53u);
                layer.play(Cue(index),take);
                result[index][take]=layer.finish(shape.rms);
            }
        }
        return result;
    }();
    return clips;
}
Event countIn(double wait){
    const unsigned beat=wait>2.?0u:wait>1.?1u:2u;
    return {Cue::Tick,.237,beat};
}
}
void prepare(){(void)bank();}
const breakaudio::PCM& clip(Cue cue,unsigned take){
    static const breakaudio::PCM silent;
    if(cue>=Cue::Size)return silent;
    return bank()[unsigned(cue)][take%shapes[unsigned(cue)].takes];
}
Event opening(const sports::Match& match){
    if(!match.active())return {};
    return match.pending()?countIn(match.wait):Event{Cue::Ready,.218,unsigned(match.venue())};
}
Events events(const sports::Match& match,sports::Phase before){
    Events out;
    if(!match.active())return out;
    const auto& p=match.pulse;
    auto push=[&](Event e){if(out.count<out.hits.size())out.hits[out.count++]=e;};
    if(p.finish){push({p.record?Cue::Best:Cue::Finish,.325});return out;}
    if(p.step){push(match.pending()?countIn(match.wait):Event{Cue::Start,.316});return out;}
    if(p.point&&!p.kick)push({Cue::Split,.211,unsigned(std::max(match.passed,1)-1)});
    if(!match.soccer())return out;

    const unsigned take=unsigned(match.taken)+unsigned(match.venue());
    const double power=std::clamp(match.power,0.,1.);
    if(p.kick)push({Cue::Kick,.225+.165*power,take});
    // Save uses a synthetic bounce on the first settled frame. Preserve
    // actual rebounds in subsequent frames even while the verdict stays Save.
    const bool caught=before!=sports::Phase::Settled&&match.phase==sports::Phase::Settled&&match.call==sports::Call::Save;
    // A low frame rate can merge a kick, a deflection and a goal. Keep
    // the verdict audible when there is room for only one more strike.
    if(p.wood&&(!p.kick||(!p.net&&!caught)))push({Cue::Post,.364,take});
    if(caught)push({Cue::Glove,.381,take});
    else if(p.net)push({Cue::Net,.403,take});
    else if(!p.wood&&p.bounce>0.&&std::isfinite(p.bounce)){
        const double hit=std::min(p.bounce,1.);
        push({Cue::Turf,.088+.211*hit,take+unsigned(11.*hit)});
    }
    return out;
}
double level(Event event,double volume,bool announcement){
    if(event.cue>=Cue::Size||!std::isfinite(volume)||!std::isfinite(event.gain)||event.gain<=0.)return 0.;
    return std::clamp(volume,0.,1.)*std::min(event.gain,.41)*(announcement?.30:1.);
}
}
