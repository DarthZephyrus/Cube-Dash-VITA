// Camera-relative coordinates with Unity's positive forward axis.
static const char *vs=R"(
void main(float3 position, float3 normal, float4 surface,
          out float4 clipPos : POSITION, out float3 eyePos : TEXCOORD0,
          out float3 N : TEXCOORD1, out float4 material : TEXCOORD2) {
    eyePos=position;
    N=normal;
    material=surface;
    clipPos=float4(position.x*2.361111,position.y*4.166667,
                   position.z*1.00060018-0.60018005,position.z);
}
)";
static const char *fs=R"(
float4 main(float3 eyePos : TEXCOORD0, float3 N : TEXCOORD1,
            float4 material : TEXCOORD2, uniform float3 fogColor) {
    float3 L=float3(.321394,.766044,-.556670);
    float3 V=normalize(-eyePos);
    float3 H=normalize(V+L);
    float nl=saturate(dot(N,L));
    float grazing=1.0-saturate(dot(N,V));
    float edge=grazing*grazing;
    edge=edge*edge*grazing;
    float gloss=material.w;
    float spec=pow(saturate(dot(N,H)),4.0+28.0*gloss);
    float3 reflected=lerp(float3(.047,.043,.035),float3(.212,.227,.259),
                          saturate(.5+.5*reflect(-V,N).y));
    float3 lit=material.rgb+reflected*(.16+.6*edge*gloss)
               +float3(1,.95686,.83922)*nl*spec*(.035+.24*gloss);
    float visibility=exp2(-.000577078*eyePos.z*eyePos.z);
    return float4(lerp(fogColor,saturate(lit),visibility),1);
}
)";
static GLuint program;
static GLint fogLocation;
static GLuint compileStage(GLenum type,const char *src){
    GLuint id=glCreateShader(type);
    if(!id)return 0;
    glShaderSource(id,1,&src,nullptr);
    glCompileShader(id);
    GLint ok=0;
    glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if(!ok){glDeleteShader(id);return 0;}
    return id;
}
static void initLighting(){
    GLuint v=compileStage(GL_CG_VERTEX_SHADER_EXT,vs);
    GLuint f=compileStage(GL_CG_FRAGMENT_SHADER_EXT,fs);
    if(!v || !f)return;
    GLuint id=glCreateProgram();
    if(!id)return;
    glAttachShader(id,v);
    glAttachShader(id,f);
    glBindAttribLocation(id,0,"position");
    glBindAttribLocation(id,1,"normal");
    glBindAttribLocation(id,2,"surface");
    glLinkProgram(id);
    GLint ok=0;
    glGetProgramiv(id,GL_LINK_STATUS,&ok);
    if(ok){
        program=id;
        glUseProgram(id);
        fogLocation=glGetUniformLocation(id,"fogColor");
        glUseProgram(0);
    }
}
struct Vertex {Point pos,normal; Color color; float gloss;};
// 78 road strips with sides and up to 55 boxes with 6-sided shadow fans.
static Vertex mesh[8192];
static int count;
constexpr Point up={0,1,0},front={0,0,-1},leftN={-1,0,0},rightN={1,0,0};
static Vertex makeVertex(Point p,Point n,Color base,float sun,float gloss){
    // Directional light rotated (50,-30,0), with sky/equator fill.
    float diffuse=fmaxf(0,.321394f*n.x+.766044f*n.y-.55667f*n.z)*sun;
    Color fill=n.y>0?Color{.212,.227,.259}:Color{.114,.125,.133};
    Color c={base.r*(fill.r+diffuse),base.g*(fill.g+.95686f*diffuse),
             base.b*(fill.b+.83922f*diffuse)};
    return {{p.x-run.p.x,p.y-run.p.y-1,p.z-run.p.z+10},n,c,gloss};
}
static void triangle(Vertex a,Vertex b,Vertex c){
    mesh[count++]=a; mesh[count++]=b; mesh[count++]=c;
}
static void quad(Point a,Point b,Point c,Point d,Point n,Color color,float gloss=1){
    Vertex A=makeVertex(a,n,color,1,gloss),B=makeVertex(b,n,color,1,gloss);
    Vertex C=makeVertex(c,n,color,1,gloss),D=makeVertex(d,n,color,1,gloss);
    triangle(A,B,C);triangle(A,C,D);
}
static void shadow(float l,float r,float z,float e){
    // Project the top corners along the light ray onto the runway.
    const float dx=-.41955f,dz=.72668f;
    Point hull[]={{l,0,z},{r,0,z},{r,0,e},{r+dx,0,e+dz},{l+dx,0,e+dz},{l+dx,0,z+dz}};
    auto ground=[](float x,float depth,float sunlight){
        x=fmaxf(-7.5f,fminf(7.5f,x));
        return makeVertex({x,.504f,depth},up,roads[run.stage],sunlight,sunlight);
    };
    float cx=(l+r+dx)*.5f,cz=(z+e+dz)*.5f;
    Vertex center=ground(cx,cz,0),inner[6],outer[6];
    for(int i=0;i<6;i++){
        float x=hull[i].x,depth=hull[i].z;
        float sx=copysignf(.05f,x-cx),sz=copysignf(.05f,depth-cz);
        inner[i]=ground(x-sx,depth-sz,0);
        outer[i]=ground(x+sx,depth+sz,1);
    }
    for(int i=0;i<6;i++){
        int j=(i+1)%6;
        triangle(center,inner[i],inner[j]);
        triangle(inner[i],outer[i],outer[j]);
        triangle(inner[i],outer[j],inner[j]);
    }
}
constexpr Color paints[]={{1,0,0},{0,.82,.77},{.73,1,.03},{.1,.12,.23},{.71,.14,1},
    {.38,.87,1},{1,.42,.01},{1,.1,.48},{.1,1,.5},{.09,.29,1},{.22,.04,.48}};
static void cube(Point p,bool player){
    float w=player?.5f:1,l=p.x-w,r=p.x+w,t=p.y+.5f,b=p.y-.5f;
    float z=p.z-.5f,e=p.z+.5f,d=z-run.p.z+10;
    if(d<.4f || d>135)return;
    if(b>=.5f && d<150)shadow(l,r,z,e);
    Color color=player?paints[app.skin()]:Color{0,0,0};
    float gloss=player?1:0;
    quad({l,t,z},{r,t,z},{r,t,e},{l,t,e},up,color,gloss);
    quad({l,b,z},{r,b,z},{r,t,z},{l,t,z},front,color,gloss);
    if(run.p.x<l || run.p.x>r){
        float x=run.p.x<l?l:r;
        quad({x,b,z},{x,b,e},{x,t,e},{x,t,z},x==l?leftN:rightN,color,gloss);
    }
}
#include "effects.h"
static void world(bool preview){
    count=0;
    glEnable(GL_DEPTH_TEST);
    Color road=roads[run.stage];
    for(int i=0;i<=150;i+=2){
        float z=run.p.z-10+(i==0?.31f:float(i)),e=i==150?run.p.z+985:run.p.z-8+i;
        quad({-7.5,.5,z},{7.5,.5,z},{7.5,.5,e},{-7.5,.5,e},up,road);
        if(fabsf(run.p.x)>7.5f){
            float x=copysignf(7.5f,run.p.x);
            quad({x,-.5,z},{x,.5,z},{x,.5,e},{x,-.5,e},x<0?leftN:rightN,road);
        }
    }
    if(preview){
        // Loop the scenery behind the panel without ticking the live run.
        for(int i=0;i<10;i++){
            float z=i*16.f-8;
            cube({i%2?4.f:-4.f,1,z},false);
            if(i%2==0)cube({-1.8f,1,z},false);
        }
        avatar({run.p.x+1.1f,1,run.p.z+2.f},false);
        // Off-axis projection centers the vanishing point in the exposed pane.
        for(int i=0;i<count;i++)mesh[i].pos.x+=.138f*mesh[i].pos.z;
    }else{
        const Level &map=app.arcade?app.endless.map:levels[run.stage];
        for(int i=0;i<map.count;i++)cube(map.blocks[i],false);
        tokens();
        avatar(run.p,run.delay && !run.won);
    }
    if(program){
        glUseProgram(program);
        Color f=fogs[run.stage];
        glUniform3f(fogLocation,f.r,f.g,f.b);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),&mesh[0].pos);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),&mesh[0].normal);
        glVertexAttribPointer(2,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),&mesh[0].color);
        for(int i=0;i<3;i++)glEnableVertexAttribArray(i);
        glDrawArrays(GL_TRIANGLES,0,count);
        for(int i=0;i<3;i++)glDisableVertexAttribArray(i);
        glUseProgram(0);
    }else{
        // Retain diffuse lighting and shadows if custom shader compilation fails.
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glFrustumf(-.12706f,.12706f,-.072f,.072f,.3f,1000);
        glBegin(GL_TRIANGLES);
        for(int i=0;i<count;i++){
            const auto &v=mesh[i];
            tint(v.color,v.pos.z);
            glVertex3f(v.pos.x,v.pos.y,-v.pos.z);
        }
        glEnd();
    }
    glDisable(GL_DEPTH_TEST);
}
