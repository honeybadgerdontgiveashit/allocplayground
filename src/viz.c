#include "viz.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
  #include <windows.h>
  void viz_sleep_ms(unsigned ms){ Sleep(ms); }
#else
  #include <unistd.h>
  void viz_sleep_ms(unsigned ms){ usleep(ms * 1000); }
#endif

static void hexdump8(const void *p) {
    if (!p) { printf(" -"); return; }
    const unsigned char *b = (const unsigned char*)p;
    printf(" ");
    for (int i=0;i<8;i++) printf("%02X ", b[i]);
}

void viz_clear_screen(void) { printf("\x1b[2J\x1b[H"); }
void viz_color(int c){ printf("\x1b[%dm", c); }

void viz_remember_ptrs(mover_alloc_t *A, void **dst){
    for (size_t i=0;i<A->cap;i++) dst[i] = A->tab[i].alive ? A->tab[i].ptr : NULL;
}

static void write_frame_to_file(mover_alloc_t *A, const char *title,
                                void **last_ptrs, viz_cfg_t *cfg) {
    if (!cfg || !cfg->dump_dir) return;
    char path[512];
    snprintf(path, sizeof(path), "%s/frame_%04u.txt", cfg->dump_dir, cfg->frame_no);
    FILE *f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "[ %s ]\n", title);
    fprintf(f, " idx | alive gen pins size  ptr            first8bytes\n");
    fprintf(f, "-----+-----------------------------------------------\n");
    for (size_t i=0;i<A->cap;i++){
        entry_t *e=&A->tab[i];
        int changed = (last_ptrs && e->alive && e->ptr && last_ptrs[i] && last_ptrs[i]!=e->ptr);
        fprintf(f, "%c%4zu |   %d    %3u  %3u %4zu  %p",
                changed?'*':' ', i, e->alive?1:0, e->gen, e->pins, e->size, e->ptr);
        if (e->ptr) {
            const unsigned char *b=(const unsigned char*)e->ptr;
            for (int k=0;k<8;k++) fprintf(f," %02X", b[k]);
        }
        fprintf(f, "\n");
    }
    fclose(f);
}

void viz_snapshot(mover_alloc_t *A, const char *title, void **last_ptrs, viz_cfg_t *cfg) {
    viz_clear_screen();
    viz_color(36); printf("[ %s ]\n", title); viz_color(0);
    printf(" idx | alive gen pins size  ptr            first8bytes\n");
    printf("-----+-----------------------------------------------\n");
    for (size_t i=0;i<A->cap;i++){
        entry_t *e=&A->tab[i];
        int changed = (last_ptrs && e->alive && e->ptr && last_ptrs[i] && last_ptrs[i]!=e->ptr);
        if (changed) viz_color(33);
        printf("%4zu |   %d    %3u  %3u %4zu  %p", i, e->alive?1:0, e->gen, e->pins, e->size, e->ptr);
        hexdump8(e->ptr);
        if (changed) { printf("   <- moved"); viz_color(0); }
        printf("\n");
    }
    printf("\n");
    fflush(stdout);

    if (cfg) {
        write_frame_to_file(A, title, last_ptrs, cfg);
        cfg->frame_no++;
        if (cfg->delay_ms) viz_sleep_ms(cfg->delay_ms);
    }
}

void viz_poke_byte(mover_alloc_t *A, handle_t h, size_t off, unsigned char val){
    entry_t *e = alloc_lookup(A,h); if (!e) return;
    unsigned char *p = (unsigned char*)alloc_pin(A,h); if(!p) return;
    if (off < e->size) p[off] = val;
    alloc_unpin(A,h);
}

void viz_read_bytes(mover_alloc_t *A, handle_t h, size_t off, size_t len){
    entry_t *e = alloc_lookup(A,h); if (!e){ puts("[read] bad handle"); return; }
    if (off+len>e->size){ puts("[read] OOB"); return; }
    unsigned char *p = (unsigned char*)alloc_pin(A,h); if(!p){ puts("[read] pin fail"); return; }
    printf("[read] ptr=%p off=%zu len=%zu : ", e->ptr, off, len);
    for (size_t i=0;i<len;i++) printf("%02X ", p[off+i]);
    puts("");
    alloc_unpin(A,h);
}

