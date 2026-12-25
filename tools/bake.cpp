// Offline C++17 animation renderer. Only the PNG at rest is used as artwork.
// The game never needs libpng or the offline rig at runtime.
#include <png.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <array>
#include <cassert>
#include "../cycle.h"

using namespace std;
constexpr int N=1254;
constexpr double tau=6.283185307179586;
struct Point { int x,y; };
struct Color {
    float r=0,g=0,b=0,a=0;
    Color operator*(float f) const {return {r*f,g*f,b*f,a*f};}
    Color operator+(Color p) const {return {r+p.r,g+p.g,b+p.b,a+p.a};}
};
using Image=vector<Color>;
enum Part {Head, Ribbon, Arm, Rear, Mantle, Body, Count};
struct Layer {
    Image texture;
    int x0=N,y0=N,x1=0,y1=0;
    void bounds() {
        for(int j=0;j<N*N;++j) if(texture[j].a>0) {
            x0=min(x0,j%N); y0=min(y0,j/N); x1=max(x1,j%N); y1=max(y1,j/N);
        }
    }
};
Layer parts[Count];

// Trace internal seams only. All exterior coverage comes from the approved alpha.
#ifndef RIG_ONLY
constexpr int seamDepth=21;
#else
constexpr int seamDepth=48;
#endif
void separate(Image& src, Part id, vector<Point> path) {
    auto& dst=parts[id].texture;
    dst.resize(N*N);
    vector<unsigned char> cut(N*N);
    for(int y=0;y<N;y++){
        vector<double> edges;
        Point prev=path.back();
        for(auto p:path){
            if((p.y>y)!=(prev.y>y))
                edges.push_back(p.x+(y-p.y)*double(prev.x-p.x)/(prev.y-p.y));
            prev=p;
        }
        sort(edges.begin(),edges.end());
        for(size_t k=0;k<edges.size();k+=2)
            for(int x=ceil(edges[k]);x<edges[k+1];++x) {
                int j=y*N+x;
                dst[j]=src[j]; src[j]={}; cut[j]=1;
            }
    }
    // Continue the occluded material a short distance under the inked seam.
    // This padding is hidden in the bind pose and prevents gaps during rotation.
    const int delta[]={-N-1,-N,-N+1,-1,1,N-1,N,N+1};
    vector<int> edge;
    for(int j=N+1;j<N*N-N-1;++j) if(cut[j] && j%N>0 && j%N<N-1) {
        for(int d:delta) if(!cut[j+d]) { edge.push_back(j); cut[j]=2; break; }
    }
    for(int pass=0;pass<seamDepth;++pass) {
        for(int j:edge) {
            Color sum; float w=0;
            for(int d:delta) if(!cut[j+d]) {
                float k=(abs(d)==1 || abs(d)==N)?1.f:.45f;
                sum=sum+src[j+d]*k; w+=k;
            }
            src[j]=dst[j].a>.96f ? sum*(1.f/w) : Color{};
        }
        vector<int> next;
        for(int j:edge) {
            cut[j]=0;
            for(int d:delta) {
                int k=j+d;
                if(cut[k]==1 && k>N && k<N*N-N && k%N>0 && k%N<N-1){
                    cut[k]=2; next.push_back(k);
                }
            }
        }
        edge.swap(next);
    }
}
void rig(Image& art) {
    separate(art,Head,{{424,1},{1000,1},{1000,515},{791,516},{776,517},
        {751,535},{742,518},{726,499},{704,481},{677,467},{646,457},{613,451},{429,350}});
    separate(art,Ribbon,{{55,340},{445,340},{542,461},{532,484},{558,516},
        {545,531},{434,559},{340,504},{260,518},{80,584}});
    separate(art,Arm,{{597,698},{637,670},{664,655},{647,711},{631,753},{626,782},
        {631,811},{645,834},{647,850},{653,850},{697,819},{689,860},{699,883},
        {766,938},{820,987},{825,992},{844,1008},{852,1015},{881,1038},{1060,1205},{1026,1211},{823,1027},
        {758,984},{703,946},{673,925},{652,926},{626,956},{629,910},{625,889},
        {610,894},{589,881},{578,873},{567,858},{563,846},{532,832},
        {531,808},{548,804},{575,818},{581,813},{578,799},{585,783},{588,747},
        {584,733}});
    separate(art,Rear,{{65,616},{292,497},{430,554},{456,609},{508,611},
        {576,596},{649,581},{603,612},{548,650},{485,687},{424,722},
        {340,754},{270,764},{211,805},{171,833},{65,828}});
    separate(art,Mantle,{{67,842},{276,715},{345,703},{425,680},{491,657},
        {605,609},{711,555},{722,562},{675,622},{604,676},{541,740},
        {501,796},{476,853},{466,902},{464,951},{477,992},{444,958},
        {433,915},{423,897},{407,898},{378,911},{348,938},{325,978},
        {320,935},{321,883},{316,873},{302,868},{288,888},{251,916},{150,1032},{69,1027}});
    parts[Body].texture.swap(art);
    for(auto& p:parts) p.bounds();
}

struct Rotation {
    float c=1,s=0;
    Rotation()=default;
    Rotation(double a):c(cos(a)),s(sin(a)){}
};
struct Pose {
    // Neck, shoulder, planted legs, and the common fastening point of the cape.
    float x=744, y=561, dx=0,dy=0;
    array<Rotation,1152> joints;
    Pose(Part part,double t) {
        // Shorter inhalation and a longer, eased return to rest.
        auto breath=[](double u){return .5*(1-cos(u+.26*(1-cos(u))));};
        auto lift=[&](double lag){return breath(t-lag)-breath(-lag);};
        dx=1.25*lift(.07); dy=-8.7*lift(0);
        if(part==Head){
            x=745; y=511;
            dy=-8.1*lift(.08);
            joints.fill(Rotation(-.0036*lift(.26)));
            return;
        }
        if(part==Arm){
            x=645; y=688;
            dy=-6.4*lift(.17); dx=.95*lift(.14);
            joints.fill(Rotation(-.0065*lift(.35)));
            return;
        }
        // Successive links rotate about their local hinge. Cumulative angle
        // is tabulated by arc length, with delayed secondary motion at the hem.
        const double amp=part==Ribbon?.039:part==Rear?.030:part==Mantle?.020:.014;
        const double lag=part==Ribbon?.38:part==Rear?.88:part==Mantle?1.46:1.96;
        double vx=0,vy=0;
        for(size_t i=1;i<joints.size();++i){
            double u=min(1.,max(0.,(i-100.)/490.));
            double phase=lag+u*1.8;
            if(part==Rear) phase+=.58*(1.-clamp((i-395.)/145.,0.,1.));
            auto drive=[&](double w){return sin(w-phase)+.20*sin(2*w-1.6*phase+.7);};
            double strength=part==Rear?.020+.023*clamp((i-395.)/140.,0.,1.):amp;
            double angle=strength*u*(2-u)*(drive(t)-drive(0));
            vx+=cos(angle);vy+=sin(angle);
            joints[i]=Rotation(atan2(vy,vx));
        }
    }
};

// Cubic filtered sampling, one pass from the original each time, in premultiplied RGBA.
inline Color cubic(Color a,Color b,Color c,Color d,float t){
    float u=1-t;
    return (b*(1+2*t)+a*(-.5f*t)+c*(.5f*t))*(u*u)+(c*(1+2*u)+d*(-.5f*u)+b*(.5f*u))*(t*t);
}
inline Color sample(const Image& layer,float x,float y) {
    int ix=floorf(x), iy=floorf(y);
    if(ix<1 || iy<1 || ix>=N-2 || iy>=N-2) return {};
    auto row=[&](int j){
        auto p=&layer[j*N+ix];
        return cubic(p[-1],p[0],p[1],p[2],x-ix);
    };
    return cubic(row(iy-1),row(iy),row(iy+1),row(iy+2),y-iy);
}
void composite(Image& out,Part id,double phase) {
    const auto& layer=parts[id];
    Pose p(id,phase);
    const Pose outer(Mantle,phase);
    for(int y=max(0,layer.y0-60);y<=min(N-1,layer.y1+60);++y)
    for(int x=max(0,layer.x0-60);x<=min(N-1,layer.x1+60);++x){
        float u=x-p.x-p.dx, v=y-p.y-p.dy;
        float r=sqrtf(u*u+v*v);
        int i=int(r);
        const auto& a=p.joints[i];const auto& b=p.joints[i+1];
        float c=a.c+(b.c-a.c)*(r-i),s=a.s+(b.s-a.s)*(r-i);
        float px=p.x+c*u+s*v,py=p.y-s*u+c*v;
        auto smooth=[](float x){x=clamp(x,0.f,1.f);return x*x*(3-2*x);};
        // The two shins and their contact with the lining are anchored in world space.
        if(id==Body && y>895 && x>463 && x<809) {
            float contact=smooth((y-895)/111.f)*smooth((x-463)/106.f)*smooth((809-x)/44.f);
            if(y>=1110 && x>=540 && x<=799) contact=1.f;
            px+=(x-px)*contact;py+=(y-py)*contact;
        }
        // The fold on the left is stitched to the underside near its notch.
        if(id==Body && x<420 && y>761 && y<985){
            float dist=hypotf(x-307,y-870);
            if(dist<108) {
                auto rot=outer.joints[i];
                float w=smooth((108-dist)/81);
                px+=(p.x+rot.c*u+rot.s*v-px)*w;
                py+=(p.y-rot.s*u+rot.c*v-py)*w;
            }
        }
        Color col=sample(layer.texture,px,py);
        if(col.a<=0) continue;
        if(col.a>1) col=col*(1/col.a);
        auto& dest=out[y*N+x];
        dest=col+dest*(1-col.a);
    }
}
#ifndef RIG_ONLY
int main(int argc,char**argv) {
    if(argc!=5){fprintf(stderr,"bake source.png output_dir first last\n");return 1;}
    png_image file{}; file.version=PNG_IMAGE_VERSION;
    if(!png_image_begin_read_from_file(&file,argv[1]) || file.width!=N || file.height!=N) return 2;
    file.format=PNG_FORMAT_RGBA;
    vector<unsigned char> raw(4*N*N);
    if(!png_image_finish_read(&file,nullptr,raw.data(),0,nullptr))return 3;
    Image art(N*N);
    for(int i=0;i<N*N;i++){
        auto p=&raw[4*i]; float a=p[3]>245?1.f:p[3]/255.f;
        if(p[3]>2)art[i]={p[0]*a,p[1]*a,p[2]*a,a};
    }
    rig(art);
    // Default PNG compression for the lossless distribution.
    for(int k=atoi(argv[3]);k<=atoi(argv[4]);k++){
        Image frame(N*N);
        for(int j=Count-1;j>=0;--j)composite(frame,Part(j),tau*k/frames);
        for(int i=0;i<N*N;i++){
            auto col=frame[i]; auto p=&raw[i*4];
            p[3]=clamp(int(col.a*255+.5f),0,255);
            auto channel=[&](float v){return p[3]?clamp(int(v/col.a+.5f),0,255):0;};
            p[0]=channel(col.r);p[1]=channel(col.g);p[2]=channel(col.b);
        }
        char path[512]; snprintf(path,sizeof(path),"%s/idle_%02d.png",argv[2],k);
        if(!png_image_write_to_file(&file,path,0,raw.data(),0,nullptr))return 4;
    }
}
#endif
