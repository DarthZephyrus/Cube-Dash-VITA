#pragma once
#include "game.h"
#include "profile.h"
static_assert(sizeof(levels)/sizeof(Level)==14);
enum Screen {Menu, Select, Settings, Controls, Play, Paused, Ending, Complete, Over, Records, Shop};
enum Action {None, Up, Down, Left, Right, Enter, Back, Start, Restart};
struct App {
    Run run{0};
    Player profile;
    Endless endless;
    bool arcade=false,fromOver=false;
    unsigned seed=1,ticks=0,flash=0;
    Cue cue=Cue::Silent;
    int item=0;
    unsigned taken=0, collected=0;
    int skin()const{return screen==Shop?item:profile.equipped[0];}
    void browse(int dir){
        int n=skinCount;
        item=(item+dir+n)%n;
    }
    void startEndless(){
        begin(0,true);
        arcade=true;
        endless.start(++seed);
    }
    Screen screen=Menu;
    int choice=0;
    unsigned elapsed=0;
    float reveal=0;
    bool dirty=false,exit=false,mainMode=true;
    int base()const{return mainMode?4:0;}
    int length()const{return mainMode?10:4;}
    int number()const{return run.stage-base()+1;}
    bool unlocked(int i)const{return !mainMode || i==0 || i==10 || profile.cleared[base()+i-1];}
    int frontier()const{
        int i=0;
        if(mainMode)while(i<9 && profile.cleared[4+i])i++;
        return i;
    }
    bool results()const{return screen==Complete || screen==Ending;}
    int rows()const{
        switch(screen){
            case Menu:return 7;
            case Settings:return 6;
            case Shop:return 4;
            case Over:return 3;
            case Select:return length()+1;
            case Paused:return arcade?3:4;
            case Complete:return 4;
            case Ending:return 3;
            case Play:return 0;
            default:return 1;
        }
    }
    int rowY(int i)const{
        if(screen==Select && mainMode)return i==10?466:102+(i%5)*71;
        if(results())return 357;
        if(screen==Controls || screen==Records)return 429;
        if(screen==Menu || screen==Settings)return 122+i*52;
        if(screen==Over)return 292+i*60;
        if(screen==Shop)return 197+i*65;
        return 126+i*60;
    }
    int rowX(int i)const{
        if(results())return (screen==Ending?150:38)+224*i;
        if(screen==Select && mainMode)return i==10?287:64+(i/5)*445;
        return 24;
    }
    int rowW()const{return results()?212:386;}
    int rowH()const{return screen==Menu || screen==Settings?46:results()?64:screen==Select && mainMode?59:51;}
    int hit(int x,int y)const{
        for(int i=0;i<rows();i++)
            if(x>=rowX(i) && x<rowX(i)+rowW() && y>=rowY(i) && y<rowY(i)+rowH())return i;
        return -1;
    }
    float steer(int lx,bool left,bool right)const{
        float x=(lx-127.5f)/127.5f;
        float dz=profile.deadzone/100.f;
        float s=profile.steering==1?0:copysignf(fmaxf(0,(fabsf(x)-dz)/(1-dz)),x);
        if(profile.steering!=2){
            if(left)s=-1;
            if(right)s=1;
        }
        return s;
    }
    void go(Screen next,int selected=0){
        screen=next;
        choice=selected;
        reveal=0;
    }
    void begin(int level,bool instant=false){
        arcade=false;ticks=flash=taken=collected=0;
        mainMode=level>=4;
        run=Run(level);
        elapsed=0;
        go(Play);
        if(instant)reveal=1;
    }
    unsigned distance()const{return unsigned(run.p.z+.5f);}
    float progress()const{
        return run.won?1:fminf(.999f,run.p.z/(levels[run.stage].end.z-3));
    }
    void advance(unsigned us,float steering){
        us=us>100000?100000:us;
        reveal=fminf(1,reveal+us/200000.f);
        if(screen!=Play)return;
        elapsed+=us;
        while(elapsed>=10000){
            elapsed-=10000;
            bool live=!run.delay;
            bool expired=arcade?run.tickMap(steering,endless.map,endless.thrust(run)):run.tick(steering);
            ticks++;
            if(flash)flash--;
            if(live && run.delay){
                cue=run.won?Cue::Finish:Cue::Crash;
                if(arcade){profile.settle(endless,run);dirty=true;}
            }
            if(arcade){
                if(expired){go(Over);break;}
                if(!run.delay){
                    endless.scroll(run);
                    if(endless.pickup(run.p)){cue=Cue::Coin;flash=16;}
                }
                continue;
            }
            if(mainMode && live && !run.delay){
                for(int i=0;i<3;i++){
                    if(!(taken&(1u<<i)) && touchesCoin(mainCoins[run.stage-4][i],run.p)){
                        taken|=1u<<i;
                        collected++;
                        cue=Cue::Coin;
                        flash=16;
                    }
                }
            }
            if(mainMode && live && run.won && collected){
                profile.balance+=collected;
                dirty=true;
            }
            if(run.won && !profile.cleared[run.stage]){
                profile.cleared[run.stage]=1;
                dirty=true;
            }
            if(expired || run.won){
                if(!run.won)begin(run.stage);
                else if(number()==length())go(Ending);
                else go(Complete);
                break;
            }
        }
    }
    void adjust(int dir){
        if(choice==3)profile.shake^=1;
        if(choice==0)profile.volume=(int(profile.volume)+4+dir)%4;
        if(choice==1)profile.steering=(int(profile.steering)+3+dir)%3;
        if(choice==2)profile.deadzone=5*((int(profile.deadzone)/5+5+dir)%6+1);
        dirty=true;
    }
    void leaveRun(int option){
        if(arcade){
            if(option==1)startEndless();
            else go(Menu,2);
            return;
        }
        if(option==1)begin(run.stage,true);
        else if(option==2)go(Select,number()-1);
        else go(Menu,mainMode?0:1);
    }
    void action(Action key){
        if(key==None)return;
        if((screen==Play || screen==Paused || screen==Over || results()) && key==Restart){
            leaveRun(1);return;
        }
        if(screen==Play){
            if(key==Start && !(arcade && run.delay))go(Paused);
            return;
        }
        if(results() && (key==Left || key==Right))key=key==Left?Up:Down;
        if(key==Up || key==Down){
            choice=(choice+rows()+(key==Down?1:-1))%rows();
            return;
        }
        if(key==Left || key==Right){
            if(screen==Settings && choice<4)adjust(key==Left?-1:1);
            if(screen==Shop)browse(key==Left?-1:1);
            if(screen==Select && mainMode && choice<10)choice=(choice+5)%10;
            return;
        }
        if(key==Back || (key==Start && screen==Paused)){
            if(screen==Paused){go(Play);reveal=1;}
            else if(results())leaveRun(2);
            else if(screen==Controls)go(Settings,4);
            else if(screen==Records && fromOver)go(Over,1);
            else if(screen==Over)go(Menu,2);
            else if(screen!=Menu)go(Menu,screen==Select?int(!mainMode):
                screen==Settings?5:screen==Records?4:3);
            return;
        }
        if(key!=Enter)return;
        switch(screen){
            case Menu:
                if(choice<2){mainMode=choice==0;go(Select,frontier());}
                else if(choice==2)startEndless();
                else if(choice==3){item=profile.equipped[0];go(Shop);}
                else if(choice==4){fromOver=false;go(Records);}
                else if(choice==5)go(Settings);
                else exit=true;
                break;
            case Select:
                if(choice==length())action(Back);
                else if(unlocked(choice))begin(base()+choice);
                break;
            case Settings:
                if(choice==5)action(Back);
                else if(choice==4)go(Controls);
                else adjust(1);
                break;
            case Over:
                if(!choice)startEndless();
                else if(choice==1){fromOver=true;go(Records);}
                else action(Back);
                break;
            case Shop:
                if(choice<2)browse(choice==0?-1:1);
                else if(choice==3)action(Back);
                else{
                    bool owned=profile.owned[0]&(1u<<item);
                    if(profile.equip(item)){
                        dirty=true;
                        if(!owned)cue=Cue::Purchase;
                    }
                }
                break;
            case Paused:
                if(choice==0)action(Back);
                else leaveRun(choice);
                break;
            case Complete:
                if(!choice){begin(run.stage+1);}
                else leaveRun(choice);
                break;
            case Ending:leaveRun(choice+1);break;
            default:action(Back);
        }
    }
};
