#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct { uint32_t idx, gen; } handle_t;

typedef struct {
    void    *ptr;
    size_t   size;
    uint32_t gen;
    uint32_t pins;
    bool     alive;
} entry_t;

typedef struct {
    entry_t  *tab;
    size_t    cap;
    size_t    free_top;
    uint32_t *free_idx;   // LIFO free-list of slot indices
} mover_alloc_t;

// Core API
bool       alloc_init   (mover_alloc_t *A, size_t cap);
void       alloc_destroy(mover_alloc_t *A);
handle_t   alloc_new    (mover_alloc_t *A, size_t sz);               //returns {UINT32_MAX,0} on failure
void*      alloc_pin    (mover_alloc_t *A, handle_t h);              //increments pins; returns NULL on bad handle
void       alloc_unpin  (mover_alloc_t *A, handle_t h);              //decrements pins if valid
bool       alloc_move   (mover_alloc_t *A, handle_t h,
                         void **oldp_out, void **newp_out);          //false whether pinned/bad/OOM
void       alloc_free   (mover_alloc_t *A, handle_t h);              //no-op whether bad; warns if pinned in callers

//optional helpers (debug/visualization)
entry_t*   alloc_lookup (mover_alloc_t *A, handle_t h);              //NULL whether invalid

#endif 
