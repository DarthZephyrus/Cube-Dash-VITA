// From the repository root run make artwork.
#include <algorithm>
#include <vector>
#include <cassert>
#include <cstdio>
#include <array>
using namespace std;
using RGB=array<unsigned char,3>;
extern "C" {
struct Image {
 void *opaque;
 unsigned version,width,height,format,flags,colormap_entries,warning_or_error;
 char message[64];
};
int png_image_begin_read_from_file(Image*,const char*);
int png_image_finish_read(Image*,void*,void*,int,void*);
int png_image_write_to_file(Image*,const char*,int,const void*,int,const void*);
}
void convert(const char*src,const char*dst,int w,int h){
 Image in={};
 in.version=1;
 assert(png_image_begin_read_from_file(&in,src));
 in.format=2;
 vector<RGB> input(in.width*in.height),output(w*h);
 assert(png_image_finish_read(&in,nullptr,input.data(),0,nullptr));
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
    int n=0,t[3]={};
    for(unsigned j=y*in.height/h;j<(y+1)*in.height/h;j++)
      for(unsigned i=x*in.width/w;i<(x+1)*in.width/w;i++){
        n++;
        for(int c=0;c<3;c++)t[c]+=input[j*in.width+i][c];
      }
    for(int c=0;c<3;c++)output[y*w+x][c]=t[c]/n;
 }
 vector<int> order(w*h);
 auto rgb=[&](int i){return output[i].data();};
 for(int i=0;i<w*h;i++)order[i]=i;
 vector<RGB> palette;
 vector<unsigned char> indices(w*h);
 auto split=[&](auto self,int a,int b,int depth)->void{
    int lo[]={255,255,255},hi[]={0,0,0},total[]={0,0,0};
    for(int i=a;i<b;i++)for(int c=0;c<3;c++){
        int x=rgb(order[i])[c];
        lo[c]=min(lo[c],x); hi[c]=max(hi[c],x); total[c]+=x;
    }
    int k=0;
    for(int c=1;c<3;c++)if(hi[c]-lo[c]>hi[k]-lo[k])k=c;
    if(depth && hi[k]>lo[k]){
        int center=(lo[k]+hi[k])/2;
        int m=partition(order.begin()+a,order.begin()+b,[&](int i){return rgb(i)[k]<=center;})-order.begin();
        self(self,a,m,depth-1);self(self,m,b,depth-1);
    }else{
        RGB color;
        for(int c=0;c<3;c++)color[c]=total[c]/(b-a);
        for(int i=a;i<b;i++)indices[order[i]]=palette.size();
        palette.push_back(color);
    }
 };
 split(split,0,w*h,8);
 Image out={};
 out.version=1;out.width=w;out.height=h;out.format=10;out.colormap_entries=palette.size();
 if(!png_image_write_to_file(&out,dst,0,indices.data(),w,palette.data()))puts(out.message);
}
int main(){
 convert("artwork/cube.png","sce_sys/icon0.png",128,128);
 convert("artwork/track.png","sce_sys/livearea/contents/bg.png",840,500);
 convert("artwork/gate.png","sce_sys/livearea/contents/startup.png",280,158);
 convert("artwork/poster.png","sce_sys/pic0.png",960,544);
}
