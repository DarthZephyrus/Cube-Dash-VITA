#pragma once
#include "game.h"
#include <initializer_list>
#include <cstdint>

// Order in these tables is also the persistent item ID. Append new items.
struct Item {const char *name; unsigned price;};
constexpr Item skins[]={
    {"VERMILION",0},{"LAGOON",6},{"CITRUS",9},{"INK",12},{"ORCHID",16},
    {"GLACIER",19},{"MANGO",22},{"CANDY",26},{"MINT",30},{"COBALT",35},{"ECLIPSE",42}};
constexpr int skinCount=sizeof(skins)/sizeof(Item);
// Three optional pickups along verified D-pad routes, independent of collision maps.
constexpr Point mainCoins[10][3]={
    {{0,1,129},{0,1,275},{-1,1,430}},
    {{5.7f,1,148},{-3.2f,1,316},{5,1,495}},
    {{-4.1f,1,150},{4,1,347},{-3.9f,1,558}},
    {{-1.4f,1,174},{.2f,1,381},{-2.5f,1,592}},
    {{0,1,187},{0,1,409},{-2.5f,1,649}},
    {{2.4f,1,207},{-2.2f,1,449},{-1,1,701}},
    {{-2.4f,1,227},{-3.6f,1,476},{2.2f,1,756}},
    {{-4.8f,1,241},{5.1f,1,501},{-1.6f,1,804}},
    {{.9f,1,259},{-.3f,1,551},{-.3f,1,865}},
    {{3.6f,1,299},{-3.6f,1,635},{3.1f,1,981}}
};
inline bool touchesCoin(Point c,Point p){
    return fabsf(c.z-p.z)<=.85f && fabsf(c.x-p.x)<=.83f && fabsf(c.y-p.y)<.85f;
}
enum class Cue {Silent, Click, Crash, Coin, Purchase, Finish};

struct Gate {
    float z=0, center=0;
    Point blocks[14]={},coins[4]={};
    int count=0,prizes=0;
    unsigned taken=0;
};

struct Endless {
    static constexpr int window=5;
    Gate gates[window];
    Level map{};
    uint32_t rng=1,base=0,coins=0,serial=0;
    int lane=0;
    bool paid=false,newBest=false;
    unsigned random(unsigned range){
        rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
        return rng%range;
    }
    static float difficulty(float distance){return fminf(1,distance/3000.f);}
    unsigned distance(const Run &run)const{return base+unsigned(run.p.z);}
    unsigned score(const Run &run)const{return distance(run)+25*coins;}
    float thrust(const Run &run)const{return .64f+.32f*difficulty(distance(run));}

    // At most one 3.6 m lane change per gate. Even the fastest section
    // reserves >0.55 s between the end of one wall and the next.
    Gate generate(float previous){
        Gate g;
        float hard=difficulty(base+previous);
        g.z=serial?previous+84-20*hard+random(8):105;
        if(lane==0)lane=random(2)?1:-1;
        else if(serial%3==2 || random(100)<65+unsigned(30*hard))lane=0;
        g.center=lane*3.6f;
        int style=random(5);
        float gap=3.75f-.9f*hard;
        for(int sign:{-1,1}){
            for(int i=0;i<5;i++){
                float x=g.center+sign*(gap+2.28f*i);
                if(fabsf(x)>6.8f){
                    if(i && fabsf(x)-2.28f<6.55f)
                        g.blocks[g.count++]={sign*6.75f,1,g.z};
                    break;
                }
                // Split walls, chevrons, staggered teeth and short tunnels.
                if(style==1 && i==1 && serial%3!=2)continue;
                float offset=style==2?i*2.f:style==3?(sign+1)*2.f:0;
                g.blocks[g.count++]={x,1,g.z+offset};
                if(style==4)g.blocks[g.count++]={x,1,g.z+8};
            }
        }
        // Keep the original random draws so seeded obstacles stay identical.
        // One pickup per gate, with occasional optional detours after the opener.
        float coinX=g.center;
        if(random(3)==0){
            float side=lane?float(lane):(random(2)?1.f:-1.f);
            if(serial)coinX+=side*(gap-1.95f);
        }
        g.coins[g.prizes++]={coinX,1,g.z-6};
        serial++;
        return g;
    }
    void rebuild(){
        map.count=0;
        map.end={0,3,10000};
        for(const Gate &g:gates)for(int i=0;i<g.count;i++){
            Point b=g.blocks[i];
            int j=map.count++;
            while(j && map.blocks[j-1].z>b.z){map.blocks[j]=map.blocks[j-1];j--;}
            map.blocks[j]=b;
        }
    }
    void start(uint32_t seed){
        *this=Endless{};
        rng=seed?seed:1;
        float z=0;
        for(auto &g:gates){g=generate(z);z=g.z;}
        rebuild();
    }
    void scroll(Run &run){
        if(run.p.z<=gates[0].z+20)return;
        for(int i=1;i<window;i++)gates[i-1]=gates[i];
        gates[window-1]=generate(gates[window-2].z);
        // Rebase local coordinates to keep collision precision on long runs.
        if(run.p.z>=256){
            base+=256;
            run.p.z-=256;
            for(auto &g:gates){
                g.z-=256;
                for(int j=0;j<g.count;j++)g.blocks[j].z-=256;
                for(int j=0;j<g.prizes;j++)g.coins[j].z-=256;
            }
        }
        rebuild();
    }
    bool pickup(Point p){
        for(auto &g:gates)for(int i=0;i<g.prizes;i++){
            const auto &c=g.coins[i];
            if(!(g.taken&(1u<<i)) && touchesCoin(c,p)){
                g.taken|=1u<<i;
                coins++;
                return true;
            }
        }
        return false;
    }
};
