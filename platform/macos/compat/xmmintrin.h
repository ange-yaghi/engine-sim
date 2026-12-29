#ifndef ATG_ENGINE_SIM_NEON_XMMINTRIN_H
#define ATG_ENGINE_SIM_NEON_XMMINTRIN_H

// NEON implementation of the subset of SSE used by delta-studio. __m128 is an
// aggregate, as it is with MSVC, because delta-studio accesses m128_f32.

#include <arm_neon.h>

union alignas(16) __m128 {
    float m128_f32[4];
    float32x4_t v;
};

#define _MM_SHUFFLE(z, y, x, w) (((z) << 6) | ((y) << 4) | ((x) << 2) | (w))

#define ATG_SSE_INLINE static inline __attribute__((always_inline))

ATG_SSE_INLINE __m128 atg_wrap(float32x4_t v) { __m128 r; r.v = v; return r; }
ATG_SSE_INLINE uint32x4_t atg_bits(const __m128 &a) { return vreinterpretq_u32_f32(a.v); }

ATG_SSE_INLINE __m128 _mm_set_ps(float w, float z, float y, float x) {
    return __m128{ { x, y, z, w } };
}

ATG_SSE_INLINE __m128 _mm_add_ps(const __m128 &a, const __m128 &b) { return atg_wrap(vaddq_f32(a.v, b.v)); }
ATG_SSE_INLINE __m128 _mm_sub_ps(const __m128 &a, const __m128 &b) { return atg_wrap(vsubq_f32(a.v, b.v)); }
ATG_SSE_INLINE __m128 _mm_mul_ps(const __m128 &a, const __m128 &b) { return atg_wrap(vmulq_f32(a.v, b.v)); }
ATG_SSE_INLINE __m128 _mm_div_ps(const __m128 &a, const __m128 &b) { return atg_wrap(vdivq_f32(a.v, b.v)); }
ATG_SSE_INLINE __m128 _mm_sqrt_ps(const __m128 &a) { return atg_wrap(vsqrtq_f32(a.v)); }

// SSE returns the second operand if either is NaN
ATG_SSE_INLINE __m128 _mm_max_ps(const __m128 &a, const __m128 &b) {
    return atg_wrap(vbslq_f32(vcgtq_f32(a.v, b.v), a.v, b.v));
}
ATG_SSE_INLINE __m128 _mm_min_ps(const __m128 &a, const __m128 &b) {
    return atg_wrap(vbslq_f32(vcltq_f32(a.v, b.v), a.v, b.v));
}

ATG_SSE_INLINE __m128 _mm_and_ps(const __m128 &a, const __m128 &b) {
    return atg_wrap(vreinterpretq_f32_u32(vandq_u32(atg_bits(a), atg_bits(b))));
}
ATG_SSE_INLINE __m128 _mm_or_ps(const __m128 &a, const __m128 &b) {
    return atg_wrap(vreinterpretq_f32_u32(vorrq_u32(atg_bits(a), atg_bits(b))));
}

#define _mm_shuffle_ps(a, b, imm) \
    atg_wrap(__builtin_shufflevector( \
        (a).v, (b).v, \
        (imm) & 3, ((imm) >> 2) & 3, \
        (((imm) >> 4) & 3) + 4, (((imm) >> 6) & 3) + 4))

#define _MM_TRANSPOSE4_PS(r0, r1, r2, r3) \
    do { \
        const float32x4x2_t atg_t0 = vtrnq_f32((r0).v, (r1).v); \
        const float32x4x2_t atg_t1 = vtrnq_f32((r2).v, (r3).v); \
        (r0).v = vcombine_f32(vget_low_f32(atg_t0.val[0]), vget_low_f32(atg_t1.val[0])); \
        (r1).v = vcombine_f32(vget_low_f32(atg_t0.val[1]), vget_low_f32(atg_t1.val[1])); \
        (r2).v = vcombine_f32(vget_high_f32(atg_t0.val[0]), vget_high_f32(atg_t1.val[0])); \
        (r3).v = vcombine_f32(vget_high_f32(atg_t0.val[1]), vget_high_f32(atg_t1.val[1])); \
    } while (false)

#endif /* ATG_ENGINE_SIM_NEON_XMMINTRIN_H */
