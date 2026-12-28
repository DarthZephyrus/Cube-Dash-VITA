"""Build the game's fallback draw path against a local Mesa pbuffer for layout checks."""
from pathlib import Path
import subprocess,tempfile,struct,zlib
src=Path('src/main.cpp').read_text()
draw=src[src.index('static App'):src.index('static void click')]
render=Path('src/render.h').read_text()
draw=draw.replace('#include "render.h"',render[render.index('struct Vertex'):])
draw=draw[:draw.index('    if(program){')]+'    {'+draw[draw.index('        // Retain diffuse'):]
header=r'''
#include "app.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
extern "C" {
void *eglGetDisplay(void*);
int eglInitialize(void*,int*,int*),eglBindAPI(int),eglChooseConfig(void*,int*,void**,int,int*);
void *eglCreatePbufferSurface(void*,void*,int*), *eglCreateContext(void*,void*,void*,int*);
int eglMakeCurrent(void*,void*,void*,void*);
void glBegin(unsigned),glEnd(),glColor4f(float,float,float,float),glClearColor(float,float,float,float);
void glEnable(unsigned),glDisable(unsigned),glMatrixMode(unsigned),glLoadIdentity(),glClear(unsigned);
void glFrustum(double,double,double,double,double,double),glOrtho(double,double,double,double,double,double);
void glVertex3f(float,float,float),glVertex2f(float,float),glReadPixels(int,int,int,int,int,int,void*);
}
enum {GL_DEPTH_TEST=0xB71,GL_PROJECTION=0x1701,GL_TRIANGLES=4,GL_QUADS=7,
      GL_COLOR_BUFFER_BIT=0x4000,GL_DEPTH_BUFFER_BIT=0x100,GL_FALSE=0};
#define glFrustumf glFrustum
#define glOrthof glOrtho
int vertices;
#define glVertex2f(x,y) (++vertices,glVertex2f(x,y))
#define glVertex3f(x,y,z) (++vertices,glVertex3f(x,y,z))
#define vglSwapBuffers(x) ((void)0)
'''
tail=r'''
int main(){
 void *display=eglGetDisplay(nullptr), *config;
 int opts[]={0x3033,1,0x3040,8,0x3025,16,0x3024,8,0x3038}, num;
 assert(eglInitialize(display,nullptr,nullptr) && eglBindAPI(0x30A2));
 assert(eglChooseConfig(display,opts,&config,1,&num)&&num);
 int attr[]={0x3057,960,0x3056,544,0x3038};
 auto surf=eglCreatePbufferSurface(display,config,attr);
 auto ctx=eglCreateContext(display,config,nullptr,nullptr);
 assert(eglMakeCurrent(display,surf,surf,ctx));
 static char img[544][960*3];
 int maxVertices=0;
 buildFont();
 battery=93;port=1;
 for(auto &v:app.profile.cleared)v=1;
 demoTime=.4f;
 for(int i=0;i<19;i++){
    app.profile.steering=i==8?2:0;
    app.mainMode=i<9 || i==10;
    for(int j=4;j<14;j++){
        app.profile.cleared[j]=i==1 && j>6?0:1;
        app.profile.distance[j]=i==1 && j>6?0:unsigned(levels[j].end.z-3);
    }
    app.run=Run(i==6?13:i==11?3:app.mainMode?6:0);
    Screen pages[]={Menu,Select,Settings,Controls,Play,Paused,Ending,Complete,Controls,Select,Select,Ending,Play,Shop,Shop,Over,Records,Paused,Play};
    app.go(pages[i],i==1?3:0);
    app.reveal=1;
    app.run.p.z=136;
    if(i>=12){
        app.startEndless();
        app.run.p.z=83;app.ticks=80;
        app.endless.coins=0;
        app.profile.balance=23;
        if(i==14){app.begin(4);app.run.p.z=112;app.run.p.x=-1.2f;pages[i]=Play;}
        if(i==13 || i==14){app.item=5;}
        if(i==15){
            app.run.delay=100;app.profile.settle(app.endless,app.run);
        }
        if(i==18)app.run.delay=81;
        app.go(pages[i],i==13?2:0);app.reveal=1;
    }
    vertices=0;draw();
    maxVertices=std::max(vertices,maxVertices);
    fprintf(stderr,"%d vertices %d bytes %d\n",i,vertices,vertices*88);
    glReadPixels(0,0,960,544,0x1907,0x1401,img);
    for(int j=543;j>=0;j--)fwrite(img[j],1,960*3,stdout);
 }
 assert(maxVertices*88<=640*1024);
}
'''
def chunk(t,d):return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
with tempfile.TemporaryDirectory() as temp:
 exe=temp+'/screen'
 subprocess.run(['g++','-Isrc','-O2','-std=c++17','-x','c++','-','-o',exe,'-l:libEGL.so.1','-l:libGL.so.1'],input=(header+draw+tail).encode(),check=True)
 p=subprocess.run([exe],env={'EGL_PLATFORM':'surfaceless','LIBGL_ALWAYS_SOFTWARE':'1','MESA_SHADER_CACHE_DISABLE':'true'},stdout=subprocess.PIPE)
 for i in range(len(p.stdout)//(544*2880)):
  data=p.stdout[i*544*2880:(i+1)*544*2880]
  Path('build/previews/screen%d.png'%i).write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',960,544,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(b'\0'+data[j:j+2880] for j in range(0,len(data),2880))))+chunk(b'IEND',b''))
 p.check_returncode()
 screens=[0,12,13,14,15,16,2,18]
 rows=[]
 for y in range(4*272):
  line=bytearray([0])
  for i in screens[y//272*2:y//272*2+2]:
   start=(544*i+2*(y%272))*2880
   for x in range(start,start+2880,6):line.extend(p.stdout[x:x+3])
  rows.append(line)
 Path('build/Arcade.png').write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',960,1088,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(rows)))+chunk(b'IEND',b''))
