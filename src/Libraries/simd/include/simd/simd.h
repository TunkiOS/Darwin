/*
 * simd.h - small vectors, matrices and quaternions, and the arithmetic on them, for C, Objective-C and
 * Swift's simd module
 * Copyright (c) 2026 The PureDarwin Project, SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
 *
 * The vectors are clang extended vectors, which Swift sees as its SIMD2, SIMD3 and SIMD4. A matrix is a struct of
 * columns, a quaternion a struct holding its four components (imaginary x, y, z, then the real part). The functions
 * are inline overloads, one per type, so one name serves float and double, two to four lanes.
 */

#ifndef SIMD_SIMD_H
#define SIMD_SIMD_H

#include <math.h>
#include <stdbool.h>

#define SIMD_CFUNC static inline __attribute__((__overloadable__, __always_inline__, __nodebug__))
#define SIMD_NOINLINE static inline __attribute__((__overloadable__, __nodebug__))

/* MARK: vector types */

#define __SIMD_VECTORS(S, P) \
    typedef S simd_##P##2 __attribute__((__ext_vector_type__(2))); \
    typedef S simd_##P##3 __attribute__((__ext_vector_type__(3))); \
    typedef S simd_##P##4 __attribute__((__ext_vector_type__(4))); \
    typedef simd_##P##2 vector_##P##2; \
    typedef simd_##P##3 vector_##P##3; \
    typedef simd_##P##4 vector_##P##4;

__SIMD_VECTORS(float, float)
__SIMD_VECTORS(double, double)
__SIMD_VECTORS(int, int)
__SIMD_VECTORS(unsigned int, uint)
#undef __SIMD_VECTORS

typedef bool simd_bool;

/* MARK: matrix and quaternion types */

#define __SIMD_MATRIX(P, C, R) \
    typedef struct { simd_##P##R columns[C]; } simd_##P##C##x##R; \
    typedef simd_##P##C##x##R matrix_##P##C##x##R;
#define __SIMD_MATRICES(P) \
    __SIMD_MATRIX(P, 2, 2) __SIMD_MATRIX(P, 2, 3) __SIMD_MATRIX(P, 2, 4) \
    __SIMD_MATRIX(P, 3, 2) __SIMD_MATRIX(P, 3, 3) __SIMD_MATRIX(P, 3, 4) \
    __SIMD_MATRIX(P, 4, 2) __SIMD_MATRIX(P, 4, 3) __SIMD_MATRIX(P, 4, 4)
__SIMD_MATRICES(float)
__SIMD_MATRICES(double)
#undef __SIMD_MATRICES
#undef __SIMD_MATRIX

typedef struct { simd_float4 vector; } simd_quatf;
typedef struct { simd_double4 vector; } simd_quatd;

/* MARK: scalar functions */

/* S the scalar type, F the libm suffix (f or nothing) */
#define __SIMD_SCALAR(S, F) \
    SIMD_CFUNC S simd_sign(S x) { return x > 0 ? 1 : (x < 0 ? -1 : 0); } \
    SIMD_CFUNC S simd_recip(S x) { return 1 / x; } \
    SIMD_CFUNC S simd_rsqrt(S x) { return 1 / sqrt##F(x); } \
    SIMD_CFUNC S simd_fract(S x) { S r = x - floor##F(x), top = nextafter##F((S)1, (S)0); return r < top ? r : top; } \
    SIMD_CFUNC S simd_step(S edge, S x) { return x < edge ? 0 : 1; } \
    SIMD_CFUNC S simd_clamp(S x, S lo, S hi) { return fmin##F(fmax##F(x, lo), hi); } \
    SIMD_CFUNC S simd_mix(S x, S y, S t) { return x + t * (y - x); } \
    SIMD_CFUNC S simd_smoothstep(S e0, S e1, S x) { S t = simd_clamp((x - e0) / (e1 - e0), (S)0, (S)1); return t * t * (3 - 2 * t); }
__SIMD_SCALAR(float, f)
__SIMD_SCALAR(double, )
#undef __SIMD_SCALAR

/* MARK: functions on vectors of floating-point lanes */

#define __SIMD_EACH(N, expr) for (int i = 0; i < N; i++) { expr; }

/* V the vector type, S its lane type, F the libm suffix, N its lane count */
#define __SIMD_FLOAT_VECTOR(V, S, F, N) \
    SIMD_CFUNC V simd_abs(V x) { V r = x; __SIMD_EACH(N, r[i] = fabs##F(x[i])) return r; } \
    SIMD_CFUNC V simd_min(V x, V y) { V r = x; __SIMD_EACH(N, r[i] = fmin##F(x[i], y[i])) return r; } \
    SIMD_CFUNC V simd_max(V x, V y) { V r = x; __SIMD_EACH(N, r[i] = fmax##F(x[i], y[i])) return r; } \
    SIMD_CFUNC V simd_clamp(V x, V lo, V hi) { return simd_min(simd_max(x, lo), hi); } \
    SIMD_CFUNC V simd_clamp(V x, S lo, S hi) { V r = x; __SIMD_EACH(N, r[i] = simd_clamp(x[i], lo, hi)) return r; } \
    SIMD_CFUNC V simd_sign(V x) { V r = x; __SIMD_EACH(N, r[i] = simd_sign(x[i])) return r; } \
    SIMD_CFUNC V simd_recip(V x) { return 1 / x; } \
    SIMD_CFUNC V simd_rsqrt(V x) { V r = x; __SIMD_EACH(N, r[i] = simd_rsqrt(x[i])) return r; } \
    SIMD_CFUNC V simd_fract(V x) { V r = x; __SIMD_EACH(N, r[i] = simd_fract(x[i])) return r; } \
    SIMD_CFUNC V simd_step(V edge, V x) { V r = x; __SIMD_EACH(N, r[i] = simd_step(edge[i], x[i])) return r; } \
    SIMD_CFUNC V simd_smoothstep(V e0, V e1, V x) { V r = x; __SIMD_EACH(N, r[i] = simd_smoothstep(e0[i], e1[i], x[i])) return r; } \
    SIMD_CFUNC V simd_mix(V x, V y, V t) { return x + t * (y - x); } \
    SIMD_CFUNC V simd_mix(V x, V y, S t) { return x + t * (y - x); } \
    SIMD_CFUNC S simd_reduce_add(V x) { S r = 0; __SIMD_EACH(N, r += x[i]) return r; } \
    SIMD_CFUNC S simd_reduce_min(V x) { S r = x[0]; __SIMD_EACH(N, r = fmin##F(r, x[i])) return r; } \
    SIMD_CFUNC S simd_reduce_max(V x) { S r = x[0]; __SIMD_EACH(N, r = fmax##F(r, x[i])) return r; } \
    SIMD_CFUNC S simd_dot(V x, V y) { return simd_reduce_add(x * y); } \
    SIMD_CFUNC S simd_length_squared(V x) { return simd_dot(x, x); } \
    SIMD_CFUNC S simd_length(V x) { return sqrt##F(simd_dot(x, x)); } \
    SIMD_CFUNC S simd_norm_one(V x) { return simd_reduce_add(simd_abs(x)); } \
    SIMD_CFUNC S simd_norm_inf(V x) { return simd_reduce_max(simd_abs(x)); } \
    SIMD_CFUNC S simd_distance_squared(V x, V y) { return simd_length_squared(x - y); } \
    SIMD_CFUNC S simd_distance(V x, V y) { return simd_length(x - y); } \
    SIMD_CFUNC V simd_normalize(V x) { return x / simd_length(x); } \
    SIMD_CFUNC V simd_project(V x, V y) { return simd_dot(x, y) / simd_dot(y, y) * y; } \
    SIMD_CFUNC V simd_reflect(V x, V n) { return x - 2 * simd_dot(x, n) * n; } \
    SIMD_CFUNC V simd_refract(V x, V n, S eta) { \
        S d = simd_dot(x, n); S k = 1 - eta * eta * (1 - d * d); \
        return k < 0 ? (V)0 : eta * x - (eta * d + sqrt##F(k)) * n; } \
    SIMD_CFUNC V __tg_ceil(V x) { V r = x; __SIMD_EACH(N, r[i] = ceil##F(x[i])) return r; } \
    SIMD_CFUNC V __tg_floor(V x) { V r = x; __SIMD_EACH(N, r[i] = floor##F(x[i])) return r; } \
    SIMD_CFUNC V __tg_trunc(V x) { V r = x; __SIMD_EACH(N, r[i] = trunc##F(x[i])) return r; } \
    SIMD_CFUNC V __tg_round(V x) { V r = x; __SIMD_EACH(N, r[i] = round##F(x[i])) return r; } \
    SIMD_CFUNC V __tg_sqrt(V x) { V r = x; __SIMD_EACH(N, r[i] = sqrt##F(x[i])) return r; } \
    SIMD_CFUNC V __tg_fabs(V x) { return simd_abs(x); }
__SIMD_FLOAT_VECTOR(simd_float2, float, f, 2)
__SIMD_FLOAT_VECTOR(simd_float3, float, f, 3)
__SIMD_FLOAT_VECTOR(simd_float4, float, f, 4)
__SIMD_FLOAT_VECTOR(simd_double2, double, , 2)
__SIMD_FLOAT_VECTOR(simd_double3, double, , 3)
__SIMD_FLOAT_VECTOR(simd_double4, double, , 4)
#undef __SIMD_FLOAT_VECTOR

#define __SIMD_CROSS(P) \
    SIMD_CFUNC simd_##P##3 simd_cross(simd_##P##2 x, simd_##P##2 y) { \
        simd_##P##3 r = { 0, 0, x.x * y.y - x.y * y.x }; return r; } \
    SIMD_CFUNC simd_##P##3 simd_cross(simd_##P##3 x, simd_##P##3 y) { return x.yzx * y.zxy - x.zxy * y.yzx; }
__SIMD_CROSS(float)
__SIMD_CROSS(double)
#undef __SIMD_CROSS

/* MARK: functions on vectors of integer lanes */

#define __SIMD_INT_VECTOR(V, S, N) \
    SIMD_CFUNC V simd_min(V x, V y) { V r = x; __SIMD_EACH(N, r[i] = x[i] < y[i] ? x[i] : y[i]) return r; } \
    SIMD_CFUNC V simd_max(V x, V y) { V r = x; __SIMD_EACH(N, r[i] = x[i] > y[i] ? x[i] : y[i]) return r; } \
    SIMD_CFUNC V simd_clamp(V x, V lo, V hi) { return simd_min(simd_max(x, lo), hi); } \
    SIMD_CFUNC S simd_reduce_add(V x) { S r = 0; __SIMD_EACH(N, r += x[i]) return r; } \
    SIMD_CFUNC S simd_reduce_min(V x) { S r = x[0]; __SIMD_EACH(N, r = x[i] < r ? x[i] : r) return r; } \
    SIMD_CFUNC S simd_reduce_max(V x) { S r = x[0]; __SIMD_EACH(N, r = x[i] > r ? x[i] : r) return r; }
#define __SIMD_SIGNED_VECTOR(V, N) \
    SIMD_CFUNC V simd_abs(V x) { V r = x; __SIMD_EACH(N, r[i] = x[i] < 0 ? -x[i] : x[i]) return r; }
__SIMD_INT_VECTOR(simd_int2, int, 2)
__SIMD_INT_VECTOR(simd_int3, int, 3)
__SIMD_INT_VECTOR(simd_int4, int, 4)
__SIMD_INT_VECTOR(simd_uint2, unsigned int, 2)
__SIMD_INT_VECTOR(simd_uint3, unsigned int, 3)
__SIMD_INT_VECTOR(simd_uint4, unsigned int, 4)
__SIMD_SIGNED_VECTOR(simd_int2, 2)
__SIMD_SIGNED_VECTOR(simd_int3, 3)
__SIMD_SIGNED_VECTOR(simd_int4, 4)
#undef __SIMD_INT_VECTOR
#undef __SIMD_SIGNED_VECTOR

/* MARK: making vectors */

#define __SIMD_MAKE(P, S) \
    SIMD_CFUNC simd_##P##2 simd_make_##P##2(S x, S y) { simd_##P##2 r = { x, y }; return r; } \
    SIMD_CFUNC simd_##P##3 simd_make_##P##3(S x, S y, S z) { simd_##P##3 r = { x, y, z }; return r; } \
    SIMD_CFUNC simd_##P##4 simd_make_##P##4(S x, S y, S z, S w) { simd_##P##4 r = { x, y, z, w }; return r; } \
    SIMD_CFUNC simd_##P##2 simd_make_##P##2(simd_##P##3 v) { return v.xy; } \
    SIMD_CFUNC simd_##P##2 simd_make_##P##2(simd_##P##4 v) { return v.xy; } \
    SIMD_CFUNC simd_##P##3 simd_make_##P##3(simd_##P##2 v, S z) { simd_##P##3 r = { v.x, v.y, z }; return r; } \
    SIMD_CFUNC simd_##P##3 simd_make_##P##3(S x, simd_##P##2 v) { simd_##P##3 r = { x, v.x, v.y }; return r; } \
    SIMD_CFUNC simd_##P##3 simd_make_##P##3(simd_##P##4 v) { return v.xyz; } \
    SIMD_CFUNC simd_##P##4 simd_make_##P##4(simd_##P##3 v, S w) { simd_##P##4 r = { v.x, v.y, v.z, w }; return r; } \
    SIMD_CFUNC simd_##P##4 simd_make_##P##4(S x, simd_##P##3 v) { simd_##P##4 r = { x, v.x, v.y, v.z }; return r; } \
    SIMD_CFUNC simd_##P##4 simd_make_##P##4(simd_##P##2 a, simd_##P##2 b) { simd_##P##4 r = { a.x, a.y, b.x, b.y }; return r; }
__SIMD_MAKE(float, float)
__SIMD_MAKE(double, double)
__SIMD_MAKE(int, int)
__SIMD_MAKE(uint, unsigned int)
#undef __SIMD_MAKE

/* MARK: functions on matrices */

/* P the lane type's name, S the lane type, C columns, R rows */
#define __SIMD_MATRIX_FUNCS(P, S, C, R) \
    SIMD_CFUNC simd_##P##C##x##R simd_add(simd_##P##C##x##R a, simd_##P##C##x##R b) { \
        __SIMD_EACH(C, a.columns[i] += b.columns[i]) return a; } \
    SIMD_CFUNC simd_##P##C##x##R simd_sub(simd_##P##C##x##R a, simd_##P##C##x##R b) { \
        __SIMD_EACH(C, a.columns[i] -= b.columns[i]) return a; } \
    SIMD_CFUNC simd_##P##C##x##R simd_mul(S s, simd_##P##C##x##R a) { __SIMD_EACH(C, a.columns[i] *= s) return a; } \
    SIMD_CFUNC simd_##P##C##x##R simd_mul(simd_##P##C##x##R a, S s) { return simd_mul(s, a); } \
    SIMD_CFUNC simd_##P##C##x##R simd_linear_combination(S s, simd_##P##C##x##R a, S t, simd_##P##C##x##R b) { \
        return simd_add(simd_mul(s, a), simd_mul(t, b)); } \
    SIMD_CFUNC simd_##P##R simd_mul(simd_##P##C##x##R a, simd_##P##C v) { \
        simd_##P##R r = 0; __SIMD_EACH(C, r += v[i] * a.columns[i]) return r; } \
    SIMD_CFUNC simd_##P##C simd_mul(simd_##P##R v, simd_##P##C##x##R a) { \
        simd_##P##C r = 0; __SIMD_EACH(C, r[i] = simd_dot(v, a.columns[i])) return r; } \
    SIMD_CFUNC simd_##P##R##x##C simd_transpose(simd_##P##C##x##R a) { \
        simd_##P##R##x##C t; for (int c = 0; c < C; c++) for (int r = 0; r < R; r++) t.columns[r][c] = a.columns[c][r]; \
        return t; } \
    SIMD_CFUNC simd_bool simd_equal(simd_##P##C##x##R a, simd_##P##C##x##R b) { \
        for (int c = 0; c < C; c++) for (int r = 0; r < R; r++) if (!(a.columns[c][r] == b.columns[c][r])) return false; \
        return true; } \
    SIMD_CFUNC simd_bool simd_almost_equal_elements(simd_##P##C##x##R a, simd_##P##C##x##R b, S tol) { \
        for (int c = 0; c < C; c++) for (int r = 0; r < R; r++) \
            if (!(fabs(a.columns[c][r] - b.columns[c][r]) <= tol)) return false; \
        return true; } \
    SIMD_CFUNC simd_bool simd_almost_equal_elements_relative(simd_##P##C##x##R a, simd_##P##C##x##R b, S tol) { \
        for (int c = 0; c < C; c++) for (int r = 0; r < R; r++) \
            if (!(fabs(a.columns[c][r] - b.columns[c][r]) <= tol * fabs(a.columns[c][r]))) return false; \
        return true; }
#define __SIMD_MATRIX_ALL(P, S) \
    __SIMD_MATRIX_FUNCS(P, S, 2, 2) __SIMD_MATRIX_FUNCS(P, S, 2, 3) __SIMD_MATRIX_FUNCS(P, S, 2, 4) \
    __SIMD_MATRIX_FUNCS(P, S, 3, 2) __SIMD_MATRIX_FUNCS(P, S, 3, 3) __SIMD_MATRIX_FUNCS(P, S, 3, 4) \
    __SIMD_MATRIX_FUNCS(P, S, 4, 2) __SIMD_MATRIX_FUNCS(P, S, 4, 3) __SIMD_MATRIX_FUNCS(P, S, 4, 4)
__SIMD_MATRIX_ALL(float, float)
__SIMD_MATRIX_ALL(double, double)
#undef __SIMD_MATRIX_ALL
#undef __SIMD_MATRIX_FUNCS

/* a (C columns of R rows) times b (K columns of C rows): K columns of R rows */
#define __SIMD_MATMUL(P, C, R, K) \
    SIMD_CFUNC simd_##P##K##x##R simd_mul(simd_##P##C##x##R a, simd_##P##K##x##C b) { \
        simd_##P##K##x##R m; __SIMD_EACH(K, m.columns[i] = simd_mul(a, b.columns[i])) return m; }
#define __SIMD_MATMUL_K(P, C, R) __SIMD_MATMUL(P, C, R, 2) __SIMD_MATMUL(P, C, R, 3) __SIMD_MATMUL(P, C, R, 4)
#define __SIMD_MATMUL_ALL(P) \
    __SIMD_MATMUL_K(P, 2, 2) __SIMD_MATMUL_K(P, 2, 3) __SIMD_MATMUL_K(P, 2, 4) \
    __SIMD_MATMUL_K(P, 3, 2) __SIMD_MATMUL_K(P, 3, 3) __SIMD_MATMUL_K(P, 3, 4) \
    __SIMD_MATMUL_K(P, 4, 2) __SIMD_MATMUL_K(P, 4, 3) __SIMD_MATMUL_K(P, 4, 4)
__SIMD_MATMUL_ALL(float)
__SIMD_MATMUL_ALL(double)
#undef __SIMD_MATMUL_ALL
#undef __SIMD_MATMUL_K
#undef __SIMD_MATMUL

/* square matrices: building them, their determinants and inverses */
#define __SIMD_SQUARE(P, S) \
    SIMD_CFUNC simd_##P##2x2 simd_matrix(simd_##P##2 c0, simd_##P##2 c1) { simd_##P##2x2 m = { { c0, c1 } }; return m; } \
    SIMD_CFUNC simd_##P##3x3 simd_matrix(simd_##P##3 c0, simd_##P##3 c1, simd_##P##3 c2) { \
        simd_##P##3x3 m = { { c0, c1, c2 } }; return m; } \
    SIMD_CFUNC simd_##P##4x4 simd_matrix(simd_##P##4 c0, simd_##P##4 c1, simd_##P##4 c2, simd_##P##4 c3) { \
        simd_##P##4x4 m = { { c0, c1, c2, c3 } }; return m; } \
    SIMD_CFUNC simd_##P##2x2 simd_diagonal_matrix(simd_##P##2 d) { \
        simd_##P##2x2 m = { { { d.x, 0 }, { 0, d.y } } }; return m; } \
    SIMD_CFUNC simd_##P##3x3 simd_diagonal_matrix(simd_##P##3 d) { \
        simd_##P##3x3 m = { { { d.x, 0, 0 }, { 0, d.y, 0 }, { 0, 0, d.z } } }; return m; } \
    SIMD_CFUNC simd_##P##4x4 simd_diagonal_matrix(simd_##P##4 d) { \
        simd_##P##4x4 m = { { { d.x, 0, 0, 0 }, { 0, d.y, 0, 0 }, { 0, 0, d.z, 0 }, { 0, 0, 0, d.w } } }; return m; } \
    SIMD_CFUNC S simd_determinant(simd_##P##2x2 m) { \
        return m.columns[0].x * m.columns[1].y - m.columns[1].x * m.columns[0].y; } \
    SIMD_CFUNC S simd_determinant(simd_##P##3x3 m) { \
        return simd_dot(m.columns[0], simd_cross(m.columns[1], m.columns[2])); } \
    SIMD_CFUNC S simd_determinant(simd_##P##4x4 m) { \
        simd_##P##4 a = m.columns[0], b = m.columns[1], c = m.columns[2], d = m.columns[3]; \
        S s0 = a.x * b.y - b.x * a.y, s1 = a.x * b.z - b.x * a.z, s2 = a.x * b.w - b.x * a.w; \
        S s3 = a.y * b.z - b.y * a.z, s4 = a.y * b.w - b.y * a.w, s5 = a.z * b.w - b.z * a.w; \
        S c5 = c.z * d.w - d.z * c.w, c4 = c.y * d.w - d.y * c.w, c3 = c.y * d.z - d.y * c.z; \
        S c2 = c.x * d.w - d.x * c.w, c1 = c.x * d.z - d.x * c.z, c0 = c.x * d.y - d.x * c.y; \
        return s0 * c5 - s1 * c4 + s2 * c3 + s3 * c2 - s4 * c1 + s5 * c0; } \
    SIMD_CFUNC simd_##P##2x2 simd_inverse(simd_##P##2x2 m) { \
        S inv = 1 / simd_determinant(m); \
        simd_##P##2x2 r = { { { m.columns[1].y * inv, -m.columns[0].y * inv }, \
                              { -m.columns[1].x * inv, m.columns[0].x * inv } } }; \
        return r; } \
    SIMD_CFUNC simd_##P##3x3 simd_inverse(simd_##P##3x3 m) { \
        simd_##P##3 a = m.columns[0], b = m.columns[1], c = m.columns[2]; \
        simd_##P##3 r0 = simd_cross(b, c), r1 = simd_cross(c, a), r2 = simd_cross(a, b); \
        S inv = 1 / simd_dot(a, r0); \
        simd_##P##3x3 rows = { { r0 * inv, r1 * inv, r2 * inv } }; \
        return simd_transpose(rows); } \
    SIMD_CFUNC simd_##P##4x4 simd_inverse(simd_##P##4x4 m) { \
        simd_##P##4 a = m.columns[0], b = m.columns[1], c = m.columns[2], d = m.columns[3]; \
        S s0 = a.x * b.y - b.x * a.y, s1 = a.x * b.z - b.x * a.z, s2 = a.x * b.w - b.x * a.w; \
        S s3 = a.y * b.z - b.y * a.z, s4 = a.y * b.w - b.y * a.w, s5 = a.z * b.w - b.z * a.w; \
        S c5 = c.z * d.w - d.z * c.w, c4 = c.y * d.w - d.y * c.w, c3 = c.y * d.z - d.y * c.z; \
        S c2 = c.x * d.w - d.x * c.w, c1 = c.x * d.z - d.x * c.z, c0 = c.x * d.y - d.x * c.y; \
        S inv = 1 / (s0 * c5 - s1 * c4 + s2 * c3 + s3 * c2 - s4 * c1 + s5 * c0); \
        simd_##P##4x4 r; \
        r.columns[0].x = ( b.y * c5 - b.z * c4 + b.w * c3) * inv; \
        r.columns[0].y = (-a.y * c5 + a.z * c4 - a.w * c3) * inv; \
        r.columns[0].z = ( d.y * s5 - d.z * s4 + d.w * s3) * inv; \
        r.columns[0].w = (-c.y * s5 + c.z * s4 - c.w * s3) * inv; \
        r.columns[1].x = (-b.x * c5 + b.z * c2 - b.w * c1) * inv; \
        r.columns[1].y = ( a.x * c5 - a.z * c2 + a.w * c1) * inv; \
        r.columns[1].z = (-d.x * s5 + d.z * s2 - d.w * s1) * inv; \
        r.columns[1].w = ( c.x * s5 - c.z * s2 + c.w * s1) * inv; \
        r.columns[2].x = ( b.x * c4 - b.y * c2 + b.w * c0) * inv; \
        r.columns[2].y = (-a.x * c4 + a.y * c2 - a.w * c0) * inv; \
        r.columns[2].z = ( d.x * s4 - d.y * s2 + d.w * s0) * inv; \
        r.columns[2].w = (-c.x * s4 + c.y * s2 - c.w * s0) * inv; \
        r.columns[3].x = (-b.x * c3 + b.y * c1 - b.z * c0) * inv; \
        r.columns[3].y = ( a.x * c3 - a.y * c1 + a.z * c0) * inv; \
        r.columns[3].z = (-d.x * s3 + d.y * s1 - d.z * s0) * inv; \
        r.columns[3].w = ( c.x * s3 - c.y * s1 + c.z * s0) * inv; \
        return r; }
__SIMD_SQUARE(float, float)
__SIMD_SQUARE(double, double)
#undef __SIMD_SQUARE

static const simd_float2x2 matrix_identity_float2x2 = { { { 1, 0 }, { 0, 1 } } };
static const simd_float3x3 matrix_identity_float3x3 = { { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } } };
static const simd_float4x4 matrix_identity_float4x4 = { { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 } } };
static const simd_double2x2 matrix_identity_double2x2 = { { { 1, 0 }, { 0, 1 } } };
static const simd_double3x3 matrix_identity_double3x3 = { { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } } };
static const simd_double4x4 matrix_identity_double4x4 = { { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 } } };

/* MARK: quaternions */

/* Q the quaternion type, P the lane type's name, S the lane type, F the libm suffix */
#define __SIMD_QUATERNION(Q, P, S, F) \
    SIMD_CFUNC Q simd_quaternion(simd_##P##4 v) { Q q = { v }; return q; } \
    SIMD_CFUNC Q simd_quaternion(S ix, S iy, S iz, S r) { return simd_quaternion(simd_make_##P##4(ix, iy, iz, r)); } \
    /* from the real part and the imaginary vector */ \
    SIMD_CFUNC Q __simd_quaternion_ri(S r, simd_##P##3 imag) { return simd_quaternion(simd_make_##P##4(imag, r)); } \
    /* a rotation by angle radians about a unit axis */ \
    SIMD_CFUNC Q simd_quaternion(S angle, simd_##P##3 axis) { \
        return __simd_quaternion_ri(cos##F(angle / 2), axis * sin##F(angle / 2)); } \
    SIMD_CFUNC S simd_real(Q q) { return q.vector.w; } \
    SIMD_CFUNC simd_##P##3 simd_imag(Q q) { return q.vector.xyz; } \
    SIMD_CFUNC S simd_dot(Q p, Q q) { return simd_dot(p.vector, q.vector); } \
    SIMD_CFUNC S simd_length(Q q) { return simd_length(q.vector); } \
    SIMD_CFUNC Q simd_normalize(Q q) { return simd_quaternion(simd_normalize(q.vector)); } \
    SIMD_CFUNC Q simd_add(Q p, Q q) { return simd_quaternion(p.vector + q.vector); } \
    SIMD_CFUNC Q simd_sub(Q p, Q q) { return simd_quaternion(p.vector - q.vector); } \
    SIMD_CFUNC Q simd_negate(Q q) { return simd_quaternion(-q.vector); } \
    SIMD_CFUNC Q simd_mul(Q q, S s) { return simd_quaternion(q.vector * s); } \
    SIMD_CFUNC Q simd_mul(S s, Q q) { return simd_quaternion(q.vector * s); } \
    SIMD_CFUNC Q simd_mul(Q p, Q q) { \
        S pr = p.vector.w, qr = q.vector.w; simd_##P##3 pv = p.vector.xyz, qv = q.vector.xyz; \
        return __simd_quaternion_ri(pr * qr - simd_dot(pv, qv), pr * qv + qr * pv + simd_cross(pv, qv)); } \
    SIMD_CFUNC Q simd_conjugate(Q q) { return simd_quaternion(q.vector * (simd_##P##4){ -1, -1, -1, 1 }); } \
    SIMD_CFUNC Q simd_inverse(Q q) { return simd_mul(simd_conjugate(q), 1 / simd_dot(q, q)); } \
    SIMD_CFUNC S simd_angle(Q q) { return 2 * atan2##F(simd_length(q.vector.xyz), q.vector.w); } \
    SIMD_CFUNC simd_##P##3 simd_axis(Q q) { \
        S l = simd_length(q.vector.xyz); return l > 0 ? q.vector.xyz / l : (simd_##P##3){ 1, 0, 0 }; } \
    /* v turned by q: q v q^-1 */ \
    SIMD_CFUNC simd_##P##3 simd_act(Q q, simd_##P##3 v) { \
        return simd_mul(simd_mul(q, __simd_quaternion_ri((S)0, v)), simd_inverse(q)).vector.xyz; } \
    SIMD_CFUNC Q __tg_exp(Q q) { \
        simd_##P##3 v = q.vector.xyz; S l = simd_length(v), e = exp##F(q.vector.w); \
        simd_##P##3 dir = l > 0 ? v / l : (simd_##P##3)0; \
        return __simd_quaternion_ri(e * cos##F(l), e * sin##F(l) * dir); } \
    SIMD_CFUNC Q __tg_log(Q q) { \
        simd_##P##3 v = q.vector.xyz; S l = simd_length(v), n = simd_length(q); \
        simd_##P##3 dir = l > 0 ? v / l : (simd_##P##3)0; \
        return __simd_quaternion_ri(log##F(n), acos##F(q.vector.w / n) * dir); } \
    /* the rotation taking unit vector from onto unit vector to */ \
    SIMD_CFUNC Q simd_quaternion(simd_##P##3 from, simd_##P##3 to) { \
        S d = simd_dot(from, to); \
        if (d < (S)-0.999999) { \
            simd_##P##3 axis = simd_cross(from, (simd_##P##3){ 1, 0, 0 }); \
            if (simd_length_squared(axis) < (S)1e-12) axis = simd_cross(from, (simd_##P##3){ 0, 1, 0 }); \
            return __simd_quaternion_ri((S)0, simd_normalize(axis)); } \
        return simd_normalize(__simd_quaternion_ri(1 + d, simd_cross(from, to))); } \
    SIMD_CFUNC simd_##P##3x3 simd_matrix3x3(Q q) { \
        S x = q.vector.x, y = q.vector.y, z = q.vector.z, w = q.vector.w; \
        simd_##P##3x3 m = { { \
            { 1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w) }, \
            { 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w) }, \
            { 2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y) } } }; \
        return m; } \
    SIMD_CFUNC simd_##P##4x4 simd_matrix4x4(Q q) { \
        simd_##P##3x3 r = simd_matrix3x3(q); \
        simd_##P##4x4 m = { { simd_make_##P##4(r.columns[0], 0), simd_make_##P##4(r.columns[1], 0), \
                              simd_make_##P##4(r.columns[2], 0), { 0, 0, 0, 1 } } }; \
        return m; } \
    /* the rotation part of a matrix, by the largest of its diagonal terms */ \
    SIMD_CFUNC Q simd_quaternion(simd_##P##3x3 m) { \
        S m00 = m.columns[0].x, m11 = m.columns[1].y, m22 = m.columns[2].z, t = m00 + m11 + m22; \
        simd_##P##4 v; \
        if (t > 0) { S s = sqrt##F(t + 1) * 2; \
            v = (simd_##P##4){ (m.columns[1].z - m.columns[2].y) / s, (m.columns[2].x - m.columns[0].z) / s, \
                               (m.columns[0].y - m.columns[1].x) / s, s / 4 }; \
        } else if (m00 > m11 && m00 > m22) { S s = sqrt##F(1 + m00 - m11 - m22) * 2; \
            v = (simd_##P##4){ s / 4, (m.columns[0].y + m.columns[1].x) / s, (m.columns[2].x + m.columns[0].z) / s, \
                               (m.columns[1].z - m.columns[2].y) / s }; \
        } else if (m11 > m22) { S s = sqrt##F(1 + m11 - m00 - m22) * 2; \
            v = (simd_##P##4){ (m.columns[0].y + m.columns[1].x) / s, s / 4, (m.columns[1].z + m.columns[2].y) / s, \
                               (m.columns[2].x - m.columns[0].z) / s }; \
        } else { S s = sqrt##F(1 + m22 - m00 - m11) * 2; \
            v = (simd_##P##4){ (m.columns[2].x + m.columns[0].z) / s, (m.columns[1].z + m.columns[2].y) / s, s / 4, \
                               (m.columns[0].y - m.columns[1].x) / s }; } \
        return simd_quaternion(v); } \
    SIMD_CFUNC Q simd_quaternion(simd_##P##4x4 m) { \
        simd_##P##3x3 r = { { m.columns[0].xyz, m.columns[1].xyz, m.columns[2].xyz } }; \
        return simd_quaternion(r); } \
    /* along the shorter arc from q0 to q1, t from 0 to 1 */ \
    SIMD_CFUNC Q simd_slerp(Q q0, Q q1, S t) { \
        S d = simd_dot(q0, q1); \
        if (d < 0) { q1 = simd_negate(q1); d = -d; } \
        if (d > (S)0.9995) return simd_normalize(simd_quaternion(simd_mix(q0.vector, q1.vector, t))); \
        S th = acos##F(d), s = sin##F(th); \
        return simd_quaternion((sin##F((1 - t) * th) / s) * q0.vector + (sin##F(t * th) / s) * q1.vector); } \
    /* along the longer arc */ \
    SIMD_CFUNC Q simd_slerp_longest(Q q0, Q q1, S t) { \
        S d = simd_dot(q0, q1); \
        if (d > 0) { q1 = simd_negate(q1); d = -d; } \
        if (d < (S)-0.9995) return simd_normalize(simd_quaternion(simd_mix(q0.vector, q1.vector, t))); \
        S th = acos##F(d), s = sin##F(th); \
        return simd_quaternion((sin##F((1 - t) * th) / s) * q0.vector + (sin##F(t * th) / s) * q1.vector); }
__SIMD_QUATERNION(simd_quatf, float, float, f)
__SIMD_QUATERNION(simd_quatd, double, double, )
#undef __SIMD_QUATERNION

#undef __SIMD_EACH

#endif /* SIMD_SIMD_H */
