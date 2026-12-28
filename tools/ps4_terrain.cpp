// Host-side baking uses exactly the same IntGrid and paint operations as PC.
#include "../ldtk.h"
#include "../room.h"
#include <cassert>
#include <cstdio>
static Nascente source, cached;
static unsigned before[width*height],after[width*height];
int main(int argc,char **argv){
    assert(Ruins::world().load(nullptr));
    auto &level=Ruins::level(Ruins::Spring);
    assert(source.load()&&source.prepare(level));
    const char *path=argc>1?argv[1]:"assets/terrain.bin";
    if(argc==1){
        int h[]={0x314e5354,source.ww,source.wh,source.runCount,source.wallPixels,source.originalGrid};
        auto f=fopen(path,"wb");
        assert(f&&fwrite(h,sizeof h,1,f)==1);
        assert(fwrite(source.runs,sizeof(Nascente::Run)*source.runCount,1,f)==1);
        assert(fwrite(source.walls,4*source.wallPixels,1,f)==1);
        assert(!fclose(f));
    }
    if(argc==3){assert(!cached.loadMasonry(level,path)&&!cached.walls&&!cached.runs);puts("Invalid cache rejected");return 0;}
    assert(cached.loadMasonry(level,path));
    assert(source.wallPixels==cached.wallPixels&&source.runCount==cached.runCount&&source.originalGrid==cached.originalGrid);
    assert(!memcmp(source.runs,cached.runs,source.runCount*sizeof(Nascente::Run)));
    assert(!memcmp(source.walls,cached.walls,source.wallPixels*4));
    int views=0;
    for(int y=0;y<=level.h;y+=480)for(int x=0;x<=level.w;x+=640){
        memset(before,0,sizeof before);memset(after,0,sizeof after);
        source.masonry({before,x,y,2.f/3});cached.masonry({after,x,y,2.f/3});
        assert(!memcmp(before,after,sizeof before));views++;
    }
    printf("%d views identical, %d spans, %d pixels, %zu bytes resident vs %d bytes full canvas\n",
        views,cached.runCount,cached.wallPixels,cached.runCount*sizeof(Nascente::Run)+4*cached.wallPixels,source.ww*source.wh*4);
}
