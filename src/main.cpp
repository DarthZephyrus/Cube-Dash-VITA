#include <vitaGL.h>
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <cstdio>
#include <cstring>
#include "game.h"
#include "input.h"

static Run run(0);
enum Screen {Menu,Play,Paused,Controls,Credits,Ending};
static Screen screen=Menu;
static int choice;
struct Color {float r,g,b;};
constexpr Color fogs[]={{.698,.698,.698},{0,.575,.509},{.086,.443,.027},{.134,0,.557}};
constexpr Color roads[]={{.86,.86,.86},{0,1,.992},{0,1,.063},{.149,0,1}};
constexpr Color ink={.17,.18,.2}, white={1,1,1}, red={.68,.097,.087};
void tint(Color c,float d=0){
    Color f=fogs[run.stage];
    float a=expf(-.0004f*d*d);
    glColor4f(f.r+(c.r-f.r)*a,f.g+(c.g-f.g)*a,f.b+(c.b-f.b)*a,1);
}
#include "render.h"
static const unsigned char letters[][5]={
{126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
{127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
{0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
{127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
{62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
{63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
{3,4,120,4,3},{97,81,73,69,67},
{62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
{24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
{54,73,73,73,54},{6,73,73,41,30}};
void rect(int x,int y,int w,int h){
    glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);
}
void label(const char *s,int y,int size,Color color=ink){
    tint(color);
    int x=480-(int(strlen(s))*6-1)*size/2;
    for(;*s;s++,x+=6*size){
        if(*s==' ')continue;
        auto glyph=letters[*s>='A'?*s-'A':26+*s-'0'];
        for(int i=0;i<5;i++)
            for(int j=0;j<7;j++)
                if(glyph[i]&(1<<j))rect(x+i*size,y+j*size,size,size);
    }
}
const char *items[]={"PLAY","CONTROLS","CREDITS","EXIT","RESUME","MAIN MENU","EXIT"};
void draw(){
    glClearColor(.774,.774,.774,1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    if(screen==Play || screen==Paused) world();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrthof(0,960,544,0,-1,1);
    glBegin(GL_QUADS);
    if(screen==Play){
        char text[32];
        snprintf(text,sizeof text,"%.0f",run.p.z);
        label(text,28,6);
        if(run.won){
            snprintf(text,sizeof text,"LEVEL %d COMPLETE",run.stage+1);
            tint(white);rect(0,210,960,112);
            label(text,242,7);
        }
    }else{
        tint({0,1,.754});rect(0,0,960,544);
        if(screen==Menu || screen==Paused){
            label(screen==Menu?"WELCOME TO":"PAUSED",54,5);
            label("CUBE DASH",112,11,red);
            for(int i=0;i<(screen==Menu?4:3);i++){
                int y=230+i*61;
                tint(i==choice?red:white);
                rect(319,y,322,50);
                label(items[i+(screen==Menu?0:4)],y+11,4,i==choice?white:ink);
            }
            label("X  SELECT",497,3);
        }else{
            if(screen==Controls){
                label("CONTROLS",94,8,red);
                label("D PAD OR LEFT STICK TO STEER",220,4);
                label("START TO PAUSE",286,4);
            }else{
                label(screen==Ending?"THANKS FOR PLAYING":"CREDITS",120,7,red);
                label("CREATED BY ZEPHYR",250,5);
            }
            label("O  BACK",447,3);
        }
    }
    glEnd();
    vglSwapBuffers(GL_FALSE);
}
int main(){
    vglInitExtended(512*1024,960,544,8*1024*1024,SCE_GXM_MULTISAMPLE_NONE);
    vglWaitVblankStart(GL_TRUE);
    initLighting();
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    screen=Menu; choice=0;
    MenuInput input;
    draw();
    auto last=sceKernelGetProcessTimeWide();
    unsigned elapsed=0;
    bool done=false;
    while(!done){
        SceCtrlData pad={};
        int samples=sceCtrlPeekBufferPositive(0,&pad,1);
        unsigned press=input.sample(samples>0,pad.buttons);
        auto now=sceKernelGetProcessTimeWide();
        auto dt=now-last;
        last=now;
        if(screen==Play){
            if(press&SCE_CTRL_START){screen=Paused;choice=0;}
            else{
                float steer=(pad.lx-127.5f)/127.5f;
                steer=copysignf(fmaxf(0,(fabsf(steer)-.15f)/.85f),steer);
                if(pad.buttons&SCE_CTRL_LEFT)steer=-1;
                if(pad.buttons&SCE_CTRL_RIGHT)steer=1;
                elapsed+=dt>100000?100000:dt;
                while(elapsed>=10000){
                    elapsed-=10000;
                    if(run.tick(steer)){
                        int n=run.stage+int(run.won);
                        if(n==4){screen=Ending;choice=0;}
                        else run=Run(n);
                        elapsed=0;
                    }
                }
            }
        }else if(screen==Menu || screen==Paused){
            int count=screen==Menu?4:3;
            if(press&SCE_CTRL_DOWN)choice=(choice+1)%count;
            if(press&SCE_CTRL_UP)choice=(choice+count-1)%count;
            if(screen==Paused && (press&(SCE_CTRL_START|SCE_CTRL_CIRCLE)))screen=Play;
            else if(press&SCE_CTRL_CROSS){
                switch(choice+(screen==Menu?0:4)){
                    case 0:run=Run(0);elapsed=0;screen=Play;break;
                    case 1:screen=Controls;break;
                    case 2:screen=Credits;break;
                    case 4:screen=Play;break;
                    case 5:screen=Menu;choice=0;break;
                    default:done=true;
                }
            }
        }else if(press&(SCE_CTRL_CIRCLE|SCE_CTRL_CROSS))screen=Menu;
        draw();
    }
    return 0;
}
