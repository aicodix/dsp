/*
Test for the Frequency-domain zero padding

Copyright 2026 Ahmet Inan <inan@aicodix.de>
*/

#include <cmath>
#include <cassert>
#include <iostream>
#include <algorithm>
#include "complex.hh"
#include "fdzp.hh"

typedef DSP::Complex<float> cmplx;

cmplx tone(int k, int n, int N)
{
	double x = 2 * M_PI * k * n / N;
	return cmplx(std::cos(x), std::sin(x));
}

template <int OUTPUT, int INPUT>
void test()
{
	static DSP::FDZP<OUTPUT, INPUT, cmplx> fdzp;
	cmplx input[INPUT], output[OUTPUT];
	// each tone must come out as itself, and the one in the middle of an even length as a cosine
	for (int k = -(INPUT / 2); k <= (INPUT - 1) / 2; ++k) {
		for (int n = 0; n < INPUT; ++n)
			input[n] = tone(k, n, INPUT);
		fdzp(output, input);
		for (int n = 0; n < OUTPUT; ++n) {
			cmplx expected = tone(k, n, OUTPUT);
			if (2 * k == -INPUT)
				expected = cmplx(expected.real(), 0);
			assert(abs(output[n] - expected) < 0.00001f);
		}
	}
}

int main()
{
	test<16, 8>();
	test<10, 5>();
	test<18, 9>();
	test<9, 8>();
	test<10, 8>();
	test<8, 7>();
	test<11, 9>();
	test<48, 5>();
	std::cerr << "Frequency-domain zero padding test passed!" << std::endl;
	return 0;
}

