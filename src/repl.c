#include "repl.h"
#include "allocator.h"
#include <stdio.h>
#include <string.h>

#define MAX_HANDLES 1024
typedef struct { handle_t h; int live; } handle_slot;

static mover_alloc_t gA={0};
static int gInited=0;
static handle_slot gH[MAX_HANDLES];
static size_t gNext=0;

static void repl_help(void){
    puts(
"Commands:\n"
"  init CAP              : initialize allocator with CAP slots\n"
"  new SIZE              : allocate SIZE bytes, returns handle id (hid)\n"
"  pin HID               : pin block; prints ptr address\n"
"  unpin HID             : unpin block\n"
"  move HID              : move block (if not pinned); prints old -> new ptr\n"
"  free HID              : free block\n"
"  writeb HID OFF VAL    : write one byte (0..255)\n"
"  readb HID OFF LEN     : read bytes (hex)\n"
"  snap                  : print full table\n"
"  handles               : list live handles\n"
"  help                  : this help\n"
"  quit                  : exit\n");
}

static entry_t* ok(size_t hid){
    if (!gInited) return NULL;
    if (hid>=gNext || !gH[hid].live) return NULL;
    return alloc_lookup(&gA, gH[hid].h);
}

void repl_run(void){
    setvbuf(stdout,NULL,_IOLBF,0);
    puts("Allocator REPL (type 'help').");
    char line[256];
    for(;;){
        printf("alloc> ");
        if (!fgets(line,sizeof line,stdin)) break;
        size_t L=strlen(line); if (L && (line[L-1]=='\n'||line[L-1]=='\r')) line[L-1]=0;

        if (!strcmp(line,"quit") || !strcmp(line,"exit")) break;
        else if (!strcmp(line,"help")) repl_help();
        else if (!strcmp(line,"handles")){
            printf("== HANDLES (%zu total) ==\n", gNext);
            for (size_t i=0;i<gNext;i++) if (gH[i].live)
                printf("  hid=%zu -> (idx=%u gen=%u)\n", i, gH[i].h.idx, gH[i].h.gen);
        }
        else if (!strcmp(line,"snap")){
            if (!gInited){ puts("[err] not initialized"); continue; }
            printf("== TABLE (cap=%zu, free_top=%zu) ==\n", gA.cap, gA.free_top);
            for (size_t i=0;i<gA.cap;i++){
                entry_t *e=&gA.tab[i];
                printf("%4zu | alive=%d gen=%u pins=%u size=%zu ptr=%p\n",
                       i, e->alive?1:0, e->gen, e->pins, e->size, e->ptr);
            }
        }
        else if (!strncmp(line,"init ",5)){
            size_t cap=0; if (sscanf(line,"init %zu",&cap)==1 && cap>0){
                if (gInited) { alloc_destroy(&gA); memset(gH,0,sizeof gH); gNext=0; gInited=0; }
                gInited = alloc_init(&gA,cap);
                puts(gInited? "[ok]":"[err] init failed");
            } else puts("[err] usage: init CAP");
        }
        else if (!strncmp(line,"new ",4)){
            size_t sz=0; if (sscanf(line,"new %zu",&sz)==1 && sz>0){
                if(!gInited){ puts("[err] not initialized"); continue; }
                if (gNext>=MAX_HANDLES){ puts("[err] out of HIDs"); continue; }
                handle_t h=alloc_new(&gA,sz);
                if (h.idx==UINT32_MAX){ puts("[err] OOM/no-slot"); continue; }
                size_t hid=gNext++; gH[hid]=(handle_slot){h,1};
                entry_t *e=alloc_lookup(&gA,h);
                printf("[ok] hid=%zu (idx=%u gen=%u) ptr=%p size=%zu\n",
                       hid,h.idx,h.gen,e?e->ptr:NULL,e?e->size:0);
            } else puts("[err] usage: new SIZE");
        }
        else if (!strncmp(line,"pin ",4)){
            size_t hid=0; if (sscanf(line,"pin %zu",&hid)==1){
                entry_t *e=ok(hid); if (!e){ puts("[err] bad HID"); continue; }
                void *p=alloc_pin(&gA,gH[hid].h);
                if (!p) puts("[err] pin fail"); else printf("[ok] ptr=%p\n",p);
            } else puts("[err] usage: pin HID");
        }
        else if (!strncmp(line,"unpin ",6)){
            size_t hid=0; if (sscanf(line,"unpin %zu",&hid)==1){
                entry_t *e=ok(hid); if (!e){ puts("[err] bad HID"); continue; }
                alloc_unpin(&gA,gH[hid].h); puts("[ok]");
            } else puts("[err] usage: unpin HID");
        }
        else if (!strncmp(line,"move ",5)){
            size_t hid=0; if (sscanf(line,"move %zu",&hid)==1){
                entry_t *e=ok(hid); if (!e){ puts("[err] bad HID"); continue; }
                void *o=NULL,*n=NULL;
                if (!alloc_move(&gA,gH[hid].h,&o,&n)) puts("[err] move failed");
                else printf("[ok] %p -> %p\n",o,n);
            } else puts("[err] usage: move HID");
        }
        else if (!strncmp(line,"free ",5)){
            size_t hid=0; if (sscanf(line,"free %zu",&hid)==1){
                entry_t *e=ok(hid); if (!e){ puts("[err] bad HID"); continue; }
                alloc_free(&gA,gH[hid].h); gH[hid].live=0; puts("[ok]");
            } else puts("[err] usage: free HID");
        }
        else if (!strncmp(line,"writeb ",7)){
            size_t hid=0, off=0; unsigned val=0;
            if (sscanf(line,"writeb %zu %zu %u",&hid,&off,&val)==3){
                entry_t *e=ok(hid); if (!e){ puts("[err] bad HID"); continue; }
                if (off>=e->size){ puts("[err] offset OOR"); continue; }
                unsigned char *p=(unsigned char*)alloc_pin(&gA,gH[hid].h);
                if (!p){ puts("[err] pin fail"); continue; }
                p[off]=(unsigned char)(val&0xFF); alloc_unpin(&gA,gH[hid].h);
                puts("[ok]");
            } else puts("[err] usage: writeb HID OFF VAL");
        }
        else if (!strncmp(line,"readb ",6)){
            size_t hid=0, off=0, len=0;
            if (sscanf(line,"readb %zu %zu %zu",&hid,&off,&len)==3){
                entry_t *e=ok(hid); if (!e){ puts("[err] bad HID"); continue; }
                if (off+len>e->size){ puts("[err] range OOB"); continue; }
                unsigned char *p=(unsigned char*)alloc_pin(&gA,gH[hid].h);
                if (!p){ puts("[err] pin fail"); continue; }
                printf("[read] ptr=%p off=%zu len=%zu : ", e->ptr, off, len);
                for (size_t i=0;i<len;i++) printf("%02X ", p[off+i]);
                puts(""); alloc_unpin(&gA,gH[hid].h);
            } else puts("[err] usage: readb HID OFF LEN");
        }
        else if (*line==0) { /* ignore */ }
        else puts("[err] unknown (help)");
    }
    if (gInited){ alloc_destroy(&gA); gInited=0; }
}

