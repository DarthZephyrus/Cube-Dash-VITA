// Desktop-only playability check. Explore discrete D-pad holds with fixed
// reaction intervals. No teleportation, fractional steering, or game assists.
#include "app.h"
#include <vector>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cmath>
struct Path {
    Run r;
    float cost=0;
    int last=0;
    float clearance=99;
    signed char moves[250]={};
};
static bool trace(App &campaign,int stage,int hold,float margin){
    const Level &track=levels[stage];
    std::vector<Path> states={{Run(stage)}},next;
    int furthest=0;
    for(int step=0;step<250 && !states.empty();step++){
        // Keep the least input-intensive route in each position/velocity bin.
        int grid[76][65]={};
        next.clear();
        for(auto &s:states)for(int input=-1;input<=1;input++){
            Path p=s;
            p.cost+=abs(input)*.4f+abs(input-p.last);
            p.last=input;p.moves[step]=input;
            bool safe=true;
            for(int tick=0;tick<hold;tick++){
                p.r.tick(input);
                auto pos=p.r.p;
                furthest=std::max(furthest,int(pos.z));
                if(p.r.won){
                    // Replay the successful route through the actual 60 Hz input loop.
                    assert(campaign.screen==Play && campaign.run.stage==stage);
                    auto wallet=campaign.profile.balance;
                    int frames=hold*60/100;
                    for(int f=0;f<(step+1)*frames && !campaign.run.won;f++){
                        int key=p.moves[f/frames];
                        campaign.advance(f%3==0?16666:16667,campaign.steer(128,key<0,key>0));
                    }
                    assert(campaign.run.won && campaign.profile.cleared[stage]);
                    assert(hold!=10 || campaign.collected==3);
                    assert(campaign.profile.balance==wallet+campaign.collected);
                    for(int i=0;i<15;i++)campaign.advance(100000,0);
                    if(stage<13){
                        assert(campaign.screen==Complete && campaign.unlocked(stage-3));
                        campaign.action(Enter);
                    }else assert(campaign.screen==Ending);
                    printf("%2d  %3d ms   %4d m   clearance %.2f\n",stage-3,hold*10,furthest,p.clearance);
                    return true;
                }
                if(p.r.delay || fabs(pos.x)>6.65f || fabs(p.r.vx)>30){safe=false;break;}
                for(int j=0;j<track.count;j++){
                    Point b=track.blocks[j];
                    if(b.z>pos.z+4)break;
                    if(fabs(b.z-pos.z)<4){
                        float gap=fabs(pos.x-b.x)-1.5f;
                        p.clearance=std::min(p.clearance,gap);
                        if(gap<margin){safe=false;break;}
                    }
                }
                if(!safe)break;
                p.cost+=.0005f*fabs(pos.x);
            }
            if(!safe)continue;
            int &index=grid[int(37+p.r.p.x*5)][int(32+p.r.vx)];
            if(!index){next.push_back(p);index=next.size();}
            else if(next[index-1].cost>p.cost)next[index-1]=p;
        }
        states.swap(next);
    }
    printf("FAILED stage %d near %dm at %dms\n",stage-3,furthest,hold*10);
    return false;
}
int main(){
    for(int hold:{10,15}){
        App campaign;
        campaign.action(Enter);campaign.action(Enter);
        for(int n=4;n<14;n++)
            if(!trace(campaign,n,hold,hold==10?.45f:.30f))return 1;
    }
}
