#include "app.h"
#include <cstdlib>
#include <unistd.h>
#include <string>
static void profileTests(){
    char dir[]="/tmp/cubedash-test-XXXXXX";
    assert(mkdtemp(dir));
    std::string a=std::string(dir)+"/a",b=std::string(dir)+"/b";
    Store s{{a.c_str(),b.c_str()}};
    auto p=s.load();
    assert(!s.serial && !s.error && p.volume==2 && p.deadzone==15);
    p.distance[2]=430;p.volume=0;p.steering=2;p.deadzone=30;
    assert(s.save(p));
    p.cleared[0]=730;
    assert(s.save(p));
    Store second{{a.c_str(),b.c_str()}};
    auto q=second.load();
    assert(!memcmp(&p,&q,sizeof p));
    FILE *fp=fopen(a.c_str(),"wb");
    assert(fp);fputs("interrupted",fp);fclose(fp);
    q=second.load();
    assert(second.serial==1 && q.cleared[0]==0 && q.volume==0 && q.distance[2]==430);
    assert(second.save(p));
    q=s.load();assert(!memcmp(&p,&q,sizeof p));
    Files<4> legacy{{a.c_str(),b.c_str()}};
    Data<4> old;
    old.volume=1;old.deadzone=25;old.steering=2;
    old.cleared[1]=1034;old.distance[1]=680;old.scores[0]=1950;
    assert(legacy.save(old));
    std::string c=std::string(dir)+"/c",d=std::string(dir)+"/d";
    Store current{{c.c_str(),d.c_str()}};
    auto migrated=loadProfile(current,legacy);
    assert(migrated.volume==1 && migrated.deadzone==25 && migrated.steering==2);
    assert(migrated.cleared[1]==1034 && migrated.scores[0]==1950 && !migrated.scores[3]);
    migrated.cleared[4]=810;migrated.volume=3;
    assert(current.save(migrated));
    auto loaded=loadProfile(current,legacy);
    assert(loaded.cleared[4]==810 && loaded.volume==3);
    assert(loaded.scores[0]==1950 && legacy.load().volume==1);
    Files<14> prev{{a.c_str(),b.c_str()}};
    Data<14> source;
    source.volume=0;source.cleared[4]=806;source.scores[3]=5300;
    source.distance[9]=705;source.cleared[0]=740;
    assert(prev.save(source));
    assert(!unlink(c.c_str()) && !unlink(d.c_str()));
    auto imported=loadProfile(current,legacy,prev);
    assert(imported.volume==0 && imported.cleared[4]==806 && imported.cleared[0]==740);
    assert(imported.distance[9]==705 && imported.scores[3]==5300 && !imported.line[4]);
    imported.line[4]=2491;assert(current.save(imported));
    assert(loadProfile(current,legacy,prev).line[4]==2491);
    assert(prev.load().scores[3]==5300);
    std::string e=std::string(dir)+"/e",f=std::string(dir)+"/f";
    Store latest{{e.c_str(),f.c_str()}};
    auto fresh=loadProfile(latest,legacy,prev,current);
    assert(fresh.cleared[4]==806 && fresh.volume==0 && fresh.line[4]==2491);
    assert(!unlink(f.c_str()));
    assert(!unlink(c.c_str()) && !unlink(d.c_str()));
    assert(!unlink(a.c_str()) && !unlink(b.c_str()) && !rmdir(dir));
    assert(!s.save(p) && s.error);
}
static void interfaceTests(){
    App a;
    // Default response must agree with v1.02 across every stick byte.
    for(int lx=0;lx<256;lx++){
        float raw=(lx-127.5f)/127.5f;
        float original=copysignf(fmaxf(0,(fabsf(raw)-.15f)/.85f),raw);
        assert(original==a.steer(lx,false,false));
    }
    App retry;
    retry.begin(0);
    for(int i=0;i<500 && !retry.run.delay;i++)retry.advance(10000,0);
    assert(retry.run.delay==100 && !retry.run.won && !retry.dirty);

    for(int i=0;i<10;i++)retry.advance(100000,0);
    assert(!retry.dirty && retry.run.p.z==0);
    retry.advance(100000,0);assert(retry.reveal==.5f);
    retry.advance(100000,0);assert(retry.reveal==1);
    for(Screen screen:{Menu,Select,Settings,Controls,Ending,Complete,Paused}){
        a.go(screen);
        for(int i=0;i<a.rows();i++){
            int y=a.rowY(i),x=a.rowX(i),w=a.rowW(),h=a.rowH();
            assert(a.hit(x,y)==i && a.hit(x+w-1,y+h-1)==i);
            assert(a.hit(x-1,y)==-1 && a.hit(x+w,y)==-1 && a.hit(x,y+h)==-1);
        }
        a.action(Up);assert(a.choice==a.rows()-1);
        a.action(Down);assert(a.choice==0);
    }
    a.go(Menu,5);a.action(Enter);assert(a.screen==Settings);
    a.action(Right);assert(a.profile.volume==3 && a.dirty);
    a.action(Enter);assert(!a.profile.volume);
    a.action(Down);a.action(Enter);
    assert(a.steer(255,false,false)==0 && a.steer(255,true,false)==-1);
    a.action(Right);
    assert(a.steer(255,true,false)==1 && a.steer(0,false,true)==-1);
    a.action(Right);a.action(Down);a.action(Left);
    assert(a.profile.deadzone==10 && a.steer(135,false,false)==0);
    for(int i=0;i<6;i++)a.action(Right);
    assert(a.profile.deadzone==10);
    a.action(Back);assert(a.screen==Menu && a.choice==5);
    a.choice=1;a.action(Enter);
    assert(a.screen==Select && !a.mainMode);
    for(int i=0;i<4;i++){
        a.choice=i;a.action(Enter);assert(a.screen==Play && a.run.stage==i);
        a.advance(90000,0);assert(a.run.p.z>0 && a.progress()>0);
        a.action(Start);auto z=a.run.p.z;a.advance(100000,1);
        assert(a.screen==Paused && a.run.p.z==z && a.run.p.z>0);
        a.action(Start);assert(a.screen==Play);
        a.action(Restart);assert(a.run.p.z==0 && a.reveal==1);
        a.action(Start);a.action(Down);a.action(Enter);assert(a.screen==Play && a.run.p.z==0);
        a.action(Start);a.choice=2;a.action(Enter);assert(a.screen==Select);
    }
    a.action(Back);
    assert(a.screen==Menu && a.rows()==7);
    a.choice=a.hit(100,a.rowY(6)+20);
    assert(a.choice==6);
    a.action(Enter);
    assert(a.exit);
}
static void resultTests(){
    App a;
    a.action(Enter);
    assert(a.screen==Select && a.mainMode && a.choice==0);
    a.action(Right);assert(a.choice==5);a.action(Enter);
    assert(a.screen==Select);
    a.action(Left);a.action(Enter);assert(a.run.stage==4);
    // Isolate results actions from course routing by marking an existing finish.
    a.run.won=true;a.run.delay=150;a.advance(10000,0);
    assert(a.dirty && a.unlocked(1) && !a.unlocked(2) && a.screen==Complete);
    a.action(Right);assert(a.choice==1);a.action(Left);
    for(int i=0;i<4;i++){
        App b=a;b.choice=i;b.action(Enter);
        assert(b.screen==(i<2?Play:i==2?Select:Menu));
        if(i==0)assert(b.run.stage==5);
        if(i==1)assert(b.run.stage==4);
    }
    a.action(Restart);
    a.dirty=false;a.run.won=true;a.run.delay=150;a.advance(10000,0);
    assert(!a.dirty && a.profile.cleared[4]==1);
    a.go(Ending);a.action(Back);assert(a.screen==Select);
    a.go(Settings,4);a.action(Enter);assert(a.screen==Controls);
    a.action(Back);assert(a.screen==Settings && a.choice==4);
}

static void arcadeTests(){
    App attempt;attempt.begin(4);attempt.run.p=mainCoins[0][0];
    attempt.advance(30000,0);assert(attempt.collected==1);
    attempt.action(Restart);assert(!attempt.collected && !attempt.profile.balance);
    attempt.begin(0);attempt.run.p=mainCoins[0][0];attempt.advance(10000,0);
    assert(!attempt.collected && !attempt.profile.balance);
    char dir[]="/tmp/cubedash-arcade-XXXXXX";
    assert(mkdtemp(dir));
    std::string root=dir,a=root+"/a",b=root+"/b",c=root+"/c",d=root+"/d";
    Store legacy{{a.c_str(),b.c_str()}};
    ArcadeStore saves{{c.c_str(),d.c_str()}};
    Profile old;
    old.volume=1;old.steering=2;old.deadzone=25;
    old.scores[4]=495;old.distance[2]=892;old.cleared[9]=1;old.line[7]=431;
    assert(legacy.save(old));
    App app;
    app.profile=migrate(saves,legacy,legacy,{{a.c_str(),b.c_str()}},{{a.c_str(),b.c_str()}});
    assert(!memcmp(&old,&app.profile,sizeof old));
    for(Screen page:{Shop,Records,Over,Menu,Settings}){
        app.go(page);
        for(int i=0;i<app.rows();i++)assert(app.hit(app.rowX(i)+50,app.rowY(i)+10)==i);
    }
    app.go(Settings,3);app.action(Enter);assert(!app.profile.shake);
    app.go(Menu,2);app.action(Enter);assert(app.arcade);
    auto &e=app.endless;
    Point coin=e.gates[0].coins[0];
    assert(e.pickup(coin) && !e.pickup(coin));
    app.action(Restart);assert(!e.coins && !app.profile.balance);
    for(int i=0;i<1000 && !app.run.delay;i++)app.advance(16667,0);
    assert(app.run.delay && e.paid && app.profile.runs==1);
    app.action(Restart);
    for(int i=0;i<1500;i++){
        auto &g=e.gates[app.run.p.z>e.gates[0].z+10];
        float x=(g.center-app.run.p.x)*3.5f-app.run.vx*.32f;
        app.advance(16667,std::clamp(x,-1.f,1.f));
    }
    assert(!app.run.delay && e.coins>=6);
    for(int i=0;i<500 && app.screen==Play;i++)app.advance(16667,1);
    assert(app.screen==Over && e.newBest && app.profile.balance==e.coins);
    app.action(Down);app.action(Enter);assert(app.screen==Records);
    app.action(Back);assert(app.screen==Over);
    app.run.delay=1;app.profile.settle(e,app.run);
    assert(app.profile.runs==2 && app.profile.balance==e.coins);
    app.action(Back);app.action(Down);app.action(Enter);assert(app.screen==Shop);
    app.action(Right);app.choice=2;app.action(Enter);app.action(Enter);
    assert(app.profile.balance==e.coins-6 && app.profile.equipped[0]==1);
    assert(!app.profile.equip(10));
    assert(saves.save(app.profile));
    Player p=migrate(saves,legacy,legacy,{{a.c_str(),b.c_str()}},{{a.c_str(),b.c_str()}});
    assert(!memcmp(&p,&app.profile,sizeof p) && !memcmp(&old,&p,sizeof old));
    assert(p.board[0].points==e.score(app.run) && p.board[1].points>0);
    assert(p.equip(0) && p.equip(1) && p.balance==e.coins-6);
    p.balance=500;
    for(int i=0;i<skinCount;i++)assert(p.equip(i));
    p.owned[1]=63;p.equipped[1]=5; // Original 1.20 profile
    assert(saves.save(p));
    Player check=saves.load();assert(!memcmp(&p,&check,sizeof p));
    for(auto file:{a,b,c,d})remove(file.c_str());
    rmdir(dir);
    unsigned gates=0;
    for(int seed=1;seed<=128;seed++){
        app.seed=seed*7301;app.startEndless();
        auto &r=app.run;
        float speed=0;
        while(e.distance(r)<10000){
            Gate &g=e.gates[0];
            assert(g.count<=14 && g.prizes==1 && e.map.count<=112);
            assert(fabsf(g.center-e.gates[1].center)<=3.61f);
            assert(e.gates[1].z-g.z>=63.99f);
            float target=e.gates[r.p.z>g.z+10].center;
            float x=(target-r.p.x)*3.5f-r.vx*.32f;
            assert(e.thrust(r)>=speed && e.thrust(r)<=.961f);
            speed=e.thrust(r);
            if(seed<=64)app.advance(16667,std::clamp(x,-1.f,1.f));
            else{
                float error=target-r.p.x-r.vx*.139f;
                app.advance(100000,error>.75f?1:error<-.75f?-1:0);
            }
            assert(!r.delay && app.screen==Play);
        }
        assert(speed>.959f && r.vz>91 && (seed>64 || e.coins>(e.serial-5)/3));
        gates+=e.serial-5;
    }
    printf("Arcade passed: 128 routes of 10 km, %u gates, saves and shop OK\n",gates);
}
