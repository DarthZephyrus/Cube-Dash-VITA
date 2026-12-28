#include <vitaGL.h>
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <cstdio>
#include <cstring>
#include "game.h"
#include "input.h"

#include "app.h"
#include <psp2/touch.h>
#include <psp2/power.h>
#include <psp2/audioout.h>
#include <psp2/io/stat.h>

static App app;
static Store store{{"ux0:data/CubeDash113/a.dat","ux0:data/CubeDash113/b.dat"}};
static Run run(0); // Render snapshot only.
static float demoTime;
static int battery=-1,port=-1;
struct Color {float r,g,b;};
constexpr Color fogs[]={{.698,.698,.698},{0,.575,.509},{.086,.443,.027},{.134,0,.557},
    {.65,.46,.30},{0,.42,.46},{.22,.45,.29},{.43,.31,.61},{.15,.36,.56},
    {.64,.30,.18},{.36,.32,.59},{.05,.37,.32},{.55,.14,.20},{.16,.16,.35}};
constexpr Color roads[]={{.86,.86,.86},{0,1,.992},{0,1,.063},{.149,0,1},
    {1,.84,.55},{.1,.88,.91},{.53,.89,.44},{.78,.57,1},{.54,.82,1},
    {1,.57,.31},{.99,.66,.85},{.13,.85,.65},{1,.38,.35},{.63,.66,1}};
constexpr Color ink={.17,.18,.2}, white={1,1,1}, red={.86,.13,.035}, paper={1,.947,.82}, teal={0,.34,.32};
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
// Merge adjacent lit pixels once so labels fit the shared immediate-mode pool.
struct Glyph {
    struct Block{unsigned char x,y,w,h;};
    Block blocks[35];
    int count=0;
};
static Glyph glyphs[36];
static void buildFont(){
    for(int k=0;k<36;k++){
        unsigned char cols[5];
        memcpy(cols,letters[k],5);
        Glyph &g=glyphs[k];
        for(int j=0;j<7;j++)for(int i=0;i<5;i++){
            if(!(cols[i]&(1<<j)))continue;
            int w=1,h=1;
            while(i+w<5 && (cols[i+w]&(1<<j)))w++;
            while(j+h<7){
                int used=0;
                while(used<w && (cols[i+used]&(1<<(j+h))))used++;
                if(used<w)break;
                h++;
            }
            for(int c=i;c<i+w;c++)cols[c]&=~(((1<<h)-1)<<j);
            g.blocks[g.count++]={(unsigned char)i,(unsigned char)j,(unsigned char)w,(unsigned char)h};
        }
    }
}
static int width(const char *s,int size){return (int(strlen(s))*6-1)*size;}
static void text(const char *s,int x,int y,int size,Color c){
    tint(c);
    for(;*s;s++,x+=6*size){
        if(*s==' ' )continue;
        if(*s=='!'){rect(x+size*2,y,size,size*5);rect(x+size*2,y+size*6,size,size);continue;}
        if(*s=='.'){rect(x+size*2,y+6*size,size,size);continue;}
        if(*s=='%'){
            rect(x,y,size,size);rect(x+4*size,y+6*size,size,size);
            for(int i=0;i<5;i++)rect(x+i*size,y+(5-i)*size,size,size);
            continue;
        }
        int k=*s>='A' && *s<='Z'?*s-'A':*s>='0' && *s<='9'?26+*s-'0':-1;
        if(k<0)continue;
        const auto &g=glyphs[k];
        for(int i=0;i<g.count;i++){
            auto b=g.blocks[i];
            rect(x+b.x*size,y+b.y*size,b.w*size,b.h*size);
        }
    }
}
static void box(int x,int y,int w,int h,Color c){
    tint(c);rect(x,y,w,h);
}
static void center(const char *s,int y,int size,Color c){
    text(s,480-width(s,size)/2,y,size,c);
}
static void rightText(const char *s,int right,int y,int size,Color c){
    text(s,right-width(s,size),y,size,c);
}
static void campaignGrid(){
    box(0,0,960,544,paper);
    text("MAIN MODE",64,31,6,ink);
    char buf[48];
    unsigned cleared=0;
    for(int i=4;i<14;i++)cleared+=app.profile.cleared[i]!=0;
    snprintf(buf,sizeof buf,"%02u OF 10 CLEAR",cleared);
    rightText(buf,895,43,3,teal);
    box(64,84,831,3,ink);
    for(int i=0;i<=10;i++){
        int x=app.rowX(i),y=app.rowY(i);
        bool active=app.choice==i;
        bool locked=!app.unlocked(i);
        bool clearedLevel=i<10?app.profile.cleared[i+4]:0;
        Color fg=active?paper:ink;
        box(x,y,386,59,active?ink:Color{.94f,.875f,.75f});
        if(active)box(x,y,7,59,red);
        if(i==10){center("BACK",y+19,3,fg);continue;}
        snprintf(buf,sizeof buf,"%02d",i+1);
        text(buf,x+18,y+18,3,active?paper:teal);
        text(names[i+4],x+69,y+8,3,fg);
        if(clearedLevel)strcpy(buf,"CLEAR");
        else if(locked)snprintf(buf,sizeof buf,"LOCKED    CLEAR %02d",i);
        else strcpy(buf,"OPEN");
        text(buf,x+69,y+37,2,active?paper:teal);
        if(clearedLevel)box(x+365,y+13,10,32,active?paper:teal);
    }
    if(store.error)text("SAVE FAILED",40,489,2,red);
}
static void results(){
    const bool final=app.screen==Ending;
    box(0,0,960,544,paper);
    // Three flat faces, matching the red player cube.
    auto face=[](Color c,int x,int y,int dx,int dy,int ex,int ey){
        tint(c);
        glVertex2f(x,y);glVertex2f(x+dx,y+dy);
        glVertex2f(x+dx+ex,y+dy+ey);glVertex2f(x+ex,y+ey);
    };
    face({1,.35,.19},480,72,43,17,-43,17);
    face(red,437,89,43,17,0,47);
    face({.57,.08,.03},480,106,43,-17,0,47);
    center(final?"CAMPAIGN COMPLETE!":"LEVEL COMPLETE!",193,7,ink);
    char label[48];
    if(final)strcpy(label,app.mainMode?"MAIN MODE    WELL DONE!":"CLASSIC MODE    WELL DONE!");
    else if(app.mainMode)snprintf(label,sizeof label,"%02d    %s",app.number(),names[app.run.stage]);
    else snprintf(label,sizeof label,"CLASSIC    LEVEL %02d",app.number());
    center(label,270,3,teal);
    const char *items[]={"NEXT LEVEL","RETRY LEVEL","LEVELS","MAIN MENU"};
    for(int i=0;i<app.rows();i++){
        int x=app.rowX(i),y=app.rowY(i);
        bool selected=i==app.choice;
        box(x,y,app.rowW(),app.rowH(),selected?ink:Color{.94,.875,.75});
        if(selected)box(x,y+58,app.rowW(),6,red);
        const char *item=items[i+int(final)];
        text(item,x+(app.rowW()-width(item,3))/2,y+19,3,selected?paper:ink);
    }
    if(store.error)center("SAVE FAILED",465,2,red);
}
static void panel(){
    if(app.screen==Select && app.mainMode){campaignGrid();return;}
    if(app.results()){results();return;}
    const char *titles[]={"CUBEDASH","LEVELS","SETTINGS","HOW TO","", "PAUSED","FINISH","CLEAR","EXIT"};
    const char *menu[]={"PLAY","CLASSIC MODE","SETTINGS","EXIT"};
    const char *settings[]={"MENU SOUND","STEERING","DEAD ZONE","HOW TO PLAY","BACK"};
    const char *sounds[]={"OFF","LOW","MED","HIGH"};
    const char *inputs[]={"BOTH","D PAD","STICK"};
    const char *pause[]={"RESUME","RESTART","LEVEL SELECT","MAIN MENU"};
    const char *help[]={"D PAD OR STICK TO STEER","DODGE THE BLACK BLOCKS",
        "STAY ON THE TRACK","START TO PAUSE","TRIANGLE TO RESTART"};
    const auto &p=app.profile;
    char buf[48];
    box(0,0,432,544,paper);
    box(432,0,5,544,ink);
    box(28,24,40,6,red);box(76,24,18,6,red);
    text(app.screen==Select?"CLASSIC MODE":app.screen==Paused?(app.mainMode?"MAIN":"CLASSIC"):"CUBE DASH",108,20,2,teal);
    if(app.screen==Paused){
        if(battery>=0 && battery<=100){
            snprintf(buf,sizeof buf,"%d%%",battery);
            rightText(buf,359,20,2,ink);
            box(368,19,32,16,ink);box(400,23,3,8,ink);
            box(371,22,26,10,paper);box(371,22,26*battery/100,10,battery<=15?red:teal);
        }else rightText("NO BATTERY DATA",404,20,2,ink);
    }else rightText("V1.1.3",404,20,2,ink);
    text(titles[app.screen],28,49,7,ink);
    box(28,111,376,2,ink);
    for(int i=0;i<app.rows();i++){
        int y=app.rowY(i);
        bool selected=i==app.choice;
        Color fg=selected?paper:ink;
        if(selected){box(24,y,386,51,ink);box(24,y,7,51,red);}
        const char *name="BACK", *value=nullptr;
        char row[24];
        switch(app.screen){
            case Menu:name=menu[i];if(!i)value="MAIN MODE";break;
            case Select:
                if(i<4){
                    snprintf(row,sizeof row,"LEVEL 0%d",i+1);
                    name=row;
                    if(p.cleared[i])value="CLEAR";
                }
                break;
            case Settings:
                name=settings[i];
                if(i==0)value=port<0?"N A":sounds[p.volume];
                if(i==1)value=inputs[p.steering];
                if(i==2){snprintf(buf,sizeof buf,"%u%%",p.deadzone);value=buf;}
                break;
            case Paused:name=pause[i];break;
            case Quit:name=i?"EXIT GAME":"CANCEL";break;

            default:break;
        }
        text(name,46,y+15,3,fg);
        if(value)rightText(value,390,y+15,3,selected?paper:teal);
    }
    if(app.screen==Help){
        for(int i=0;i<5;i++)text(help[i],28,146+36*i,2,ink);
        text("CLEAR LEVELS TO UNLOCK MORE",28,335,2,teal);
        text("CREATED BY ZEPHYR",28,397,2,ink);
    }else if(app.screen==Settings){
        text("LEFT OR RIGHT TO CHANGE",28,438,2,teal);
        text("TAP A ROW TO CYCLE",28,465,2,teal);
    }else if(app.screen==Select){
        text("CONTINUE FROM ANY LEVEL",28,448,2,teal);
    }else if(app.screen==Paused){
        snprintf(buf,sizeof buf,"LEVEL %02d    %u M",app.number(),app.distance());
        text(buf,28,399,3,teal);
    }
    box(28,493,376,2,ink);
    text(store.error?"SAVE FAILED":app.screen==Menu?"X SELECT    OR TAP A ROW":"X SELECT    O BACK",28,511,2,store.error?red:ink);
}
static void hud(){
    char buf[40];
    box(0,0,960,7,ink);
    box(0,0,int(960*app.progress()),7,red);
    snprintf(buf,sizeof buf,"LEVEL %02d",app.number());
    text(buf,24,29,3,ink);
    snprintf(buf,sizeof buf,"%u",app.distance());
    center(buf,25,5,ink);
    snprintf(buf,sizeof buf,"%u%%",int(100*app.progress()));
    rightText(buf,936,29,3,ink);
}
static void draw(){
    bool preview=app.screen!=Play && app.screen!=Paused;
    if(preview){
        run=Run(0);
        run.p={-.6f+.65f*sinf(demoTime*1.3f),1.68f,fmodf(demoTime*12,32)};
        glClearColor(.015f,.365f,.35f,1);
    }else{
        run=app.run;
        glClearColor(.774,.774,.774,1);
    }
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    bool full=app.results() || (app.screen==Select && app.mainMode);
    if(!full)world(preview);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrthof(0,960,544,0,-1,1);
    glBegin(GL_QUADS);
    if(preview && !full && app.screen!=Ending){
        // Striped paper sun above the menu runway.
        for(int y=-72;y<60;y++){
            if(y>6 && (y+2)%12<2+y/16)continue;
            int r=int(sqrtf(float(72*72-y*y)));
            box(708-r,154+y,2*r,1,paper);
        }
        box(501,227,220,2,paper);
        box(648,235,214,2,paper);
    }
    if(app.screen==Play){if(!app.run.won)hud();}else panel();
    if(app.reveal<1){
        float t=app.reveal;
        int x=int((preview && !full?437:960)*t*t*(3-2*t));
        box(x,0,(preview && !full?437:960)-x,544,ink);
        box(x,0,5,544,red);
    }
    glEnd();
    vglSwapBuffers(GL_FALSE);
}

static void click(){
    // Short original noise burst with a decaying envelope. No audio asset or thread.
    if(port<0 || !app.profile.volume || sceAudioOutGetRestSample(port)>0)return;
    static short pcm[512];
    unsigned noise=3151;
    for(int i=0;i<512;i++){
        noise=noise*1664525u+1013904223u;
        int v=int(noise>>24)-128;
        pcm[i]=short(v*int(app.profile.volume)*(512-i)*(512-i)/16384);
    }
    sceAudioOutOutput(port,pcm);
}
static Action button(unsigned press){
    if(press&SCE_CTRL_TRIANGLE)return Restart;
    if(press&SCE_CTRL_START)return Start;
    if(press&SCE_CTRL_CIRCLE)return Back;
    if(press&SCE_CTRL_CROSS)return Enter;
    if(press&SCE_CTRL_UP)return Up;
    if(press&SCE_CTRL_DOWN)return Down;
    if(press&SCE_CTRL_LEFT)return Left;
    if(press&SCE_CTRL_RIGHT)return Right;
    return None;
}
static SceTouchPanelInfo panelInfo;
static bool touchReady=false;
static int tap(){
    SceTouchData data={};
    if(sceTouchPeek(SCE_TOUCH_PORT_FRONT,&data,1)<=0)return -1;
    if(!data.reportNum){touchReady=true;return -1;}
    if(!touchReady)return -1;
    touchReady=false;
    if(data.reportNum!=1 || app.reveal<.7f)return -1;
    auto &p=data.report[0];
    int x=(p.x-panelInfo.minAaX)*960/(1+panelInfo.maxAaX-panelInfo.minAaX);
    int y=(p.y-panelInfo.minAaY)*544/(1+panelInfo.maxAaY-panelInfo.minAaY);
    return app.hit(x,y);
}
int main(){
    sceIoMkdir("ux0:data",0777);
    sceIoMkdir("ux0:data/CubeDash113",0777);
    app.profile=loadProfile(store,Files<4>{{"ux0:data/CubeDash110/a.dat","ux0:data/CubeDash110/b.dat"}});
    vglInitExtended(640*1024,960,544,8*1024*1024,SCE_GXM_MULTISAMPLE_NONE);
    vglWaitVblankStart(GL_TRUE);
    initLighting();
    buildFont();
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    if(sceTouchGetPanelInfo(SCE_TOUCH_PORT_FRONT,&panelInfo)<0 || panelInfo.maxAaX<=panelInfo.minAaX ||
       panelInfo.maxAaY<=panelInfo.minAaY){
        panelInfo={};panelInfo.maxAaX=1919;panelInfo.maxAaY=1087;
    }
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT,SCE_TOUCH_SAMPLING_STATE_START);
    port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN,512,48000,SCE_AUDIO_OUT_MODE_MONO);
    MenuInput input;
    draw();
    auto last=sceKernelGetProcessTimeWide();
    auto nextBattery=last;
    unsigned saveWait=0;
    while(!app.exit){
        auto now=sceKernelGetProcessTimeWide();
        unsigned dt=now-last>100000?100000:unsigned(now-last);
        last=now;
        SceCtrlData pad={};
        int samples=sceCtrlPeekBufferPositive(0,&pad,1);
        Action key=button(input.sample(samples>0,pad.buttons));
        int row=tap();
        Screen old=app.screen;
        if(row>=0 && key==None && input.neutralFrames>=3){
            app.choice=row;key=Enter;
        }
        app.action(key);
        if(key!=None && old!=Play && key!=Restart)click();
        float s=samples>0?app.steer(pad.lx,pad.buttons&SCE_CTRL_LEFT,pad.buttons&SCE_CTRL_RIGHT):0;
        app.advance(app.screen!=old || key==Restart?0:dt,s);
        if(app.screen==Paused){
            if(old!=Paused || now>=nextBattery){
                battery=scePowerGetBatteryLifePercent();
                nextBattery=now+10000000;
            }
        }else if(app.screen!=Play)demoTime=fmodf(demoTime+dt*.000001f,320.f);
        if(app.dirty && (!saveWait || app.exit || app.screen!=old)){
            if(store.save(app.profile))app.dirty=false;
            saveWait=store.error?2000000:0;
        }
        saveWait=saveWait>dt?saveWait-dt:0;
        draw();
    }
    if(port>=0)sceAudioOutReleasePort(port);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT,SCE_TOUCH_SAMPLING_STATE_STOP);
    return 0;
}
