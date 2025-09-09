#include "demos.h"
#include "repl.h"
#include "viz.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void print_menu(void){
    puts("\n=== Allocator Playground ===");
    puts("Choose:");
    puts("  0) Interactive REPL");
    puts("  1) Demo 1: Warm-up (address change, bytes persist)");
    puts("  2) Demo 2: Pinned blocks block moves");
    puts("  3) Demo 3: Hot-potato (many moves)");
    puts("  4) Demo 4: Multiple blocks (snapshots)");
    puts("  5) Demo 5: Slot reuse & generation bump");
    puts("  6) Demo 6: Bounds checks");
    puts("  7) Demo 7: Mini compactor pass");
    puts("  8) Demo 8: Don't cache raw pointers");
    puts("  q) Quit\n");
    puts("Args:");
    puts("  --delay N          (ms between frames, default 600)");
    puts("  --dump-frames DIR  (write snapshot frames to DIR/frame_####.txt)");
    puts("  --demo K           (run demo K directly)");
    puts("  --interactive      (REPL directly)");
    puts("  -h, --help         (this help)");
}

int main(int argc, char **argv){
    viz_cfg_t cfg = {.dump_dir=NULL, .frame_no=1, .delay_ms=600};
    int arg_demo = -1;
    int arg_interactive = 0;

    for (int i=1; i<argc; ++i){
        if (!strcmp(argv[i],"--delay") && i+1<argc) {
            cfg.delay_ms = (unsigned)strtoul(argv[++i],NULL,10);
        } else if (!strcmp(argv[i],"--dump-frames") && i+1<argc) {
            cfg.dump_dir = argv[++i];
        } else if (!strcmp(argv[i],"--demo") && i+1<argc) {
            arg_demo = (int)strtol(argv[++i],NULL,10);
        } else if (!strcmp(argv[i],"--interactive")) {
            arg_interactive = 1;
        } else if (!strcmp(argv[i],"-h") || !strcmp(argv[i],"--help")) {
            print_menu(); return 0;
        }
    }

    if (arg_interactive) { repl_run(); return 0; }
    if (arg_demo >= 1)   { demos_run(arg_demo, &cfg); return 0; }

    print_menu();
    for(;;){
        printf("choice> ");
        int c = getchar();
        if (c==EOF) break;
        if (c=='\n' || c=='\r') continue;
        if (c=='q' || c=='Q') break;
        if (c=='0') { repl_run(); print_menu(); continue; }
        if (c>='1' && c<='8') { demos_run(c-'0', &cfg); print_menu(); continue; }
        puts("unknown choice (0..8 or q).");
        int ch; while ((ch=getchar())!='\n' && ch!=EOF) { /* flush line */ }
    }
    return 0;
}

