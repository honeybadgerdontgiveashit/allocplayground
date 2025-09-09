#ifndef VIZ_H
#define VIZ_H

#include "allocator.h"

typedef struct {
    const char *dump_dir;   //optional: write frames to DIR/frame_####.txt
    unsigned    frame_no;   //internal counter
    unsigned    delay_ms;   //sleep between frames
} viz_cfg_t;

void viz_clear_screen(void);
void viz_color(int ansi_color_code);     //0 reset, 33 yellow, 36 cyan, 32 green
void viz_sleep_ms(unsigned ms);

void viz_remember_ptrs(mover_alloc_t *A, void **dst);
void viz_snapshot(mover_alloc_t *A, const char *title,
                  void **last_ptrs, viz_cfg_t *cfg);

void viz_poke_byte(mover_alloc_t *A, handle_t h, size_t off, unsigned char val);
void viz_read_bytes(mover_alloc_t *A, handle_t h, size_t off, size_t len);

#endif 
