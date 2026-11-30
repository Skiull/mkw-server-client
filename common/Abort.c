// GCC 15+ libstdc++ hardened optional/array accessors call abort(). Loader and stub
// link with -nostdlib, so provide a minimal one (payload already has abort via ExceptionSyms).

void abort(void) {
    for (;;) {
    }
}
