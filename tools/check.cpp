#include <png.h>
#include <vector>
#include <cassert>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include "../cycle.h"
using namespace std;
constexpr int n=1254;
using Buffer=vector<unsigned char>;
Buffer readFrame(unsigned index) {
    char path[80];snprintf(path,sizeof(path),"assets/idle/idle_%02u.png",index);
    png_image p{};p.version=PNG_IMAGE_VERSION;
    if(!png_image_begin_read_from_file(&p,path) || p.width!=n || p.height!=n ||
       p.format!=PNG_FORMAT_RGBA) throw "Expected 1254x1254 RGBA";
    Buffer data(n*n*4);
    if(!png_image_finish_read(&p,nullptr,data.data(),0,nullptr))throw "PNG decode failed";
    return data;
}
int main() try {
    auto first=readFrame(0),last=first;
    vector<long long> diff;
    int top=n,base=0,left=n,right=0;
    for(unsigned k=1;k<=frames;++k){
        auto data=k==frames?first:readFrame(frameAt(k));
        for(int y=1120;y<n;y++){
            if(memcmp(&first[4*(y*n+546)],&data[4*(y*n+546)],250*4)!=0)
                {fprintf(stderr,"k=%d y=%d ",k,y);throw "Foot motion";}
        }
        long long energy=0;
        for(int i=0;i<n*n;++i) {
            const int j=i*4;
            int a=data[j+3],b=last[j+3];
            if(a>10){
                top=min(top,i/n);base=max(base,i/n);left=min(left,i%n);right=max(right,i%n);
            }
            energy+=255*abs(a-b);
            for(int c=0;c<3;++c) energy+=abs(a*data[j+c]-b*last[j+c]);
        }
        diff.push_back(energy);
        last.swap(data);
    }
    auto seam=diff.back(); sort(diff.begin(),diff.end());
    printf("Frame count %u. Foot RGBA invariant. Bounds x=%d..%d y=%d..%d\n",frames,left,right,top,base);
    printf("Change (premultiplied L1) min=%lld median=%lld max=%lld seam=%lld\n",
           diff[0],diff[frames/2],diff.back(),seam);
    if(!diff[0] || seam>diff[frames-2]*1.1 || top<=0 || base>=n-1 || left<=0 || right>=n-1)return 1;
}
 catch(const char* msg) {fprintf(stderr,"%s\n",msg);return 1;}
