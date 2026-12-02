/*
Test for the binary logarithm approximations

Copyright 2026 Ahmet Inan <inan@aicodix.de>
*/

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>
#include "log2.hh"

// the error relative to the larger of one and the exact value, as the sum of exponent and fraction rounds
static double error(double approx, double exact)
{
	return std::abs(approx - exact) / std::max(1.0, std::abs(exact));
}

int main()
{
	// every 257th normal float, against the logarithm in double
	double max_float = 0;
	for (unsigned bits = 0x00800000u; bits < 0x7f800000u; bits += 257) {
		float x;
		std::memcpy(&x, &bits, sizeof(x));
		max_float = std::max(max_float, error(DSP::log2(x), std::log2(double(x))));
	}
	assert(max_float < 2e-7);
	// around one, where the logarithm is small, and the halving boundary
	for (float x = 0.5f; x < 2.f; x = std::nextafter(x, 2.f) + 1e-6f)
		assert(error(DSP::log2(x), std::log2(double(x))) < 2e-7);
	double max_double = 0;
	for (unsigned long long bits = 0x0010000000000000ull; bits < 0x7ff0000000000000ull; bits += 0x0000123456789abcull) {
		double x;
		std::memcpy(&x, &bits, sizeof(x));
		max_double = std::max(max_double, error(DSP::log2(x), std::log2(x)));
	}
	assert(max_double < 4e-16);
	for (double x = 0.5; x < 2.; x += 1e-6)
		assert(error(DSP::log2(x), std::log2(x)) < 4e-16);
	std::cerr << "max error float " << max_float << " double " << max_double << std::endl;
	std::cerr << "binary logarithm test passed!" << std::endl;
	return 0;
}
