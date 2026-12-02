/*
Binary logarithm approximations

Copyright 2026 Ahmet Inan <inan@aicodix.de>
*/

#pragma once

namespace DSP {

// for x > 0 and normal: the exponent of x, and the series of atanh for the
// logarithm of the mantissa, scaled to between the square roots of a half
// and of two, so the series converges fast. Off by at most about 2e-7 of
// the larger of one and the exact value, a few units in the last place
inline float log2(float x)
{
	static_assert(sizeof(unsigned) == sizeof(float), "unsigned and float must have the same size");
	static constexpr float
		// 2/l(2)
		scale = 2.885390081777926814719849362003022140525,
		inv3 = 1.f / 3.f, inv5 = 1.f / 5.f, inv7 = 1.f / 7.f;
	unsigned bits = __builtin_bit_cast(unsigned, x);
	int exp = int(bits >> 23) - 127;
	bits = (bits & 0x007fffffu) | 0x3f800000u;
	// above the square root of two, halve it
	if (bits > 0x3fb504f3u) {
		bits -= 0x00800000u;
		++exp;
	}
	float m = __builtin_bit_cast(float, bits);
	float s = (m - 1.f) / (m + 1.f), ss = s * s;
	return float(exp) + scale * s * (ss * (ss * (ss * inv7 + inv5) + inv3) + 1.f);
}

// the same for double, with more terms. Off by at most about 4e-16 of the
// larger of one and the exact value
inline double log2(double x)
{
	static_assert(sizeof(unsigned long long) == sizeof(double), "unsigned long long and double must have the same size");
	static constexpr double
		scale = 2.885390081777926814719849362003022140525,
		inv3 = 1. / 3., inv5 = 1. / 5., inv7 = 1. / 7., inv9 = 1. / 9., inv11 = 1. / 11.,
		inv13 = 1. / 13., inv15 = 1. / 15., inv17 = 1. / 17., inv19 = 1. / 19.;
	unsigned long long bits = __builtin_bit_cast(unsigned long long, x);
	int exp = int(bits >> 52) - 1023;
	bits = (bits & 0x000fffffffffffffull) | 0x3ff0000000000000ull;
	if (bits > 0x3ff6a09e667f3bccull) {
		bits -= 0x0010000000000000ull;
		++exp;
	}
	double m = __builtin_bit_cast(double, bits);
	double s = (m - 1.) / (m + 1.), ss = s * s;
	return double(exp) + scale * s * (ss * (ss * (ss * (ss * (ss * (ss * (ss * (ss * (ss *
		inv19 + inv17) + inv15) + inv13) + inv11) + inv9) + inv7) + inv5) + inv3) + 1.);
}

}
