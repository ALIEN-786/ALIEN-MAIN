#include "alien.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>

int main(int argc, char** argv){
    const char* shm = nullptr;
    const char* fifo = nullptr;
    int pid = -1;

    for(int i = 1; i < argc; i++){
        if(!strcmp(argv[i], "--shm") && i + 1 < argc) shm = argv[++i];
        else if(!strcmp(argv[i], "--fifo") && i + 1 < argc) fifo = argv[++i];
        else if(!strcmp(argv[i], "--pid") && i + 1 < argc) pid = atoi(argv[++i]);
    }
    if(!shm || !fifo){ printf("ERR args\n"); return 1; }
    if(pid <= 0) pid = Alien_FindPid("com.dts.freefiremax");
    if(pid <= 0){ printf("ERR no_pid\n"); return 2; }

    if(!Alien_Seize(pid)){ printf("ERR seize\n"); return 3; }

    int fd = open(shm, O_RDWR | O_CREAT, 0666);
    if(fd >= 0){
        ftruncate(fd, sizeof(Shared));
        chmod(shm, 0666);
        void* p = mmap(nullptr, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if(p != MAP_FAILED) SH = (Shared*)p;
        close(fd);
    }
    if(!SH){ printf("ERR shm\n"); return 4; }
    SH->pid = pid;

    uintptr_t base = Alien_Base(pid);
    if(!base){ SH->err = 1; printf("ERR base\n"); return 5; }
    SH->attached = 1;
    printf("OK pid=%d base=%lx\n", pid, base);
    fflush(stdout);

    mkfifo(fifo, 0666);
    chmod(fifo, 0666);
    int ff = open(fifo, O_RDONLY | O_NONBLOCK);

    char buf[256];
    while(true){
        Alien_EspLoop();
        if(ff >= 0){
            int n = read(ff, buf, sizeof buf - 1);
            if(n > 0){
                buf[n] = 0;
                char key[32];
                int val = 0;
                if(sscanf(buf, "%31s %d", key, &val) == 2){
                    if(!strcmp(key, "restore")) Alien_Restore();
                    else if(!strcmp(key, "res")){
                        if(sscanf(buf, "res %d %d", &g_sw, &g_sh) != 2){
                            g_sw = 2400;
                            g_sh = 1080;
                        }
                    }
                    else Alien_Apply(key, val);
                }
            }
        }
        usleep(16000);
    }
}
