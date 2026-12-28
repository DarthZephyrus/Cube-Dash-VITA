#pragma once
#include "game.h"
#include "profile.h"
constexpr const char *names[]={"LEVEL 01","LEVEL 02","LEVEL 03","LEVEL 04",
#include "names.inc"
};
static_assert(sizeof(levels)/sizeof(Level)==14);
enum Screen {Menu, Select, Settings, Help, Play, Paused, Ending, Complete, Quit};
enum Action {None, Up, Down, Left, Right, Enter, Back, Start, Restart};
struct App {
    Run run{0};
    Profile profile;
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
            case Menu:return 4;
            case Settings:return 5;
            case Select:return length()+1;
            case Paused:case Complete:return 4;
            case Ending:return 3;
            case Quit:return 2;
            case Play:return 0;
            default:return 1;
        }
    }
    int rowY(int i)const{
        if(screen==Select && mainMode)return i==10?466:102+(i%5)*71;
        if(results())return 357;
        if(screen==Help)return 429;
        return 126+i*60;
    }
    int rowX(int i)const{
        if(results())return (screen==Ending?150:38)+224*i;
        if(screen==Select && mainMode)return i==10?287:64+(i/5)*445;
        return 24;
    }
    int rowW()const{return results()?212:386;}
    int rowH()const{return results()?64:screen==Select && mainMode?59:51;}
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
            bool expired=run.tick(steering);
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
        if(choice==0)profile.volume=(int(profile.volume)+4+dir)%4;
        if(choice==1)profile.steering=(int(profile.steering)+3+dir)%3;
        if(choice==2)profile.deadzone=5*((int(profile.deadzone)/5+5+dir)%6+1);
        dirty=true;
    }
    void leaveRun(int option){
        if(option==1)begin(run.stage,true);
        else if(option==2)go(Select,number()-1);
        else go(Menu,mainMode?0:1);
    }
    void action(Action key){
        if(key==None)return;
        if((screen==Play || screen==Paused || results()) && key==Restart){
            leaveRun(1);return;
        }
        if(screen==Play){
            if(key==Start)go(Paused);
            return;
        }
        if(results() && (key==Left || key==Right))key=key==Left?Up:Down;
        if(key==Up || key==Down){
            choice=(choice+rows()+(key==Down?1:-1))%rows();
            return;
        }
        if(key==Left || key==Right){
            if(screen==Settings && choice<3)adjust(key==Left?-1:1);
            if(screen==Select && mainMode && choice<10)choice=(choice+5)%10;
            return;
        }
        if(key==Back || (key==Start && screen==Paused)){
            if(screen==Paused){go(Play);reveal=1;}
            else if(results())leaveRun(2);
            else if(screen==Help)go(Settings,3);
            else if(screen!=Menu)go(Menu,screen==Select?int(!mainMode):
                screen==Settings?2:3);
            return;
        }
        if(key!=Enter)return;
        switch(screen){
            case Menu:
                if(choice<2){mainMode=choice==0;go(Select,frontier());}
                else go(choice==2?Settings:Quit);
                break;
            case Select:
                if(choice==length())action(Back);
                else if(unlocked(choice))begin(base()+choice);
                break;
            if(choice==0)mainMode=!mainMode;else action(Back);break;
            case Settings:
                if(choice==4)action(Back);
                else if(choice==3)go(Help);
                else adjust(1);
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
            case Quit:if(choice==1)exit=true;else action(Back);break;
            default:action(Back);
        }
    }
};
