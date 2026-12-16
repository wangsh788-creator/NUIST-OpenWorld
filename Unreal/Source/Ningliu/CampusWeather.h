#pragma once
#include "CampusSim.h"

// Shared by the sky, rain and field instruments. These are fictional local
// conditions for the game, not a real-world forecast. p in metres, time in
// minutes since midnight, rain in [0,1], seconds on the simulation clock.
namespace nl::weather {
struct Sample {
    double windFrom=0,windSpeed=0; // direction FROM in radians, clockwise from north, m/s
    double temperature=0,rainRate=0,cloud=0,humidity=0,pressure=0; // C, mm/h, 0..1, %, hPa
    double solar=0,twilight=0,gold=0,storm=0,wet=0;
    double sunAzimuth=0,sunAltitude=0,moonAzimuth=0,moonAltitude=0; // radians
    V wind() const {return front(windFrom)*-windSpeed;}
};
inline double circle(double a){a=std::fmod(a,tau);return a<0?a+tau:a;}
inline Sample sample(V p,double minutes,double rain,double seconds){
    if(!std::isfinite(minutes))minutes=720;
    if(!std::isfinite(seconds))seconds=0;
    if(!std::isfinite(rain))rain=0;
    if(!std::isfinite(p.x)||!std::isfinite(p.z))p={};
    const double phase=std::fmod(minutes,1440.)*(tau/1440.),r=clamp(rain,0,1);
    const double angle=phase-12.105*tau/24.,height=(std::cos(angle)+.085)/1.085;
    const double day=std::cos(phase-14.4*tau/24.);
    const double field=(p.x+1800.)*.00076+(p.z-450.)*.00052;
    const double breeze=std::sin(seconds*.079+field);
    const double gust=.67*std::sin(seconds*.761+field*2.7)+.33*std::sin(seconds*1.49-field*3.);
    const double shower=.62*std::sin(seconds*.217+field*1.7)+.38*std::sin(seconds*.158-field*.81);
    Sample s;
    s.sunAzimuth=circle(angle+halfTurn);
    s.sunAltitude=height*68.*tau/360.;
    s.moonAzimuth=circle(s.sunAzimuth+halfTurn-.16);
    s.moonAltitude=-s.sunAltitude+.058;
    s.solar=ease((height+.10)*3.52);
    s.twilight=ease((height+.21)*5.1);
    s.gold=ease((height+.135)*7.9)*ease((.60-height)*2.13)*(1.-ease(r*1.65));
    s.storm=ease((r-.46)/.54);
    s.wet=ease((r-.5)*2.38);
    s.windFrom=circle(1.67+.78*std::sin(phase+.58)+.27*std::sin(field)+.34*breeze+.105*gust+1.57*s.storm);
    s.windSpeed=clamp(1.98+.54*day+.5*breeze+.39*gust+r*1.95+s.storm*(5.22+1.21*gust+shower),.35,12.);
    s.temperature=clamp(24.6+5.6*day-2.6*r-1.7*s.storm+.47*std::sin(field*1.6)+.09*breeze,15.,34.);
    s.rainRate=clamp((r-.50)*2.,0.,1.)*(29.+6.8*shower);
    s.cloud=clamp(.111+.84*ease(r*1.54)+.052*breeze+.019*shower,.04,1.);
    s.humidity=clamp(64.-11.*day+r*16.+s.storm*17.+2.*breeze,40.,99.);
    s.pressure=1013.3+1.6*std::cos(phase*2.+.88)-3.9*r-4.2*s.storm+.18*shower;
    return s;
}
} // namespace nl::weather
