/*
Mixed-radix decimation-in-time fast Fourier transform

Copyright 2018 Ahmet Inan <inan@aicodix.de>
*/

#pragma once

#include "unit_circle.hh"
#include "const.hh"

namespace DSP {
namespace FFT {

template <typename TYPE>
static constexpr TYPE rsqrt2(TYPE a)
{
	return Const<TYPE>::InvSqrtTwo() * a;
}

template <int n, int N, typename TYPE>
static constexpr TYPE cx(TYPE a)
{
	return UnitCircle<typename TYPE::value_type>::cos(n, N) * a;
}

template <int n, int N, typename TYPE>
static constexpr TYPE sx(TYPE a)
{
	return UnitCircle<typename TYPE::value_type>::sin(n, N) * a;
}

template <typename TYPE>
static inline TYPE fiddle(TYPE a, TYPE b)
{
	TYPE c(a + b), d(a - b);
	return TYPE(d.real() + c.imag(), d.imag() - c.real());
}

template <typename TYPE>
static inline TYPE twiddle(TYPE a, TYPE b)
{
	return TYPE(a.imag() - b.imag(), b.real() - a.real());
}

static constexpr int pow2(int N)
{
	return !(N & (N - 1));
}

static constexpr int pow4(int N)
{
	return pow2(N) && (N & 0x55555555);
}

static constexpr int pow8(int N)
{
	return pow2(N) && (N & 0x49249249);
}

// largest prime factor above seven or one if there is none
static constexpr int prime(int N)
{
	for (int P = 2; P < 11; ++P)
		while (!(N % P))
			N /= P;
	for (int P = 11; P * P <= N;) {
		if (N % P)
			P += 2;
		else
			N /= P;
	}
	return N;
}

static constexpr int split(int N)
{
	return
		(prime(N) > 1) ? prime(N) :
		(!(N % 7)) ? 7 :
		(!(N % 5)) ? 5 :
		(!(N % 3)) ? 3 :
		(!(N % 8) && pow8(N)) ? 8 :
		(!(N % 8) && pow8(N / 2)) ? 2 :
		(!(N % 4) && pow4(N)) ? 4 :
		(!(N % 2)) ? 2 :
		1;
}

template <int RADIX, typename VALUE>
struct Table
{
	static const int HALF = RADIX / 2;
	VALUE cos[HALF][HALF], sin[HALF][HALF];
	constexpr Table() : cos(), sin()
	{
		for (int i = 0; i < HALF; ++i) {
			for (int j = 0; j < HALF; ++j) {
				cos[i][j] = UnitCircle<VALUE>::cos((i+1)*(j+1)%RADIX, RADIX);
				sin[i][j] = UnitCircle<VALUE>::sin((i+1)*(j+1)%RADIX, RADIX);
			}
		}
	}
};

// generic one for the larger primes, the others are specialized below
template <int RADIX, int BINS, int STRIDE, typename TYPE, int SIGN>
struct Dit
{
	static_assert(RADIX < 128, "prime factors of BINS must be smaller than 128");
	typedef typename TYPE::value_type value_type;
	static const int QUOTIENT = BINS / RADIX;
	static const int HALF = RADIX / 2;
	static constexpr Table<RADIX, value_type> table{};
	static inline void dft(TYPE *out, const TYPE *in)
	{
		value_type ar[HALF], ai[HALF], tr[HALF], ti[HALF];
		TYPE sum(in[0]);
		for (int i = 0; i < HALF; ++i) {
			TYPE a(in[1+i] + in[RADIX-1-i]), t(twiddle(in[1+i], in[RADIX-1-i]));
			ar[i] = a.real();
			ai[i] = a.imag();
			tr[i] = t.real();
			ti[i] = t.imag();
			sum += a;
		}
		out[0] = sum;
		for (int k = 0; k < HALF; ++k) {
			value_type cr = in[0].real(), ci = in[0].imag(), sr = 0, si = 0;
			for (int i = 0; i < HALF; ++i) {
				cr += table.cos[k][i] * ar[i];
				ci += table.cos[k][i] * ai[i];
				sr += table.sin[k][i] * tr[i];
				si += table.sin[k][i] * ti[i];
			}
			TYPE c(cr, ci), s(sr, si);
			out[(SIGN > 0 ? 1+k : RADIX-1-k) * QUOTIENT] = c - s;
			out[(SIGN > 0 ? RADIX-1-k : 1+k) * QUOTIENT] = c + s;
		}
	}
	static void dit(TYPE *out, const TYPE *in, const TYPE *z)
	{
		TYPE tmp[RADIX];
		if constexpr (QUOTIENT == 1) {
			for (int i = 0; i < RADIX; ++i)
				tmp[i] = in[i * STRIDE];
			dft(out, tmp);
		} else {
			for (int o = 0, i = 0; o < BINS; o += QUOTIENT, i += STRIDE)
				Dit<split(QUOTIENT), QUOTIENT, RADIX * STRIDE, TYPE, SIGN>::dit(out + o, in + i, z);
			for (int k = 0; k < QUOTIENT; ++k) {
				tmp[0] = out[k];
				for (int i = 1; i < RADIX; ++i)
					tmp[i] = z[i * k * STRIDE] * out[k + i * QUOTIENT];
				dft(out + k, tmp);
			}
		}
	}
};

template <int STRIDE, typename TYPE, int SIGN>
struct Dit<1, 1, STRIDE, TYPE, SIGN>
{
	static inline void dit(TYPE *out, const TYPE *in, const TYPE *)
	{
		*out = *in;
	}
};

template <int STRIDE, typename TYPE, int SIGN>
struct Dit<2, 2, STRIDE, TYPE, SIGN>
{
	static inline void dft(TYPE *out0, TYPE *out1, TYPE in0, TYPE in1)
	{
		*out0 = in0 + in1;
		*out1 = in0 - in1;
	}
	static inline void dit(TYPE *out, const TYPE *in, const TYPE *)
	{
		dft(out, out + 1, in[0], in[STRIDE]);
	}
};

template <int BINS, int STRIDE, typename TYPE, int SIGN>
struct Dit<2, BINS, STRIDE, TYPE, SIGN>
{
	static const int RADIX = 2;
	static const int QUOTIENT = BINS / RADIX;
	static void dit(TYPE *out, const TYPE *in, const TYPE *z)
	{
		for (int o = 0, i = 0; o < BINS; o += QUOTIENT, i += STRIDE)
			Dit<split(QUOTIENT), QUOTIENT, RADIX * STRIDE, TYPE, SIGN>::dit(out + o, in + i, z);
		for (int k0 = 0, k1 = QUOTIENT, l1 = 0; k0 < QUOTIENT; ++k0, ++k1, l1 += STRIDE)
			Dit<RADIX, RADIX, STRIDE, TYPE, SIGN>::dft(out + k0, out + k1, out[k0], z[l1] * out[k1]);
	}
};

template <int STRIDE, typename TYPE>
struct Dit<3, 3, STRIDE, TYPE, -1>
{
	static inline void dft(TYPE *out0, TYPE *out1, TYPE *out2,
			TYPE in0, TYPE in1, TYPE in2)
	{
		Dit<3, 3, STRIDE, TYPE, 1>::dft(out0, out2, out1,
			in0, in1, in2);
	}
	static inline void dit(TYPE *out, const TYPE *in, const TYPE *)
	{
		dft(out, out + 1, out + 2,
			in[0], in[STRIDE], in[2 * STRIDE]);
	}
};

template <int STRIDE, typename TYPE>
struct Dit<3, 3, STRIDE, TYPE, 1>
{
	static inline void dft(TYPE *out0, TYPE *out1, TYPE *out2,
			TYPE in0, TYPE in1, TYPE in2)
	{
		TYPE a1(in1 + in2), t1(twiddle(in1, in2));
		TYPE c1(cx<1,3>(a1));
		TYPE s1(sx<1,3>(t1));
		*out0 = in0 + a1;
		*out1 = in0 + c1 - s1;
		*out2 = in0 + c1 + s1;
	}
	static inline void dit(TYPE *out, const TYPE *in, const TYPE *)
	{
		dft(out, out + 1, out + 2,
			in[0], in[STRIDE], in[2 * STRIDE]);
	}
};

template <int BINS, int STRIDE, typename TYPE, int SIGN>
struct Dit<3, BINS, STRIDE, TYPE, SIGN>
{
	static const int RADIX = 3;
	static const int QUOTIENT = BINS / RADIX;
	static void dit(TYPE *out, const TYPE *in, const TYPE *z)
	{
		for (int o = 0, i = 0; o < BINS; o += QUOTIENT, i += STRIDE)
			Dit<split(QUOTIENT), QUOTIENT, RADIX * STRIDE, TYPE, SIGN>::dit(out + o, in + i, z);
		for (int k0 = 0, k1 = QUOTIENT, k2 = 2 * QUOTIENT,
				l1 = 0, l2 = 0;
				k0 < QUOTIENT;
				++k0, ++k1, ++k2,
				l1 += STRIDE, l2 += 2 * STRIDE)
			Dit<RADIX, RADIX, STRIDE, TYPE, SIGN>::dft(out + k0, out + k1, out + k2,
				out[k0], z[l1] * out[k1], z[l2] * out[k2]);
	}
};

template <int STRIDE, typename TYPE>
struct Dit<4, 4, STRIDE, TYPE, -1>
{
	static inline void dft(TYPE *out0, TYPE *out1, TYPE *out2, TYPE *out3,
			TYPE in0, TYPE in1, TYPE in2, TYPE in3)
	{
		Dit<4, 4, STRIDE, TYPE, 1>::dft(out0, out3, out2, out1,
			in0, in1, in2, in3);
	}
	static inline void dit(TYPE *out, const TYPE *in, const TYPE *)
	{
		dft(out, out + 1, out + 2, out + 3,
			in[0], in[STRIDE], in[2 * STRIDE], in[3 * STRIDE]);
	}
};

template <int STRIDE, typename TYPE>
struct Dit<4, 4, STRIDE, TYPE, 1>
{
	static inline void dft(TYPE *out0, TYPE *out1, TYPE *out2, TYPE *out3,
			TYPE in0, TYPE in1, TYPE in2, TYPE in3)
	{
		TYPE a(in0 + in2), b(in0 - in2);
		TYPE c(in1 + in3), d(twiddle(in1, in3));
		*out0 = a + c;
		*out1 = b - d;
		*out2 = a - c;
		*out3 = b + d;
	}
	static inline void dit(TYPE *out, const TYPE *in, const TYPE *)
	{
		dft(out, out + 1, out + 2, out + 3,
			in[0], in[STRIDE], in[2 * STRIDE], in[3 * STRIDE]);
	}
};

template <int BINS, int STRIDE, typename TYPE, int SIGN>
struct Dit<4, BINS, STRIDE, TYPE, SIGN>
{
	static const int RADIX = 4;
	static const int QUOTIENT = BINS / RADIX;
	static void dit(TYPE *out, const TYPE *in, const TYPE *z)
	{
		for (int o = 0, i = 0; o < BINS; o += QUOTIENT, i += STRIDE)
			Dit<split(QUOTIENT), QUOTIENT, RADIX * STRIDE, TYPE, SIGN>::dit(out + o, in + i, z);
		for (int k0 = 0, k1 = QUOTIENT, k2 = 2 * QUOTIENT, k3 = 3 * QUOTIENT,
				l1 = 0, l2 = 0, l3 = 0;
				k0 < QUOTIENT;
				++k0, ++k1, ++k2, ++k3,
				l1 += STRIDE, l2 += 2 * STRIDE, l3 += 3 * STRIDE)
			Dit<RADIX, RADIX, STRIDE, TYPE, SIGN>::dft(out + k0, out + k1, out + k2, out + k3,
				out[k0], z[l1] * out[k1], z[l2] * out[k2], z[l3] * out[k3]);
	}
};

template <int STRIDE, typename TYPE>
struct Dit<5, 5, STRIDE, TYPE, -1>
{
	static inline void dft(TYPE *out0, TYPE *out1, TYPE *out2, TYPE *out3, TYPE *out4,
			TYPE in0, TYPE in1, TYPE in2, TYPE in3, TYPE in4)
	{
		Dit<5, 5, STRIDE, TYPE, 1>::dft(out0, out4, out3, out2, out1,
			in0, in1, in2, in3, in4);
	}
	static inline void dit(TYPE *out, const TYPE *in, const TYPE *)
	{
		dft(out, out + 1, out + 2, out + 3, out + 4,
			in[0], in[STRIDE], in[2 * STRIDE], in[3 * STRIDE], in[4 * STRIDE]);
	}
};

template <int STRIDE, typename TYPE>
struct Dit<5, 5, STRIDE, TYPE, 1>
{
	static inline void dft(TYPE *out0, TYPE *out1, TYPE *out2, TYPE *out3, TYPE *out4,
			TYPE in0, TYPE in1, TYPE in2, TYPE in3, TYPE in4)
	{
		TYPE a1(in1 + in4), t1(twiddle(in1, in4));
		TYPE a2(in2 + in3), t2(twiddle(in2, in3));
		TYPE c1(cx<1,5>(a1) + cx<2,5>(a2));
		TYPE s1(sx<1,5>(t1) + sx<2,5>(t2));
		TYPE c2(cx<2,5>(a1) + cx<1,5>(a2));
		TYPE s2(sx<2,5>(t1) - sx<1,5>(t2));
		*out0 = in0 + a1 + a2;
		*out1 = in0 + c1 - s1;
		*out2 = in0 + c2 - s2;
		*out3 = in0 + c2 + s2;
		*out4 = in0 + c1 + s1;
	}
	static inline void dit(TYPE *out, const TYPE *in, const TYPE *)
	{
		dft(out, out + 1, out + 2, out + 3, out + 4,
			in[0], in[STRIDE], in[2 * STRIDE], in[3 * STRIDE], in[4 * STRIDE]);
	}
};

template <int BINS, int STRIDE, typename TYPE, int SIGN>
struct Dit<5, BINS, STRIDE, TYPE, SIGN>
{
	static const int RADIX = 5;
	static const int QUOTIENT = BINS / RADIX;
	static void dit(TYPE *out, const TYPE *in, const TYPE *z)
	{
		for (int o = 0, i = 0; o < BINS; o += QUOTIENT, i += STRIDE)
			Dit<split(QUOTIENT), QUOTIENT, RADIX * STRIDE, TYPE, SIGN>::dit(out + o, in + i, z);
		for (int k0 = 0, k1 = QUOTIENT, k2 = 2 * QUOTIENT, k3 = 3 * QUOTIENT, k4 = 4 * QUOTIENT,
				l1 = 0, l2 = 0, l3 = 0, l4 = 0;
				k0 < QUOTIENT;
				++k0, ++k1, ++k2, ++k3, ++k4,
				l1 += STRIDE, l2 += 2 * STRIDE, l3 += 3 * STRIDE, l4 += 4 * STRIDE)
			Dit<RADIX, RADIX, STRIDE, TYPE, SIGN>::dft(out + k0, out + k1, out + k2, out + k3, out + k4,
				out[k0], z[l1] * out[k1], z[l2] * out[k2], z[l3] * out[k3], z[l4] * out[k4]);
	}
};

template <int STRIDE, typename TYPE>
struct Dit<7, 7, STRIDE, TYPE, -1>
{
	static inline void dft(TYPE *out0, TYPE *out1, TYPE *out2, TYPE *out3, TYPE *out4, TYPE *out5, TYPE *out6,
			TYPE in0, TYPE in1, TYPE in2, TYPE in3, TYPE in4, TYPE in5, TYPE in6)
	{
		Dit<7, 7, STRIDE, TYPE, 1>::dft(out0, out6, out5, out4, out3, out2, out1,
			in0, in1, in2, in3, in4, in5, in6);
	}
	static inline void dit(TYPE *out, const TYPE *in, const TYPE *)
	{
		dft(out, out + 1, out + 2, out + 3, out + 4, out + 5, out + 6,
			in[0], in[STRIDE], in[2 * STRIDE], in[3 * STRIDE], in[4 * STRIDE], in[5 * STRIDE], in[6 * STRIDE]);
	}
};

template <int STRIDE, typename TYPE>
struct Dit<7, 7, STRIDE, TYPE, 1>
{
	static inline void dft(TYPE *out0, TYPE *out1, TYPE *out2, TYPE *out3, TYPE *out4, TYPE *out5, TYPE *out6,
			TYPE in0, TYPE in1, TYPE in2, TYPE in3, TYPE in4, TYPE in5, TYPE in6)
	{
		TYPE a1(in1 + in6), t1(twiddle(in1, in6));
		TYPE a2(in2 + in5), t2(twiddle(in2, in5));
		TYPE a3(in3 + in4), t3(twiddle(in3, in4));
		TYPE c1(cx<1,7>(a1) + cx<2,7>(a2) + cx<3,7>(a3));
		TYPE s1(sx<1,7>(t1) + sx<2,7>(t2) + sx<3,7>(t3));
		TYPE c2(cx<2,7>(a1) + cx<3,7>(a2) + cx<1,7>(a3));
		TYPE s2(sx<2,7>(t1) - sx<3,7>(t2) - sx<1,7>(t3));
		TYPE c3(cx<3,7>(a1) + cx<1,7>(a2) + cx<2,7>(a3));
		TYPE s3(sx<3,7>(t1) - sx<1,7>(t2) + sx<2,7>(t3));
		*out0 = in0 + a1 + a2 + a3;
		*out1 = in0 + c1 - s1;
		*out2 = in0 + c2 - s2;
		*out3 = in0 + c3 - s3;
		*out4 = in0 + c3 + s3;
		*out5 = in0 + c2 + s2;
		*out6 = in0 + c1 + s1;
	}
	static inline void dit(TYPE *out, const TYPE *in, const TYPE *)
	{
		dft(out, out + 1, out + 2, out + 3, out + 4, out + 5, out + 6,
			in[0], in[STRIDE], in[2 * STRIDE], in[3 * STRIDE], in[4 * STRIDE], in[5 * STRIDE], in[6 * STRIDE]);
	}
};

template <int BINS, int STRIDE, typename TYPE, int SIGN>
struct Dit<7, BINS, STRIDE, TYPE, SIGN>
{
	static const int RADIX = 7;
	static const int QUOTIENT = BINS / RADIX;
	static void dit(TYPE *out, const TYPE *in, const TYPE *z)
	{
		for (int o = 0, i = 0; o < BINS; o += QUOTIENT, i += STRIDE)
			Dit<split(QUOTIENT), QUOTIENT, RADIX * STRIDE, TYPE, SIGN>::dit(out + o, in + i, z);
		for (int k0 = 0, k1 = QUOTIENT, k2 = 2 * QUOTIENT, k3 = 3 * QUOTIENT, k4 = 4 * QUOTIENT, k5 = 5 * QUOTIENT, k6 = 6 * QUOTIENT,
				l1 = 0, l2 = 0, l3 = 0, l4 = 0, l5 = 0, l6 = 0;
				k0 < QUOTIENT;
				++k0, ++k1, ++k2, ++k3, ++k4, ++k5, ++k6,
				l1 += STRIDE, l2 += 2 * STRIDE, l3 += 3 * STRIDE, l4 += 4 * STRIDE, l5 += 5 * STRIDE, l6 += 6 * STRIDE)
			Dit<RADIX, RADIX, STRIDE, TYPE, SIGN>::dft(out + k0, out + k1, out + k2, out + k3, out + k4, out + k5, out + k6,
				out[k0], z[l1] * out[k1], z[l2] * out[k2], z[l3] * out[k3], z[l4] * out[k4], z[l5] * out[k5], z[l6] * out[k6]);
	}
};

template <int STRIDE, typename TYPE>
struct Dit<8, 8, STRIDE, TYPE, -1>
{
	static inline void dft(TYPE *out0, TYPE *out1, TYPE *out2, TYPE *out3, TYPE *out4, TYPE *out5, TYPE *out6, TYPE *out7,
			TYPE in0, TYPE in1, TYPE in2, TYPE in3, TYPE in4, TYPE in5, TYPE in6, TYPE in7)
	{
		Dit<8, 8, STRIDE, TYPE, 1>::dft(out0, out7, out6, out5, out4, out3, out2, out1,
			in0, in1, in2, in3, in4, in5, in6, in7);
	}
	static inline void dit(TYPE *out, const TYPE *in, const TYPE *)
	{
		dft(out, out + 1, out + 2, out + 3, out + 4, out + 5, out + 6, out + 7,
			in[0], in[STRIDE], in[2 * STRIDE], in[3 * STRIDE], in[4 * STRIDE], in[5 * STRIDE], in[6 * STRIDE], in[7 * STRIDE]);
	}
};

template <int STRIDE, typename TYPE>
struct Dit<8, 8, STRIDE, TYPE, 1>
{
	static inline void dft(TYPE *out0, TYPE *out1, TYPE *out2, TYPE *out3, TYPE *out4, TYPE *out5, TYPE *out6, TYPE *out7,
			TYPE in0, TYPE in1, TYPE in2, TYPE in3, TYPE in4, TYPE in5, TYPE in6, TYPE in7)
	{
		TYPE a(in0 + in4), b(in0 - in4);
		TYPE c(in1 + in5), d(in1 - in5);
		TYPE e(in2 + in6), f(twiddle(in2, in6));
		TYPE g(in3 + in7), h(in3 - in7);
		TYPE cpg(c + g), tcg(twiddle(c, g));
		TYPE fdh(rsqrt2(fiddle(d, h))), fhd(rsqrt2(fiddle(h, d)));
		*out0 = a + e + cpg;
		*out1 = b - f - fhd;
		*out2 = a - e - tcg;
		*out3 = b + f - fdh;
		*out4 = a + e - cpg;
		*out5 = b - f + fhd;
		*out6 = a - e + tcg;
		*out7 = b + f + fdh;
	}
	static inline void dit(TYPE *out, const TYPE *in, const TYPE *)
	{
		dft(out, out + 1, out + 2, out + 3, out + 4, out + 5, out + 6, out + 7,
			in[0], in[STRIDE], in[2 * STRIDE], in[3 * STRIDE], in[4 * STRIDE], in[5 * STRIDE], in[6 * STRIDE], in[7 * STRIDE]);
	}
};

template <int BINS, int STRIDE, typename TYPE, int SIGN>
struct Dit<8, BINS, STRIDE, TYPE, SIGN>
{
	static const int RADIX = 8;
	static const int QUOTIENT = BINS / RADIX;
	static void dit(TYPE *out, const TYPE *in, const TYPE *z)
	{
		for (int o = 0, i = 0; o < BINS; o += QUOTIENT, i += STRIDE)
			Dit<split(QUOTIENT), QUOTIENT, RADIX * STRIDE, TYPE, SIGN>::dit(out + o, in + i, z);
		for (int k0 = 0, k1 = QUOTIENT, k2 = 2 * QUOTIENT, k3 = 3 * QUOTIENT, k4 = 4 * QUOTIENT, k5 = 5 * QUOTIENT, k6 = 6 * QUOTIENT, k7 = 7 * QUOTIENT,
				l1 = 0, l2 = 0, l3 = 0, l4 = 0, l5 = 0, l6 = 0, l7 = 0;
				k0 < QUOTIENT;
				++k0, ++k1, ++k2, ++k3, ++k4, ++k5, ++k6, ++k7,
				l1 += STRIDE, l2 += 2 * STRIDE, l3 += 3 * STRIDE, l4 += 4 * STRIDE, l5 += 5 * STRIDE, l6 += 6 * STRIDE, l7 += 7 * STRIDE)
			Dit<RADIX, RADIX, STRIDE, TYPE, SIGN>::dft(out + k0, out + k1, out + k2, out + k3, out + k4, out + k5, out + k6, out + k7,
				out[k0], z[l1] * out[k1], z[l2] * out[k2], z[l3] * out[k3], z[l4] * out[k4], z[l5] * out[k5], z[l6] * out[k6], z[l7] * out[k7]);
	}
};

}

template <int BINS, typename TYPE, int SIGN>
class FastFourierTransform
{
	TYPE factors[BINS];
public:
	typedef typename TYPE::value_type value_type;
	FastFourierTransform()
	{
		for (int n = 0; n < BINS; ++n)
			factors[n] = TYPE(UnitCircle<value_type>::cos(n, BINS), SIGN * UnitCircle<value_type>::sin(n, BINS));
	}
	inline void operator ()(TYPE *out, const TYPE *in)
	{
		FFT::Dit<FFT::split(BINS), BINS, 1, TYPE, SIGN>::dit(out, in, factors);
	}
};

template <int BINS, typename TYPE>
class RealToHalfComplexTransform
{
	static_assert(BINS%2==0, "BINS must be even");
	static const int N = BINS / 2;
	TYPE factors[N];
	TYPE A[N], B[N];
public:
	typedef typename TYPE::value_type value_type;
	RealToHalfComplexTransform()
	{
		for (int n = 0; n < N; ++n)
			factors[n] = TYPE(UnitCircle<value_type>::cos(n, N), -UnitCircle<value_type>::sin(n, N));
		for (int n = 0; n < N; ++n) {
			TYPE sincos(
				UnitCircle<value_type>::sin(n, BINS),
				UnitCircle<value_type>::cos(n, BINS)
			);
			A[n] = value_type(0.5) * (TYPE(1) - sincos);
			B[n] = value_type(0.5) * (TYPE(1) + sincos);
		}
	}
	inline void operator ()(TYPE *out, const value_type *in)
	{
		FFT::Dit<FFT::split(N), N, 1, TYPE, -1>::dit(out, reinterpret_cast<const TYPE *>(in), factors);
		out[N] = value_type(0.5) * (out[0].real() - out[0].imag());
		out[0] = value_type(0.5) * (out[0].real() + out[0].imag());
		for (int i = 1; i <= N/2; ++i) {
			TYPE tmp = out[i]*A[i] + conj(out[N-i])*B[i];
			out[N-i] = out[N-i]*A[N-i] + conj(out[i])*B[N-i];
			out[i] = tmp;
		}
	}
};

// the inverse, scaled by BINS: expects bins zero and BINS/2 halved, as they come
// from RealToHalfComplexTransform, and ignores their imaginary parts
template <int BINS, typename TYPE>
class HalfComplexToRealTransform
{
	static_assert(BINS%2==0, "BINS must be even");
	static const int N = BINS / 2;
	TYPE factors[N];
	TYPE A[N], B[N];
	TYPE temp[N];
public:
	typedef typename TYPE::value_type value_type;
	HalfComplexToRealTransform()
	{
		for (int n = 0; n < N; ++n)
			factors[n] = TYPE(UnitCircle<value_type>::cos(n, N), UnitCircle<value_type>::sin(n, N));
		for (int n = 0; n < N; ++n) {
			TYPE sincos(
				-UnitCircle<value_type>::sin(n, BINS),
				UnitCircle<value_type>::cos(n, BINS)
			);
			A[n] = TYPE(1) + sincos;
			B[n] = TYPE(1) - sincos;
		}
	}
	inline void operator ()(value_type *out, const TYPE *in)
	{
		temp[0] = value_type(2) * TYPE(in[0].real() + in[N].real(), in[0].real() - in[N].real());
		for (int i = 1; i < N; ++i)
			temp[i] = in[i]*A[i] + conj(in[N-i])*B[i];
		FFT::Dit<FFT::split(N), N, 1, TYPE, 1>::dit(reinterpret_cast<TYPE *>(out), temp, factors);
	}
};

}

