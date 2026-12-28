static_assert(sizeof(paints)/sizeof(Color)==skinCount);

static void shard(Point p,float w,Color c){
    float l=p.x-w,r=p.x+w,b=p.y-w,t=p.y+w,z=p.z-w,e=p.z+w;
    quad({l,b,z},{r,b,z},{r,t,z},{l,t,z},front,c);
    quad({l,t,z},{r,t,z},{r,t,e},{l,t,e},up,c);
    float x=p.x>run.p.x?l:r;
    quad({x,b,z},{x,b,e},{x,t,e},{x,t,z},x==l?leftN:rightN,c);
}
static void avatar(Point p,bool broken){
    Color c=paints[app.skin()];
    if(broken){
        float t=(100-run.delay)*.01f;
        for(int i=0;i<24;i++){
            float a=i*2.4f, radius=.21f+t*(1+i%6);
            shard({p.x+radius*cosf(a),fmaxf(.56f,p.y-.32f+.19f*(i%4)+(2+i%5)*t-10*t*t),
                p.z+radius*sinf(a)},.153f*(1-t),c);
        }
        if(app.profile.shake && t<.32f){
            float dx=.055f*(1-t/.32f)*sinf(t*107);
            for(int i=0;i<count;i++)mesh[i].pos.x+=dx;
        }
        return;
    }
    cube(p,true);
}
// A hollow square turned on one corner. Keep its face readable at speed.
static void token(Point p){
    float depth=p.z-run.p.z;
    if(depth< -6 || depth>100)return;
    float phase=(app.ticks%400)*.015707963f+p.z*.049087385f;
    float angle=.48f*sinf(phase);
    float c=cosf(angle),s=sinf(angle),height=p.y+.34f+.055f*cosf(2*phase);
    auto at=[&](float x,float y,float z){
        return Point{p.x+x*c+z*s,height+y,p.z-x*s+z*c};
    };
    if(depth<32)shadow(p.x-.17f,p.x+.17f,p.z-.14f,p.z+.14f);
    Point outer[4],inner[4],back[4],hole[4];
    constexpr float x[]={0,1,0,-1},y[]={1,0,-1,0};
    for(int i=0;i<4;i++){
        outer[i]=at(.435f*x[i],.435f*y[i],-.095f);
        inner[i]=at(.185f*x[i],.185f*y[i],-.095f);
        back[i]=at(.435f*x[i],.435f*y[i],.095f);
        hole[i]=at(.185f*x[i],.185f*y[i],.095f);
    }
    constexpr Color amber={1.55f,1.12f,.09f},side={1,.46f,.045f};
    for(int i=0;i<4;i++){
        int j=(i+1)%4;
        float nx=(x[i]+x[j])*.707107f,ny=(y[i]+y[j])*.707107f;
        quad(outer[i],outer[j],inner[j],inner[i],{-s,0,-c},amber,0);
        quad(outer[i],back[i],back[j],outer[j],{nx*c,ny,-nx*s},side,0);
        quad(inner[i],inner[j],hole[j],hole[i],{-nx*c,-ny,nx*s},side,0);
    }
}
static void tokens(){
    if(app.arcade){
        for(const auto &g:app.endless.gates)for(int i=0;i<g.prizes;i++)
            if(!(g.taken&(1u<<i)))token(g.coins[i]);
    }else if(run.stage>=4){
        for(int i=0;i<3;i++)if(!(app.taken&(1u<<i)))token(mainCoins[run.stage-4][i]);
    }
}
