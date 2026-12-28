#pragma once
#include <cstdint>
#include <cstdio>
#include <cstddef>
#include <cstring>
#include <type_traits>

template<int N> struct Data {
    uint32_t volume=2, steering=0, deadzone=15;
    uint32_t distance[N]={}, cleared[N]={}, scores[N==4?3:6]={};
};
struct Profile:Data<14>{
    // Preserve legacy slot offsets. Only settings and clear flags are used.
    uint32_t line[14]={};
};
template<int N,bool Modern> using Payload=std::conditional_t<Modern,Profile,Data<N>>;
template<int N,bool Modern=false> struct Slot {
    static constexpr uint32_t id=Modern?0x43440112:N==4?0x43440110:0x43440111;
    uint32_t magic=id,serial=0;
    Payload<N,Modern> data;
    uint32_t check=0;
    uint32_t checksum()const{
        const auto *bytes=reinterpret_cast<const unsigned char*>(this);
        uint32_t sum=2166136261u;
        for(size_t i=0;i<sizeof(Slot)-sizeof(check);i++)sum=(sum^bytes[i])*16777619u;
        return sum;
    }
    bool valid()const{
        return magic==id && serial && check==checksum() &&
            data.volume<=3 && data.steering<=2 && data.deadzone>=5 && data.deadzone<=30;
    }
};
static_assert(sizeof(Slot<4>)==68 && sizeof(Slot<14>)==160);
template<int N,bool Modern=false> struct Files {
    const char *paths[2];
    uint32_t serial=0;
    bool error=false;
    Payload<N,Modern> load(){
        Slot<N,Modern> best;
        bool found=false;
        for(auto path:paths){
            FILE *fp=fopen(path,"rb");
            if(!fp)continue;
            found=true;
            Slot<N,Modern> s;
            if(fread(&s,sizeof s,1,fp)==1 && s.valid() && s.serial>best.serial)best=s;
            fclose(fp);
        }
        serial=best.serial;
        error=found && !serial;
        return best.data;
    }
    // Always leave the last known-good slot intact until the new one closes.
    bool save(const Payload<N,Modern> &p){
        Slot<N,Modern> s;
        s.data=p;
        s.serial=serial+1;
        s.check=s.checksum();
        FILE *fp=fopen(paths[s.serial%2],"wb");
        bool ok=fp && fwrite(&s,sizeof s,1,fp)==1;
        if(fp && fclose(fp)!=0)ok=false;
        if(ok)serial=s.serial;
        error=!ok;
        return ok;
    }
};
static_assert(sizeof(Slot<14,true>)==216);
using Store=Files<14,true>;
inline Profile loadProfile(Store &current,Files<4> legacy,Files<14> prior={{"ux0:data/CubeDash111/a.dat","ux0:data/CubeDash111/b.dat"}},
                           Store previousBuild={{"ux0:data/CubeDash112/a.dat","ux0:data/CubeDash112/b.dat"}}){
    Profile p=current.load();
    if(current.serial)return p;
    auto imported=previousBuild.load();
    if(previousBuild.serial){
        current.save(imported);
        return imported;
    }
    auto previous=prior.load();
    if(prior.serial){
        static_cast<Data<14>&>(p)=previous;
        current.save(p);
        return p;
    }
    auto old=legacy.load();
    if(!legacy.serial){current.error|=legacy.error||prior.error||previousBuild.error;return p;}
    p.volume=old.volume;p.steering=old.steering;p.deadzone=old.deadzone;
    memcpy(p.distance,old.distance,sizeof old.distance);
    memcpy(p.cleared,old.cleared,sizeof old.cleared);
    memcpy(p.scores,old.scores,sizeof old.scores);
    current.save(p);
    return p;
}
