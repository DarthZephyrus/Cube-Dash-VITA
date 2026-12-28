#pragma once
#include <math.h>
struct Point {float x,y,z;};
struct Level {Point spawn,end; int count; Point blocks[112];};
static const Level levels[]={
#include "levels.inc"
#include "main.inc"
};
struct Run {
    int stage;
    Point p;
    float vx=0,vy=0,vz=0;
    int delay=0;
    bool won=false;
    explicit Run(int n):stage(n),p(levels[n].spawn){}
    // Road slab y=[-.5,.5], x=[-7.5,7.5], expanded by player half-extents.
    static constexpr float edge=8, contact=.01f;
    void resolveRoad(Point old){
        if(fabsf(p.x)>edge || p.y>1 || p.y<=-1) return;
        if(old.y>=1-contact && vy<=0){
            p.y=1;
            vy=0;
        }else if(fabsf(old.x)>=edge){
            // Below the lip, collide with the vertical face instead of
            // entering the slab or snapping back onto the track.
            p.x=copysignf(edge,old.x);
            vx=0;
        }
    }
    // A tick is one Unity fixed update. Return true when the scene expires.
    bool tick(float steer){return tickMap(steer,levels[stage],.8f);}
    bool tickMap(float steer,const Level &map,float acceleration){
        if(delay) return --delay==0;
        vx=(vx+1.2f*steer)*.99f;
        // Extra neutral damping for the Vita stick and D-pad.
        if(steer==0 && p.y==1) vx*=.95f;
        vz=(vz+acceleration)*.99f;
        vy=(vy-.0981f)*.99f;
        if(p.y==1 && fabsf(p.x)<=edge){
            float friction=1-.02943f/hypotf(vx,vz);
            vx*=friction;
            vz*=friction;
        }
        Point old=p;
        p.x+=vx*.01f;
        p.y+=vy*.01f;
        p.z+=vz*.01f;
        resolveRoad(old);
        if(p.y< -1) delay=100;
        for(int i=0;i<map.count;i++){
            Point b=map.blocks[i];
            if(b.z>p.z+1) break;
            if(fabsf(b.z-p.z)<=1 && fabsf(b.x-p.x)<=1.5f && fabsf(b.y-p.y)<=1){
                p=old;
                delay=100;
                break;
            }
        }
        if(!delay && fabsf(map.end.z-p.z)<=3 && fabsf(p.x-map.end.x)<=8 && fabsf(p.y-map.end.y)<=3){
            won=true;
            delay=150;
        }
        return false;
    }
};
