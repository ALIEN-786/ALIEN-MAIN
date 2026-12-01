#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <ctype.h>
#include <sys/ptrace.h>

static int g_pid = -1;
static int g_mem = -1;
static uintptr_t g_base = 0;

struct Range { uintptr_t s, e; bool rw, anon; };
static std::vector<Range> g_maps;

static int FindPid(const char* name){
    DIR* d = opendir("/proc");
    if(!d) return -1;
    struct dirent* e;
    int out = -1;
    while((e = readdir(d))){
        if(!isdigit(e->d_name[0])) continue;
        char p[64];
        snprintf(p, sizeof p, "/proc/%s/cmdline", e->d_name);
        int fd = open(p, O_RDONLY);
        if(fd < 0) continue;
        char b[256] = {0};
        read(fd, b, sizeof b - 1);
        close(fd);
        if(!strncmp(b, name, strlen(name))){ out = atoi(e->d_name); break; }
    }
    closedir(d);
    return out;
}

static void LoadMaps(){
    char p[64];
    snprintf(p, sizeof p, "/proc/%d/maps", g_pid);
    FILE* f = fopen(p, "r");
    if(!f) return;
    char line[512];
    while(fgets(line, sizeof line, f)){
        Range r;
        char perm[8] = {0};
        if(sscanf(line, "%lx-%lx %7s", &r.s, &r.e, perm) != 3) continue;
        r.rw = perm[1] == 'w';
        r.anon = !strchr(line, '/');
        if(strstr(line, "libil2cpp.so") && !g_base) g_base = r.s;
        g_maps.push_back(r);
    }
    fclose(f);
}

static bool Rd(uintptr_t a, void* b, size_t n){
    return pread(g_mem, b, n, a) == (ssize_t)n;
}
static uint64_t Q(uintptr_t a){
    uint64_t v = 0;
    Rd(a, &v, 8);
    return v;
}
static bool Readable(uintptr_t a, size_t n){
    for(auto& r : g_maps)
        if(a >= r.s && a + n <= r.e) return true;
    return false;
}
static bool HeapPtr(uintptr_t v){
    if(v < 0x10000000ULL || v > 0x7FFFFFFFFFFFULL) return false;
    for(auto& r : g_maps)
        if(v >= r.s && v + 8 <= r.e) return r.rw && r.anon;
    return false;
}
static bool SaneF(float f){ return std::isfinite(f) && fabsf(f) < 20000.f; }

struct Hit { uintptr_t obj = 0; int pos = -1, hp = -1, dead = -1, name = -1, bone = -1, score = 0; };

static int ScoreObject(uintptr_t obj, Hit& h){
    if(!Readable(obj, 0x400)) return 0;
    uint8_t buf[0x400];
    if(!Rd(obj, buf, sizeof buf)) return 0;
    h.obj = obj;

    for(int i = 0; i <= 0x3E0 && h.pos < 0; i += 4){
        float f[3];
        memcpy(f, buf + i, 12);
        if(!SaneF(f[0]) || !SaneF(f[1]) || !SaneF(f[2])) continue;
        if(fabsf(f[0] - f[1]) < 0.001f && fabsf(f[1] - f[2]) < 0.001f) continue;
        if(f[2] < -500.f || f[2] > 3000.f) continue;
        h.pos = i;
        h.score += 3;
    }
    for(int i = 0; i <= 0x3F0 && h.hp < 0; i += 4){
        int v;
        memcpy(&v, buf + i, 4);
        if(v > 0 && v <= 1000){ h.hp = i; h.score += 2; }
    }
    for(int i = 0; i <= 0x3F0 && h.dead < 0; i++)
        if(buf[i] <= 1){ h.dead = i; h.score += 1; }
    for(int i = 0; i <= 0x3F8 && h.name < 0; i += 8){
        uint64_t v;
        memcpy(&v, buf + i, 8);
        if(!HeapPtr(v)) continue;
        char s[24] = {0};
        if(!Rd(v, s, sizeof s - 1)) continue;
        bool ok = strlen(s) >= 2;
        for(int k = 0; s[k] && ok; k++)
            if(s[k] < 32 || s[k] > 126) ok = false;
        if(ok){ h.name = i; h.score += 2; }
    }
    for(int i = 0; i <= 0x3F8 && h.bone < 0; i += 8){
        uint64_t v;
        memcpy(&v, buf + i, 8);
        if(!HeapPtr(v) || !Readable(v, 0x30 * 7)) continue;
        float b[3];
        Rd(v + 0x30 * 6, b, 12);
        if(SaneF(b[0]) && SaneF(b[1]) && SaneF(b[2])){ h.bone = i; h.score += 2; }
    }
    return h.score;
}

struct Cand { uintptr_t global = 0, pm = 0; int players = 0, score = 0; };

static void ScanSegment(const Range& r, std::vector<Cand>& out){
    const size_t CHUNK = 1 << 20;
    uint8_t* buf = (uint8_t*)malloc(CHUNK + 8);
    if(!buf) return;
    for(uintptr_t a = r.s; a + 8 < r.e; a += CHUNK){
        size_t len = std::min(CHUNK, (size_t)(r.e - a));
        if(!Rd(a, buf, len)) continue;
        for(size_t o = 0; o + 8 < len; o += 8){
            uint64_t v;
            memcpy(&v, buf + o, 8);
            if(!HeapPtr(v) || !Readable(v, 8 * 16)) continue;
            int good = 0, sc = 0;
            for(int i = 0; i < 16; i++){
                uint64_t p = Q(v + i * 8);
                if(!HeapPtr(p)) continue;
                Hit h;
                int s = ScoreObject(p, h);
                if(s >= 6){ good++; sc += s; }
            }
            if(good >= 3){
                Cand c;
                c.global = a + o;
                c.pm = v;
                c.players = good;
                c.score = sc;
                out.push_back(c);
            }
        }
    }
    free(buf);
}

int main(int argc, char** argv){
    for(int i = 1; i < argc; i++)
        if(!strcmp(argv[i], "--pid") && i + 1 < argc) g_pid = atoi(argv[++i]);
    if(g_pid <= 0) g_pid = FindPid("com.dts.freefiremax");
    if(g_pid <= 0){ printf("# ERR no_pid\n"); return 1; }

    if(ptrace(PTRACE_SEIZE, g_pid, 0, 0) != 0){ printf("# ERR ptrace\n"); return 2; }

    char mp[64];
    snprintf(mp, sizeof mp, "/proc/%d/mem", g_pid);
    g_mem = open(mp, O_RDONLY);
    if(g_mem < 0){ printf("# ERR mem\n"); return 3; }

    LoadMaps();
    if(!g_base){ printf("# ERR no_libil2cpp\n"); return 4; }
    printf("# base=0x%lx\n", g_base);

    std::vector<Cand> cands;
    for(auto& r : g_maps)
        if(r.rw && !r.anon && (r.e - r.s) < (40u << 20))
            ScanSegment(r, cands);

    std::sort(cands.begin(), cands.end(),
        [](const Cand& a, const Cand& b){ return a.score > b.score; });

    printf("# candidates=%zu\n", cands.size());
    for(size_t i = 0; i < cands.size() && i < 5; i++)
        printf("# score=%d players=%d global=0x%lx\n",
               cands[i].score, cands[i].players, cands[i].global);

    if(cands.empty()){ printf("# nothing found\n"); return 5; }

    Cand& best = cands[0];
    Hit h;
    for(int i = 0; i < 16; i++){
        uintptr_t p = Q(best.pm + i * 8);
        if(!HeapPtr(p)) continue;
        Hit t;
        if(ScoreObject(p, t) >= 6){ h = t; break; }
    }

    printf("\n// ===== ALIEN offsets (auto) =====\n");
    printf("constexpr uintptr_t ILLEGAL     = 0x%lX;\n", best.global - g_base);
    if(h.obj) printf("// local index = %lu\n", (unsigned long)((h.obj - best.pm) / 8));
    if(h.pos  >= 0) printf("constexpr uintptr_t P_POS  = 0x%X;\n", h.pos);
    if(h.hp   >= 0) printf("constexpr uintptr_t P_HP   = 0x%X;\n", h.hp);
    if(h.dead >= 0) printf("constexpr uintptr_t P_DEAD = 0x%X;\n", h.dead);
    if(h.name >= 0) printf("constexpr uintptr_t P_NAME = 0x%X;\n", h.name);
    if(h.bone >= 0) printf("constexpr uintptr_t P_BONE = 0x%X;\n", h.bone);
    printf("// ================================\n");
    close(g_mem);
    return 0;
}
