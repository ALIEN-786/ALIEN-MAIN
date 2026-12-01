#include "alien.h"
#include "offsets.h"
#include "sigs.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <string>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <ctype.h>
#include <sys/ptrace.h>

Shared* SH = nullptr;
int g_sw = 2400, g_sh = 1080;

static int g_pid = -1;
static uintptr_t g_base = 0;
static uintptr_t g_orig_a[16];
static uint32_t  g_orig_v[16];
static int g_norig = 0;

int Alien_FindPid(const char* name){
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

uintptr_t Alien_Base(int pid){
    char p[64];
    snprintf(p, sizeof p, "/proc/%d/maps", pid);
    FILE* f = fopen(p, "r");
    if(!f) return 0;
    char line[512];
    uintptr_t lo = 0;
    while(fgets(line, sizeof line, f)){
        if(!strstr(line, "libil2cpp.so")) continue;
        uintptr_t s = strtoull(line, nullptr, 16);
        if(!lo || s < lo) lo = s;
    }
    fclose(f);
    return lo;
}

bool Alien_Seize(int pid){
    g_pid = pid;
    return ptrace(PTRACE_SEIZE, pid, 0, 0) == 0;
}

bool Alien_Rd(uintptr_t a, void* b, size_t n){
    char p[64];
    snprintf(p, sizeof p, "/proc/%d/mem", g_pid);
    int fd = open(p, O_RDONLY);
    if(fd < 0) return false;
    ssize_t r = pread(fd, b, n, a);
    close(fd);
    return r == (ssize_t)n;
}

bool Alien_Wr(uintptr_t a, const void* b, size_t n){
    char p[64];
    snprintf(p, sizeof p, "/proc/%d/mem", g_pid);
    int fd = open(p, O_RDWR);
    if(fd < 0) return false;
    ssize_t w = pwrite(fd, b, n, a);
    close(fd);
    return w == (ssize_t)n;
}

static uintptr_t Alien_Scan(const char* hex, const char* mask){
    size_t n = strlen(mask);
    if(n == 0 || n > 60) return 0;
    uint8_t pat[64];
    size_t k = 0;
    for(const char* s = hex; *s && k < n;){
        while(*s == ' ') ++s;
        if(!*s) break;
        char t[3] = { s[0], s[1], 0 };
        pat[k++] = (uint8_t)strtoul(t, nullptr, 16);
        s += 2;
    }
    char mp[64];
    snprintf(mp, sizeof mp, "/proc/%d/maps", g_pid);
    FILE* f = fopen(mp, "r");
    if(!f) return 0;
    char line[512];
    uintptr_t hit = 0;
    while(fgets(line, sizeof line, f)){
        if(!strstr(line, "libil2cpp.so") || !strstr(line, "r-xp")) continue;
        uintptr_t s = strtoull(line, nullptr, 16);
        uintptr_t e = strtoull(strchr(line, '-') + 1, nullptr, 16);
        size_t len = e - s;
        if(len > (40u << 20)) len = 40u << 20;
        uint8_t* buf = (uint8_t*)malloc(len);
        if(!buf) break;
        if(Alien_Rd(s, buf, len)){
            for(size_t i = 0; i + n < len && !hit; i++){
                size_t j = 0;
                for(; j < n; j++)
                    if(mask[j] == 'x' && buf[i + j] != pat[j]) break;
                if(j == n) hit = s + i;
            }
        }
        free(buf);
        if(hit) break;
    }
    fclose(f);
    return hit;
}

static uintptr_t Resolve(const char* key, uintptr_t hard){
    if(hard){
        uint8_t t[4];
        if(Alien_Rd(g_base + hard, t, 4)) return g_base + hard;
    }
    for(auto& s : SIGS)
        if(!strcmp(s.name, key)) return Alien_Scan(s.hex, s.mask);
    return 0;
}

static void Patch(uintptr_t a, uint32_t ins){
    if(!a || g_norig >= 16) return;
    uint32_t old = 0;
    if(!Alien_Rd(a, &old, 4)) return;
    g_orig_a[g_norig] = a;
    g_orig_v[g_norig] = old;
    g_norig++;
    Alien_Wr(a, &ins, 4);
}

void Alien_Apply(const char* key, int val){
    if(g_pid <= 0 || !g_base) return;
    const uint32_t NOP = 0xD503201F;

    if(!strcmp(key, "holo"))
        Patch(Resolve("hologram", off::F_HOLOGRAM), NOP);
    else if(!strcmp(key, "ghost"))
        Patch(Resolve("ghost", off::F_GHOST), NOP);
    else if(!strcmp(key, "antiban"))
        Patch(Resolve("antiban", off::F_ANTIBAN), NOP);
    else if(!strcmp(key, "blacklist")){
        uintptr_t a = g_base + off::F_BLACKLIST;
        Patch(a, 0x2A1F03E0u);
    }
    else if(!strcmp(key, "headshot"))
        Patch(Resolve("headshot", off::F_HEADSHOT), NOP);
    else if(!strcmp(key, "headshotpct") && off::P_HEADSHOT_DATA){
        float f = val / 100.0f;
        Alien_Wr(g_base + off::P_HEADSHOT_DATA, &f, 4);
    }
}

void Alien_Restore(){
    for(int i = 0; i < g_norig; i++)
        Alien_Wr(g_orig_a[i], &g_orig_v[i], 4);
    g_norig = 0;
}

static bool W2S(const float* m, float x, float y, float z,
                float sw, float sh, float* ox, float* oy){
    float cx = m[0]*x + m[4]*y + m[8]*z  + m[12];
    float cy = m[1]*x + m[5]*y + m[9]*z  + m[13];
    float cw = m[3]*x + m[7]*y + m[11]*z + m[15];
    if(cw < 0.01f) return false;
    *ox = (sw * 0.5f) * (1.f + cx / cw);
    *oy = (sh * 0.5f) * (1.f - cy / cw);
    return true;
}

void Alien_EspLoop(){
    if(!SH || !g_base) return;
    SH->seq++;
    uintptr_t pm = 0;
    Alien_Rd(g_base + off::ILLEGAL, &pm, 8);
    float m[16] = {0};
    Alien_Rd(g_base + off::VIEW_MATRIX, m, sizeof m);
    memcpy((void*)SH->matrix, m, sizeof m);

    if(!pm){ SH->count = 0; SH->seq++; return; }

    int c = 0;
    for(int i = 0; i < off::MAX_PLAYERS && c < 64; i++){
        uintptr_t p = 0;
        Alien_Rd(pm + off::PLAYER_STRIDE * i, &p, 8);
        if(!p) continue;

        uint8_t dead = 0;
        Alien_Rd(p + off::P_DEAD, &dead, 1);
        if(dead) continue;

        uintptr_t bone = 0;
        Alien_Rd(p + off::P_BONE, &bone, 8);
        if(!bone) continue;

        float pos[3];
        if(!Alien_Rd(p + off::P_POS, pos, 12)) continue;

        float sx, sy;
        if(!W2S(m, pos[0], pos[1], pos[2], g_sw, g_sh, &sx, &sy)) continue;

        float hd[3], ch[3];
        if(!Alien_Rd(bone + off::BONE_HEAD * off::BONE_STRIDE, hd, 12)) continue;
        if(!Alien_Rd(bone + off::BONE_CHEST * off::BONE_STRIDE, ch, 12)) continue;

        float hx, hy, cx2, cy2;
        if(!W2S(m, hd[0], hd[1], hd[2], g_sw, g_sh, &hx, &hy)) continue;
        if(!W2S(m, ch[0], ch[1], ch[2], g_sw, g_sh, &cx2, &cy2)) continue;

        int hp = 0;
        Alien_Rd(p + off::P_HP, &hp, 4);

        SH->p[c].hx = hx;
        SH->p[c].hy = hy;
        SH->p[c].cx = cx2;
        SH->p[c].cy = cy2;
        SH->p[c].hp = hp;
        c++;
    }
    SH->count = c;
    SH->seq++;
}
