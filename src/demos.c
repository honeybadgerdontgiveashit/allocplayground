#include "demos.h"
#include <stdio.h>
#include <stdlib.h>

static void demo1(mover_alloc_t *A, void **last, viz_cfg_t *cfg){
    viz_snapshot(A,"Demo 1: start",last,cfg);
    handle_t h = alloc_new(A, 64);
    viz_poke_byte(A,h,0,0x2A);
    viz_snapshot(A,"new(64)+write 0x2A @h[0]",last,cfg); viz_remember_ptrs(A,last);
    alloc_move(A,h,NULL,NULL);
    viz_snapshot(A,"move(h): address changed, bytes persist",last,cfg); viz_remember_ptrs(A,last);
    viz_read_bytes(A,h,0,1);
    viz_snapshot(A,"read confirms 0x2A",last,cfg);
}

static void demo2(mover_alloc_t *A, void **last, viz_cfg_t *cfg){
    viz_snapshot(A,"Demo 2: Pinned blocks block moves",last,cfg);
    handle_t h = alloc_new(A, 32);
    (void)alloc_pin(A,h);
    viz_snapshot(A,"pin(h): pins=1; move should fail",last,cfg);
    (void)alloc_move(A,h,NULL,NULL);
    viz_snapshot(A,"attempt move while pinned → stays put",last,cfg);
    alloc_unpin(A,h);
    alloc_move(A,h,NULL,NULL);
    viz_snapshot(A,"unpin then move → OK",last,cfg);
}

static void demo3(mover_alloc_t *A, void **last, viz_cfg_t *cfg){
    viz_snapshot(A,"Demo 3: Hot-potato moves",last,cfg);
    handle_t h = alloc_new(A, 16);
    viz_poke_byte(A,h,0,0xAA);
    viz_snapshot(A,"wrote 0xAA @h[0]",last,cfg); viz_remember_ptrs(A,last);
    alloc_move(A,h,NULL,NULL);
    viz_snapshot(A,"move 1",last,cfg); viz_remember_ptrs(A,last);
    alloc_move(A,h,NULL,NULL);
    viz_snapshot(A,"move 2",last,cfg); viz_remember_ptrs(A,last);
    viz_read_bytes(A,h,0,1);
    viz_snapshot(A,"read confirms 0xAA still there",last,cfg);
}

static void demo4(mover_alloc_t *A, void **last, viz_cfg_t *cfg){
    viz_snapshot(A,"Demo 4: Multiple blocks",last,cfg);
    handle_t a = alloc_new(A,24);
    handle_t b = alloc_new(A,24);
    viz_poke_byte(A,a,0,0x01);
    viz_poke_byte(A,b,0,0x02);
    viz_snapshot(A,"two blocks, wrote 01/02",last,cfg); viz_remember_ptrs(A,last);
    alloc_move(A,a,NULL,NULL); alloc_move(A,b,NULL,NULL);
    viz_snapshot(A,"moved both",last,cfg); viz_remember_ptrs(A,last);
}

static void demo5(mover_alloc_t *A, void **last, viz_cfg_t *cfg){
    viz_snapshot(A,"Demo 5: Slot reuse & gen bump",last,cfg);
    handle_t h1 = alloc_new(A,32);
    viz_snapshot(A,"new(32) -> h1",last,cfg);
    alloc_free(A,h1);
    viz_snapshot(A,"free(h1): slot returned",last,cfg);
    handle_t h2 = alloc_new(A,32); // reuse likely; gen++
    viz_snapshot(A,"new(32) -> h2 (gen increased)",last,cfg);
}

static void demo6(mover_alloc_t *A, void **last, viz_cfg_t *cfg){
    viz_snapshot(A,"Demo 6: Bounds checks",last,cfg);
    handle_t h = alloc_new(A,8);
    viz_snapshot(A,"new(8)",last,cfg);
    viz_read_bytes(A,h,0,8);
    viz_snapshot(A,"read ok",last,cfg);
    viz_read_bytes(A,h,0,9); // OOB
    viz_snapshot(A,"OOB read attempted (error msg above)",last,cfg);
}

static void demo7(mover_alloc_t *A, void **last, viz_cfg_t *cfg){
    viz_snapshot(A,"Demo 7: Mini compactor",last,cfg);
    handle_t h0=alloc_new(A,64), h1=alloc_new(A,64), h2=alloc_new(A,64);
    viz_snapshot(A,"3 blocks alive",last,cfg); viz_remember_ptrs(A,last);
    (void)alloc_pin(A,h1);
    viz_snapshot(A,"pin(h1): pins=1",last,cfg);
    alloc_move(A,h0,NULL,NULL); (void)alloc_move(A,h1,NULL,NULL); alloc_move(A,h2,NULL,NULL);
    viz_snapshot(A,"moved h0,h2; h1 stayed pinned",last,cfg); viz_remember_ptrs(A,last);
    alloc_unpin(A,h1); alloc_move(A,h1,NULL,NULL);
    viz_snapshot(A,"unpin+move h1",last,cfg); viz_remember_ptrs(A,last);
}

static void demo8(mover_alloc_t *A, void **last, viz_cfg_t *cfg){
    viz_snapshot(A,"Demo 8: Don't cache raw pointers",last,cfg);
    handle_t h = alloc_new(A,32);
    void *p_before = alloc_lookup(A,h)->ptr;
    viz_snapshot(A,"got raw ptr (p_before)",last,cfg);
    alloc_move(A,h,NULL,NULL);
    void *p_after = alloc_lookup(A,h)->ptr;
    printf("[note] address changed: %p -> %p  (don't cache!)\n", p_before, p_after);
    viz_snapshot(A,"after move: use fresh ptr from handle",last,cfg);
}

void demos_run(int which, viz_cfg_t *cfg){
    const size_t CAP = 8;
    mover_alloc_t A={0};
    void **last = (void**)calloc(CAP, sizeof(void*));
    if (!alloc_init(&A, CAP)) { fprintf(stderr,"[err] init failed\n"); free(last); return; }
    viz_remember_ptrs(&A,last);

    switch (which){
        case 1: demo1(&A,last,cfg); break;
        case 2: demo2(&A,last,cfg); break;
        case 3: demo3(&A,last,cfg); break;
        case 4: demo4(&A,last,cfg); break;
        case 5: demo5(&A,last,cfg); break;
        case 6: demo6(&A,last,cfg); break;
        case 7: demo7(&A,last,cfg); break;
        case 8: demo8(&A,last,cfg); break;
        default: printf("[err] unknown demo %d\n", which); break;
    }

    free(last);
    alloc_destroy(&A);
    viz_color(32); puts("demo done."); viz_color(0);
}

