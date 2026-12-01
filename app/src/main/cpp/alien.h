#pragma once
#include <cstdint>
#include <cstddef>

struct SharedP { float hx, hy, cx, cy; int hp; };
struct Shared {
    volatile uint32_t seq;
    volatile int32_t  attached;
    volatile int32_t  pid;
    volatile int32_t  count;
    volatile int32_t  err;
    volatile float    matrix[16];
    SharedP p[64];
};

extern Shared* SH;
extern int g_sw, g_sh;

int  Alien_FindPid(const char* name);
bool Alien_Seize(int pid);
uintptr_t Alien_Base(int pid);
bool Alien_Rd(uintptr_t a, void* b, size_t n);
bool Alien_Wr(uintptr_t a, const void* b, size_t n);
void Alien_Apply(const char* key, int val);
void Alien_Restore();
void Alien_EspLoop();
