/*
 * fix_matrix.c - works around a broken function in the installed libogc.
 *
 * ps_guMtxConcat reads its constant 0 through a 12-bit offset that the linker
 * cuts short, so it really reads whatever variable lies near r13 + 368. While
 * that happens to be 0 all is well; otherwise every matrix, also inside
 * GRRLIB, comes out wrong. The Makefile sends all calls here with --wrap.
 */
#include <gccore.h>

void __wrap_ps_guMtxConcat(const Mtx a, const Mtx b, Mtx ab);

void __wrap_ps_guMtxConcat(const Mtx a, const Mtx b, Mtx ab)
{
    c_guMtxConcat(a, b, ab);
}
