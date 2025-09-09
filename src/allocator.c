#include "allocator.h"
#include <stdlib.h>
#include <string.h>

bool alloc_init(mover_alloc_t *A, size_t cap) {
    if (!A) return false;
    A->tab = (entry_t*)calloc(cap, sizeof(entry_t));
    A->free_idx = (uint32_t*)malloc(cap * sizeof(uint32_t));
    if (!A->tab || !A->free_idx) return false;
    A->cap = cap;
    A->free_top = cap;
    for (size_t i = 0; i < cap; ++i) A->free_idx[i] = (uint32_t)(cap - 1 - i);
    return true;
}

void alloc_destroy(mover_alloc_t *A) {
    if (!A) return;
    if (A->tab) {
        for (size_t i = 0; i < A->cap; ++i)
            if (A->tab[i].alive) free(A->tab[i].ptr);
        free(A->tab);
    }
    free(A->free_idx);
    memset(A, 0, sizeof(*A));
}

entry_t* alloc_lookup(mover_alloc_t *A, handle_t h) {
    if (!A || !A->tab) return NULL;
    if (h.idx >= A->cap) return NULL;
    entry_t *e = &A->tab[h.idx];
    if (!e->alive || e->gen != h.gen) return NULL;
    return e;
}

handle_t alloc_new(mover_alloc_t *A, size_t sz) {
    if (!A || A->free_top == 0) return (handle_t){ .idx = UINT32_MAX, .gen = 0 };
    uint32_t idx = A->free_idx[--A->free_top];
    entry_t *e = &A->tab[idx];

    void *p = malloc(sz);
    if (!p) { A->free_idx[A->free_top++] = idx; return (handle_t){ .idx = UINT32_MAX, .gen = 0 }; }

    e->ptr   = p;
    e->size  = sz;
    e->gen  += 1;      
    e->pins  = 0;
    e->alive = true;

    return (handle_t){ .idx = idx, .gen = e->gen };
}

void* alloc_pin(mover_alloc_t *A, handle_t h) {
    entry_t *e = alloc_lookup(A, h);
    if (!e || !e->ptr) return NULL;
    e->pins++;
    return e->ptr;
}

void alloc_unpin(mover_alloc_t *A, handle_t h) {
    entry_t *e = alloc_lookup(A, h);
    if (!e || e->pins == 0) return;
    e->pins--;
}

bool alloc_move(mover_alloc_t *A, handle_t h, void **oldp_out, void **newp_out) {
    if (oldp_out) *oldp_out = NULL;
    if (newp_out) *newp_out = NULL;
    entry_t *e = alloc_lookup(A, h);
    if (!e || e->pins) return false;

    void *np = malloc(e->size);
    if (!np) return false;
    memcpy(np, e->ptr, e->size);
    if (oldp_out) *oldp_out = e->ptr;
    free(e->ptr);
    e->ptr = np;
    if (newp_out) *newp_out = e->ptr;
    return true;
}

void alloc_free(mover_alloc_t *A, handle_t h) {
    entry_t *e = alloc_lookup(A, h);
    if (!e) return;
    if (e->pins) return;
    free(e->ptr);
    e->ptr = NULL;
    e->alive = false;
    A->free_idx[A->free_top++] = h.idx;
}

