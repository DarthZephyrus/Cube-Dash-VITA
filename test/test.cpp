#include "input.h"
#include "game.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
#include "tests.h"
void edgeTests(int n,float side){
    Run lip(n),below(n),drift(n),overhang(n);
    lip.p={side*8.001f,.995f,0};
    lip.vx=-side;
    lip.tick(-side);
    assert(lip.p.y==1 && fabsf(lip.p.x)<8 && lip.vy==0);

    below.p={side*8.001f,.96f,0};
    below.vx=-side*25;
    for(int i=0;i<100 && !below.delay;i++){
        below.tick(-side);
        assert((side*below.p.x>=8 || below.p.y<=-1) && below.p.y<1);
    }
    assert(below.delay==100 && below.p.y< -1);

    overhang.p.x=side*7.95f;
    for(int i=0;i<100;i++)overhang.tick(0);
    assert(overhang.p.y==1 && !overhang.delay);

    for(int i=0;i<18;i++)drift.tick(side);
    for(int i=0;i<80;i++)drift.tick(0);
    assert(drift.p.y==1 && fabsf(drift.vx)<.2f && !drift.delay);
    // Sweep different outward tap lengths, then reverse at the lip.
    for(int duration=1;duration<=60;duration++){
        Run turn(n);
        for(int i=0;i<110 && !turn.delay;i++){
            turn.tick(i<duration?side:-side);
            assert(turn.p.y>=1 || fabsf(turn.p.x)>=8 || turn.p.y<=-1);
        }
    }
}
int main(){
    arcadeTests();
    interfaceTests();profileTests();resultTests();
    App classic;classic.action(Down);classic.action(Enter);classic.action(Enter);
    MenuInput boot;
    for(int i=0;i<100;i++)assert(!boot.sample(false,0));
    for(int i=0;i<120;i++)assert(!boot.sample(true,0x4000));
    for(int i=0;i<3;i++)assert(!boot.sample(true,0));
    assert(boot.sample(true,0x4000)==0x4000);
    assert(!boot.sample(true,0x4000));
    for(int n=0;n<4;n++){
        edgeTests(n,1);edgeTests(n,-1);
        Run fall(n),hit(n),race(n);
        for(int i=0;i<200 && !fall.delay;i++)fall.tick(1);
        assert(fall.delay==100 && fall.p.y< -1);
        for(int i=0;i<500 && !hit.delay;i++)hit.tick(0);
        assert(hit.delay==100 && hit.p.y==1);
        for(int i=1;i<=100;i++)assert(hit.tick(0)==(i==100));
        const auto &map=levels[n];
        float target=0;
        int next=0;
        for(int i=0;i<2000 && !race.delay;i++){
            if(next<map.count){
                int end=next+1;
                while(end<map.count && map.blocks[end].z-map.blocks[next].z<15)end++;
                float best=-100;
                for(int j=-72;j<=72;j++){
                    float x=j*.1f;
                    float clearance=7.8f-fabsf(x);
                    for(int k=next;k<end;k++)
                        clearance=fminf(clearance,fabsf(map.blocks[k].x-x)-1.5f);
                    float score=fminf(1,clearance)-.025f*fabsf(x-race.p.x);
                    if(score>best){best=score;target=x;}
                }
                if(race.p.z>map.blocks[end-1].z+1.2f)next=end;
            }
            float steer=(target-race.p.x)*3.5f-race.vx*.32f;
            race.tick(std::clamp(steer,-1.f,1.f));
            classic.advance(10000,std::clamp(steer,-1.f,1.f));
            assert(classic.run.p.x==race.p.x && classic.run.p.z==race.p.z);
        }
        printf("Level %d at %.2f %.2f\n",n+1,race.p.x,race.p.z);
        assert(race.won && race.delay==150);
        assert(classic.profile.cleared[n] && classic.progress()==1);
        for(int i=0;i<15;i++)classic.advance(100000,0);
        if(n<3){
            assert(classic.screen==Complete);
            classic.action(Enter);
            assert(classic.run.stage==n+1 && classic.run.p.z==0);
        }
        else assert(classic.screen==Ending);
        for(int i=1;i<=150;i++)assert(race.tick(0)==(i==150));
    }
}
