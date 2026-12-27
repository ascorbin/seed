/* SEED: single-precision maths. The FM-1 has no doubles and no libm, so what is needed is here. */
#pragma once
#include <stdint.h>
typedef float f32;
#ifdef EM_DEVICE                         /* the big arrays: where the platform keeps its own */
#define EM_POOL __attribute__((section(".pool")))
#define EM_SLOW __attribute__((minsize, noinline))      /* what may take its time: as small as it gets */
#define EM_HOT __attribute__((section(".c1_text")))      /* the sound's inner loops: in RAM, out of the way of the pictures in the cache */
#else
#define EM_POOL
#define EM_SLOW
#define EM_HOT
#endif
#define PI 3.14159265f
#define TAU 6.28318531f

#if defined(EM_SOUND) && defined(EM_DEVICE)      /* (the sound's loops lie in RAM, too far for a call into the flash) */
#define FN static inline __attribute__((always_inline))
#else
#define FN static inline
#endif
FN f32 clampf(f32 x, f32 a, f32 b) { return x < a ? a : x > b ? b : x; }
FN f32 sat(f32 x) { return x > 0.0f ? (x < 1.0f ? x : 1.0f) : 0.0f; }     /* (not a number: 0) */
FN f32 absf(f32 x) { return x < 0.0f ? -x : x; }
FN f32 minf(f32 a, f32 b) { return a < b ? a : b; }
FN f32 maxf(f32 a, f32 b) { return a > b ? a : b; }
FN f32 mixf(f32 a, f32 b, f32 t) { return a + (b - a) * t; }
FN int32_t imin(int32_t a, int32_t b) { return a < b ? a : b; }
FN int32_t imax(int32_t a, int32_t b) { return a > b ? a : b; }
FN int32_t iclamp(int32_t x, int32_t a, int32_t b) { return x < a ? a : x > b ? b : x; }
FN int32_t imod(int32_t a, int32_t n) { a %= n; return a < 0 ? a + n : a; }
FN int32_t ifloor(f32 x) { int32_t i = (int32_t)x; return (f32)i > x ? i - 1 : i; }
FN f32 fr(f32 x) { return x - (f32)ifloor(x); }
FN f32 fmodp(f32 a, f32 n) { return a - n * (f32)ifloor(a / n); }

FN f32 rsqrtf(f32 x)
{
    union { f32 f; uint32_t u; } v;
    v.f = x;
    v.u = 0x5F375A86u - (v.u >> 1);
    v.f *= 1.5f - 0.5f * x * v.f * v.f;
    v.f *= 1.5f - 0.5f * x * v.f * v.f;
    return v.f;
}
FN f32 sqrtfx(f32 x) { return x > 1e-12f ? x * rsqrtf(x) : 0.0f; }

/* the sine of t turns */
FN f32 sint(f32 t)
{
    f32 x, q;
    t -= (f32)ifloor(t);
    if (t > 0.5f) t -= 1.0f;
    if (t > 0.25f) t = 0.5f - t; else if (t < -0.25f) t = -0.5f - t;
    x = t * TAU; q = x * x;
    return x * (1.0f + q * (-0.16666667f + q * (0.0083333310f + q * (-0.00019840874f + q * 2.7525562e-06f))));
}
FN f32 sinr(f32 a) { return sint(a * (1.0f / TAU)); }
FN f32 cosr(f32 a) { return sint(a * (1.0f / TAU) + 0.25f); }

FN f32 exp2x(f32 x)
{
    union { f32 f; int32_t i; } v;
    int32_t n;
    f32 f;
    if (!(x > -120.0f)) return 0.0f;
    if (x > 120.0f) x = 120.0f;
    n = ifloor(x + 0.5f);
    f = x - (f32)n;
    v.f = 1.0f + f * (0.69314718f + f * (0.24022651f + f * (0.055504109f + f * (0.0096181291f + f * 0.0013333558f))));
    v.i += n * 8388608;
    return v.f;
}
FN f32 tanx(f32 x) { f32 q = x * x; return x * (15.0f - q) / (15.0f - 6.0f * q); }   /* 0 .. 1.3 */
FN f32 clip(f32 x)
{
    if (x > 3.0f) return 1.0f;
    if (x < -3.0f) return -1.0f;
    if (x != x) return 0.0f;
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
}
FN f32 atan2x(f32 y, f32 x)
{
    f32 ax = absf(x), ay = absf(y), m = maxf(ax, ay), a, s, r;
    if (m < 1e-9f) return 0.0f;
    a = minf(ax, ay) / m; s = a * a;
    r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (ay > ax) r = 1.57079637f - r;
    if (x < 0.0f) r = PI - r;
    return y < 0.0f ? -r : r;
}
FN f32 acosx(f32 c) { c = clampf(c, -1.0f, 1.0f); return atan2x(sqrtfx(1.0f - c * c), c); }

/* a fixed number for each i, 0..1 */
FN uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; return x ^ x >> 16; }
FN f32 H0(int i) { return (f32)(hash32((uint32_t)i * 2654435761u + 77u) >> 8) * (1.0f / 16777216.0f); }
FN uint32_t rng(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }
FN f32 rng01(uint32_t *s) { return (f32)(rng(s) >> 8) * (1.0f / 16777216.0f); }
