#ifdef NDEBUG
#error This test requires assertions.
#endif
// Offline render audit. Pass an existing directory to retain 480x270 PPM
// thumbnails, indexed by site, world coordinates and progression flags.
#define REGION_AUDIT
#include "../ldtk.h"
#include "../room.h"
#include "ruins_route.h"
#include <chrono>
#include <cstdlib>
#include <cstdio>
#include <set>
#include <tuple>

static Room roomRenderer;
static unsigned frame[width * height];

static void thumbnail(const char *dir, int site, int x, int y, int flags, bool boss) {
    char path[1024];
    int n = snprintf(path, sizeof path, "%s/%c-%04d-%04d-%04x%s.ppm", dir, 'A'+site, x, y, flags,
                     boss ? "-boss" : "");
    assert(n > 0 && n < int(sizeof path));
    auto out = fopen(path, "wb");
    assert(out);
    fprintf(out, "P6\n%d %d\n255\n", width/4, height/4);
    for (int j = 0; j < height; j += 4)
        for (int i = 0; i < width; i += 4) {
            unsigned r = 0, g = 0, b = 0;
            for (int v = j; v < j+4; ++v)
                for (int u = i; u < i+4; ++u) {
                    unsigned p = frame[v*width+u];
                    r += (p >> 16) & 255;
                    g += (p >> 8) & 255;
                    b += p & 255;
                }
            fputc(r/16, out);
            fputc(g/16, out);
            fputc(b/16, out);
        }
    assert(!ferror(out));
    assert(!fclose(out));
}

int main(int argc, char **argv) {
    assert(world().load(nullptr) && roomRenderer.init("assets/motion.bin"));
    const bool verify = std::getenv("TRAV_FRAME_CHECK") != nullptr;
    std::set<int> links;
    int total = 0, directions = 0;
    for (int site = 0; site < Count; ++site) {
        const Level &l = level(site);
        SurfaceGraph graph;
        graph.build(l);
        std::set<std::tuple<int,int,int,bool>> shots;
        for (auto &row : graph.rows) {
            shots.emplace((row.left+row.right)/2, row.y, 0, false);
            for (int x = row.left; x < row.right; x += 1200)
                shots.emplace(x, row.y, 0, false);
            shots.emplace(row.right, row.y, 0, false);
        }
        for (int i = 0; i < l.n; ++i) {
            auto &p = l.points[i];
            if (p.kind == Exit && p.target >= 0) {
                ++directions;
                links.insert(p.id);
                assert(level(p.target).supports(p.spawn,p.elevation));
            }
            if (p.kind == Jelly || p.kind == Floor) continue;
            for (int flags : {0, Limit-1}) shots.emplace(p.x, p.y, flags, false);
            if (p.kind == Throne) shots.emplace(p.x, p.y, Clasp, true);
        }
        // Representative views on supported spans, in addition to the full sweep.
        const int focus[][2]={{288,1456},{1504,1280},{2912,1184},{2032,1728},{1576,2080},
                              {2648,1152},{2112,2128},{2544,2608},{1444,928},{1760,1184}};
        int fx=focus[site][0], fy=focus[site][1];
        assert(l.supports(fx,fy));
        shots.emplace(fx,fy,0,false);
        std::vector<double> times;
        for (auto &s : shots) {
            int x,y,flags;
            bool boss;
            std::tie(x,y,flags,boss) = s;
            Combat c;
            Motion m;
            Journey j;
            j.flags = flags;
            j.enter(c,m,site,x,y,true,boss);
            m.time = flags ? 2.75f : 1.25f;
            std::fill_n(frame, width*height, 0u);
            auto start = std::chrono::steady_clock::now();
            roomRenderer.explore(frame,m,c,j);
            times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
            for (unsigned p : frame) assert(p >> 24 == 255);
            // Keep verification outside the timed section.
            if (verify) {
                unsigned long long hash = 0;
                for (unsigned p : frame) hash = hash * 131 + p;
                fprintf(stderr, "%016llx\n", hash);
            }
            if (argc > 2 && ((x==fx && y==fy && !flags) || boss)) {
                char path[1024];
                snprintf(path,sizeof path,"%s/%c%s.bgra",argv[2],'A'+site,boss?"-boss":"");
                auto out=fopen(path,"wb"); assert(out);
                assert(fwrite(frame,1,sizeof frame,out)==sizeof frame);
                assert(!fclose(out));
            }
            if (argc > 1) thumbnail(argv[1],site,x,y,flags,boss);
        }
        assert(!times.empty());
        std::sort(times.begin(),times.end());
        total += int(times.size());
        printf("%c %-10s surfaces=%zu frames=%zu p50=%.2f ms p95=%.2f ms\n",
               'A'+site,l.name,graph.rows.size(),times.size(),times[times.size()/2],times[times.size()*95/100]);
    }
    int seen=0;
    for (int i=0;i<126;i++) {
        if (roomRenderer.gallery.visible[i]) ++seen;
        else printf("Unseen asset %d\n",i);
    }
    printf("%d/126 assets sampled\n",seen);
    assert(seen==126);
    assert(links.size() == 15 && directions == 29);
    printf("%d opaque frames, %zu links, %d supported arrivals\n",total,links.size(),directions);
}
