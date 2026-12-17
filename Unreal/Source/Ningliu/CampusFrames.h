#pragma once
#include "CampusSim.h"

namespace nl::frames {
// Eye heights are metres above the campus datum. Flight is used for only
// the elevated views. The on-foot presets enter the ordinary contact solver.
struct View {
    const char* name;
    V from, target;
    double eye, height, lens;
    int minute;
    bool cloudy;
    bool onStand=false;
    double yaw()const{return (target-from).yaw();}
    double pitch()const{return std::atan2(height-eye,(target-from).len());}
    bool elevated()const{return eye>2.2&&!onStand;}
};
inline constexpr std::array<View,12> views{{
    {"揽江与阅江",{-2854.10,894.36},{-2898.10,850.54},1.70,13.26,72.,829,true},
    {"沁园晚霞",{-2221.445,578.273},{-2281.967,594.435},14.,14.50,48.,1104,false},
    {"滨江楼南广场",{-2834.83,794.80},{-2806.82,842.60},14.,.1,79.,960,false},
    {"沁园 36 · 37",{-2432.141,610.353},{-2420.610,612.861},1.70,3.88,76.,1123,false},
    {"中苑主看台",{-2540.42765,618.41791},{-2565.97093,656.74363},1.776,2.81,24.,910,false},
    {"南气园校门",{-1840.815,199.948},{-1840.,194.},2.195,2.1,79.,1049,true},
    {"往昔园相风鸟",{-1850.02,252.15},{-1850.34,245.},1.68,2.05,73.,1048,true},
    {"沁园 25 · 26",{-2058.24,416.9},{-2073.5,445.29},1.68,7.78,77.,1286,false},
    {"沁园 33 · 34",{-2305.084,593.098},{-2292.815,594.669},1.70,4.05,78.,1040,false},
    {"西苑南门",{-2724.485,958.455},{-2730.924,953.801},1.70,1.87,75.,505,false},
    {"旗台回望",{-2814.76,841.18},{-2843.,782.66},1.70,9.5,79.,1001,false},
    {"看台上方",{-2565.8537,682.3543},{-2515.5056,638.793},7.105,.55,80.,1072,false,true}
}};
inline constexpr int first=461;
inline constexpr bool valid(int i){return i>=0&&i<int(views.size());}
} // namespace nl::frames
