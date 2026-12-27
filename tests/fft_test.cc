/*
Test for the fast Fourier transforms

Copyright 2026 Ahmet Inan <inan@aicodix.de>
*/

#include <cmath>
#include <random>
#include <cassert>
#include <iostream>
#include <algorithm>
#include "complex.hh"
#include "fft.hh"

// everything here is scaled to a magnitude of about one before comparing

template <int BINS, typename VALUE>
void test(VALUE limit)
{
	typedef DSP::Complex<VALUE> cmplx;
	static DSP::FastFourierTransform<BINS, cmplx, -1> fwd;
	static DSP::FastFourierTransform<BINS, cmplx, 1> bwd;
	static DSP::RealToHalfComplexTransform<BINS, cmplx> r2c;
	static DSP::HalfComplexToRealTransform<BINS, cmplx> c2r;
	static cmplx time[BINS], freq[BINS], back[BINS], half[BINS/2+1], full[BINS];
	static VALUE real[BINS], again[BINS];
	std::default_random_engine generator(BINS);
	std::uniform_real_distribution<VALUE> uniform(-1, 1);
	VALUE root = std::sqrt(VALUE(BINS)), error = 0;
	// complex: against the definition, then back
	for (int i = 0; i < BINS; ++i)
		time[i] = cmplx(uniform(generator), uniform(generator));
	fwd(freq, time);
	for (int k = 0; k < BINS; k += 1 + BINS / 100) {
		double re = 0, im = 0;
		for (int n = 0; n < BINS; ++n) {
			double x = -2 * M_PI * ((long long)(k) * n % BINS) / BINS;
			re += time[n].real() * std::cos(x) - time[n].imag() * std::sin(x);
			im += time[n].real() * std::sin(x) + time[n].imag() * std::cos(x);
		}
		error = std::max(error, abs(freq[k] - cmplx(re, im)) / root);
	}
	bwd(back, freq);
	for (int i = 0; i < BINS; ++i)
		error = std::max(error, abs(back[i] / VALUE(BINS) - time[i]));
	// real to half complex: against the complex one, first and last bin halved
	for (int i = 0; i < BINS; ++i)
		time[i] = real[i] = uniform(generator);
	fwd(freq, time);
	r2c(half, real);
	for (int k = 0; k <= BINS/2; ++k)
		error = std::max(error, abs(half[k] - (k % (BINS/2) ? VALUE(1) : VALUE(0.5)) * freq[k]) / root);
	// and back
	c2r(again, half);
	for (int i = 0; i < BINS; ++i)
		error = std::max(error, std::abs(again[i] / BINS - real[i]));
	// half complex to real, from bins that never were in time
	for (int k = 0; k <= BINS/2; ++k) {
		half[k] = cmplx(uniform(generator), k % (BINS/2) ? uniform(generator) : 0);
		full[k] = half[k];
		if (k % (BINS/2))
			full[BINS-k] = conj(half[k]);
		else
			full[k] = VALUE(2) * half[k];
	}
	bwd(back, full);
	c2r(again, half);
	for (int i = 0; i < BINS; ++i)
		error = std::max(error, std::abs(again[i] - back[i].real()) / root);
	assert(error < limit);
}

template <typename VALUE>
void sizes(VALUE limit)
{
	test<4>(limit);
	test<6>(limit);
	test<8>(limit);
	test<10>(limit);
	test<64>(limit);
	test<882>(limit);
	test<960>(limit);
	test<1024>(limit);
	test<2 * 11 * 13 * 17>(limit);
	test<2 * 19 * 23>(limit);
	test<4 * 29 * 31>(limit);
	test<2 * 11 * 11>(limit);
	test<8 * 5 * 53>(limit);
	test<2 * 127>(limit);
	test<6000>(limit);
}

int main()
{
	sizes<float>(1e-5f);
	sizes<double>(1e-13);
	std::cerr << "Fast Fourier Transform test passed!" << std::endl;
	return 0;
}
