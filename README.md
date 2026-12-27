This is a work in progress and a long overdue attempt to bring all our DSP code together and make it reusable for our future projects.

Before using any of this you should enter the tests directory and execute "make".
This will check if your compiler is able to create binaries that are able to produce correct results when executed.

What we have included so far:

### [kahan.hh](kahan.hh)

When working with [Floating-point arithmetic](https://en.wikipedia.org/wiki/Floating-point_arithmetic) we soon realize, that addition is not necessarily [associative](https://en.wikipedia.org/wiki/Associative_property).
For example, whenever we need to add values with an ever decreasing magnitude to a running sum with an ever increasing magnitude, the [Kahan summation algorithm](https://en.wikipedia.org/wiki/Kahan_summation_algorithm) comes in handy and helps keeping the error growth small.

### [window.hh](window.hh)

Implemented are the follwing [Window functions](https://en.wikipedia.org/wiki/Window_function):
* [Rectangular window](https://en.wikipedia.org/wiki/Window_function#Rectangular_window)
* [Hann window](https://en.wikipedia.org/wiki/Window_function#Hann_window)
* [Hamming window](https://en.wikipedia.org/wiki/Window_function#Hamming_window)
* [Lanczos window](https://en.wikipedia.org/wiki/Window_function#Lanczos_window)
* [Blackman window](https://en.wikipedia.org/wiki/Window_function#Blackman_window)
* [Gaussian window](https://en.wikipedia.org/wiki/Window_function#Gaussian_window)
* [Kaiser window](https://en.wikipedia.org/wiki/Window_function#Kaiser_window)

### [filter.hh](filter.hh)

Implemented are the following [finite impulse response](https://en.wikipedia.org/wiki/Finite_impulse_response) [filters](https://en.wikipedia.org/wiki/Filter_(signal_processing)):
* [low-pass filter](https://en.wikipedia.org/wiki/Low-pass_filter)
* [high-pass filter](https://en.wikipedia.org/wiki/High-pass_filter)
* [band-pass filter](https://en.wikipedia.org/wiki/Band-pass_filter)
* [Hilbert-transform filter](https://en.wikipedia.org/wiki/Hilbert_transform)

### [fir.hh](fir.hh)

[Finite impulse response](https://en.wikipedia.org/wiki/Finite_impulse_response) filter computing the [convolution](https://en.wikipedia.org/wiki/Convolution) of the input with its taps, which come from a kernel and a [window function](https://en.wikipedia.org/wiki/Window_function) or from an array.

Example:
```
DSP::LowPass<VALUE> kernel(cutoff);
DSP::Kaiser<VALUE> window(2);
DSP::FIR<TYPE, VALUE, TAPS> lowpass(kernel, window);
*snip*
TYPE output = lowpass(input);
```

### [ema.hh](ema.hh)

The [exponential moving average](https://en.wikipedia.org/wiki/Moving_average#Exponential_moving_average) is an [infinite impulse response](https://en.wikipedia.org/wiki/Infinite_impulse_response) [low-pass filter](https://en.wikipedia.org/wiki/Low-pass_filter).
There is also support for cascading, to improve [roll-off](https://en.wikipedia.org/wiki/Roll-off) while a correction factor helps to keep the same [cutoff frequency](https://en.wikipedia.org/wiki/Cutoff_frequency).

### [biquad.hh](biquad.hh)

The following [infinite impulse response](https://en.wikipedia.org/wiki/Infinite_impulse_response) [digital biquad filter](https://en.wikipedia.org/wiki/Digital_biquad_filter) implementations are available:

* [second-order Butterworth low or high pass filter](https://en.wikipedia.org/wiki/Butterworth_filter)
* [2n-order Butterworth cascade of second-order low or high pass filters](https://en.wikipedia.org/wiki/Butterworth_filter)
* [second-order notch filter](https://en.wikipedia.org/wiki/Band-stop_filter)
* [second-order bandpass filter](https://en.wikipedia.org/wiki/Band-pass_filter)
* [second-order allpass filter](https://en.wikipedia.org/wiki/All-pass_filter)

### [blockdc.hh](blockdc.hh)

A [notch filter at DC](https://en.wikipedia.org/wiki/Band-stop_filter) helps removing [DC bias](https://en.wikipedia.org/wiki/DC_bias).

### [normalize.hh](normalize.hh)

Normalizers for [periodic](https://en.wikipedia.org/wiki/Periodic_function) signals.

### [phasor.hh](phasor.hh)

[Numerically controlled oscillator](https://en.wikipedia.org/wiki/Numerically_controlled_oscillator) implemented using a [phasor](https://en.wikipedia.org/wiki/Phasor) and [complex multiplication](https://en.wikipedia.org/wiki/Complex_number#Multiplication) instead of a [lookup table](https://en.wikipedia.org/wiki/Lookup_table).

### [down_conversion.hh](down_conversion.hh)

[Down conversion](https://en.wikipedia.org/wiki/Digital_down_converter) of a real signal to complex baseband with optional [decimation](https://en.wikipedia.org/wiki/Downsampling_(signal_processing)).
Mixing with an oscillator and then [low-pass filtering](https://en.wikipedia.org/wiki/Low-pass_filter) is the same as [band-pass filtering](https://en.wikipedia.org/wiki/Band-pass_filter) with the low-pass taps turned by the oscillator and then mixing.
So the history stays real and only the outputs we keep are computed.

Example:
```
DSP::LowPass<VALUE> kernel(cutoff);
DSP::Kaiser<VALUE> window(2);
DSP::DownConversion<TYPE, TAPS, DECIMATION> ddc(-1500, 48000, kernel, window);
*snip*
TYPE output = ddc(input);
```
With DECIMATION above one, input points to DECIMATION samples.

### [cdc.hh](cdc.hh)

Fs/4 [Complex down conversion](https://en.wikipedia.org/wiki/Digital_down_converter)

### [hilbert.hh](hilbert.hh)

[Discrete Hilbert transform](https://en.wikipedia.org/wiki/Hilbert_transform#Discrete_Hilbert_transform)

### [fmd.hh](fmd.hh)

[Frequency modulation](https://en.wikipedia.org/wiki/Frequency_modulation) [demodulation](https://en.wikipedia.org/wiki/Demodulation) with and without [atan2](https://en.wikipedia.org/wiki/Atan2).

### [amd.hh](amd.hh)

[Amplitude modulation](https://en.wikipedia.org/wiki/Amplitude_modulation) [demodulation](https://en.wikipedia.org/wiki/Demodulation) with [automatic gain control](https://en.wikipedia.org/wiki/Automatic_gain_control).

### [atan2.hh](atan2.hh)

[atan](https://en.wikipedia.org/wiki/Inverse_trigonometric_functions) and [atan2](https://en.wikipedia.org/wiki/Atan2).

### [exp.hh](exp.hh)

[Exponentiation](https://en.wikipedia.org/wiki/Exponentiation) approximations.

### [log2.hh](log2.hh)

[Binary logarithm](https://en.wikipedia.org/wiki/Binary_logarithm) approximations for float and double, from the exponent of the [floating-point](https://en.wikipedia.org/wiki/Floating-point_arithmetic) number and a short series of the [inverse hyperbolic tangent](https://en.wikipedia.org/wiki/Inverse_hyperbolic_functions) for its mantissa, cheap enough to take of every bin of a spectrum.

### [sincos.hh](sincos.hh)

[Sine and cosine](https://en.wikipedia.org/wiki/Sine_and_cosine) approximations for any argument, with the [argument reduced](https://en.wikipedia.org/wiki/Trigonometric_functions#Argument_reduction) to a quarter of the [unit circle](https://en.wikipedia.org/wiki/Unit_circle).

### [cordic.hh](cordic.hh)

When working on a device where multiplication is expensive, the [CORDIC](https://en.wikipedia.org/wiki/CORDIC) comes in handy for computing [trigonometric functions](https://en.wikipedia.org/wiki/Trigonometric_functions).

The following implementations are a good (max 1 LSB error at full range) starting point for your own designs:
* [Fixed-point](https://en.wikipedia.org/wiki/Fixed-point_arithmetic) [atan2](https://en.wikipedia.org/wiki/Atan2) implementation

### [trigger.hh](trigger.hh)

Implemented are the following [trigger functions](https://en.wikipedia.org/wiki/Flip-flop_(electronics)):

* [Schmitt trigger](https://en.wikipedia.org/wiki/Schmitt_trigger)
* [Rising edge trigger](https://en.wikipedia.org/wiki/Signal_edge)
* [Falling edge trigger](https://en.wikipedia.org/wiki/Signal_edge)

### [sma.hh](sma.hh)

The [simple moving average](https://en.wikipedia.org/wiki/Moving_average#Simple_moving_average) gives us the mean of the last N data points.

* SMA1 computes the sum of its internal history buffer at each new input from scratch is and therefore very slow.
* SMA2 updates its internal sum using only the new input and the oldest value in the history buffer. It is therefore the fastest of all and works perfect with integers but suffers from drift when used with floats on sequences having a high dynamic range.
* SMA3 is based on SMA2 but uses the [Kahan summation algorithm](https://en.wikipedia.org/wiki/Kahan_summation_algorithm) to reduce drift significantly.
* SMA4 uses a tree and only updates nodes that depend on the new input value and is slower than SMA3 but it has no drift.

### [swa.hh](swa.hh)

The sliding window accelerator uses a tree and only updates nodes that depend on the new input value for the pairwise reduction.

### [movext.hh](movext.hh)

[Amortized](https://en.wikipedia.org/wiki/Amortized_analysis) [O(1)](https://en.wikipedia.org/wiki/Computational_complexity_theory) moving [extrema](https://en.wikipedia.org/wiki/Maxima_and_minima) implementations of:

* Moving Minimum
* Moving Maximum
* Moving Minimum and Maximum together, from one window

### [bip_buffer.hh](bip_buffer.hh)

The [Bip buffer](https://en.wikipedia.org/wiki/Circular_buffer#Fixed-length-element_and_contiguous-block_circular_buffer) provides contiguous block access to the last N value stored in a circular buffer.

Example:
```
DSP::BipBuffer<TYPE, NUM> history;
*snip*
const TYPE *buf = history(new_value);
*snip*
TYPE newest_value = buf[NUM-1];
TYPE previous_value = buf[NUM-2];
TYPE oldest_value = buf[0];
*snip*
DSP::FastFourierTransform<NUM, TYPE, -1> fwd;
TYPE out[NUM];
fwd(out, history(another_value));
```

### [delay.hh](delay.hh)

A [Digital delay line](https://en.wikipedia.org/wiki/Digital_delay_line) can be used to align signals with different delays - after filtering, for example.

### [deque.hh](deque.hh)

A [ring buffer](https://en.wikipedia.org/wiki/Circular_buffer) based, fixed-size [double-ended queue](https://en.wikipedia.org/wiki/Double-ended_queue).

### [stack.hh](stack.hh)

A fixed-size [stack](https://en.wikipedia.org/wiki/Stack_(abstract_data_type)) with access to the first element.

### [calculus.hh](calculus.hh)

Some [calculus](https://en.wikipedia.org/wiki/Calculus) functions:

* [Integrator](https://en.wikipedia.org/wiki/Integrator)
* [Differentiator](https://en.wikipedia.org/wiki/Differentiator)

### [const.hh](const.hh)

Some constants we need

### [pcm.hh](pcm.hh)

Interface for reading and writing [PCM](https://en.wikipedia.org/wiki/Pulse-code_modulation) data

### [wav.hh](wav.hh)

Read and write [WAV](https://en.wikipedia.org/wiki/WAV) files

### [pel.hh](pel.hh)

Interface for reading and writing [pixel](https://en.wikipedia.org/wiki/Pixel) data

### [netpbm.hh](netpbm.hh)

Read and write [Netpbm](https://en.wikipedia.org/wiki/Netpbm) files

### [spline.hh](spline.hh)

* Algorithm for computing uniform and [natural cubic splines](https://en.wikipedia.org/wiki/Spline_(mathematics)#Algorithm_for_computing_natural_cubic_splines)
* [Cubic Hermite spline](https://en.wikipedia.org/wiki/Cubic_Hermite_spline)
Very useful for data interpolation.

### [regression.hh](regression.hh)

Implemented [Simple linear regression](https://en.wikipedia.org/wiki/Simple_linear_regression) for [Regression analysis](https://en.wikipedia.org/wiki/Regression_analysis) of data.

### [theil_sen.hh](theil_sen.hh)

The [Theil-Sen estimator](https://en.wikipedia.org/wiki/Theil%E2%80%93Sen_estimator) is a [robust](https://en.wikipedia.org/wiki/Robust_statistics) [line fitting](https://en.wikipedia.org/wiki/Line_fitting) algorithm.

### [repeated_median.hh](repeated_median.hh)

The [repeated median estimator](https://en.wikipedia.org/wiki/Repeated_median_regression) is a [robust](https://en.wikipedia.org/wiki/Robust_statistics) [line fitting](https://en.wikipedia.org/wiki/Line_fitting) algorithm.

### [complex.hh](complex.hh)

Faster alternative (no Inf/NaN handling) to the std::complex implementation.

### [fft.hh](fft.hh)

Mixed-radix [decimation-in-time](https://en.wikipedia.org/wiki/Cooley%E2%80%93Tukey_FFT_algorithm) [fast Fourier transform](https://en.wikipedia.org/wiki/Fast_Fourier_transform)

The factors 2, 3, 4, 5, 7 and 8 have their own butterflies, larger prime factors up to 127 share a generic one, whose cost grows with the size of the prime.

For real signals, ```RealToHalfComplexTransform``` and its inverse ```HalfComplexToRealTransform``` only need a complex transform of half the size.
Bins zero and ```BINS/2``` are halved, and there and back again scales by ```BINS```, as with the complex ones.

### [utils.hh](utils.hh)

Some everyday helpers:
* [signum function](https://en.wikipedia.org/wiki/Sign_function)
* [lerp function](https://en.wikipedia.org/wiki/Linear_interpolation)
* [probability density function](https://en.wikipedia.org/wiki/Probability_density_function) of the [normal distribution](https://en.wikipedia.org/wiki/Normal_distribution)
* [sinc function](https://en.wikipedia.org/wiki/Sinc_function)
* [delta function](https://en.wikipedia.org/wiki/Dirac_delta_function)

### [decibel.hh](decibel.hh)

[Decibel](https://en.wikipedia.org/wiki/Decibel) calculation helpers.

### [resampler.hh](resampler.hh)

When working with [Analog-to-digital](https://en.wikipedia.org/wiki/Analog-to-digital_converter) and [Digital-to-analog](https://en.wikipedia.org/wiki/Digital-to-analog_converter) converters, we often face the ugly truth, that we can't always have a precise [Sampling](https://en.wikipedia.org/wiki/Sampling_(signal_processing)) rate.
But if we can estimate the Sampling frequency offset, we can correct it by [Resampling](https://en.wikipedia.org/wiki/Sample-rate_conversion) the sampled data.

### [fdzp.hh](fdzp.hh)

Interpolation via frequency-domain zero padding.

### [unit_circle.hh](unit_circle.hh)

Sometimes we only need [trigonometric functions](https://en.wikipedia.org/wiki/Trigonometric_functions) that stay on the [unit circle](https://en.wikipedia.org/wiki/Unit_circle):
* [sine function](https://en.wikipedia.org/wiki/Sine)
* [cosine function](https://en.wikipedia.org/wiki/Trigonometric_functions#cosine)

### [lms.hh](lms.hh)

Some [least mean squares filter](https://en.wikipedia.org/wiki/Least_mean_squares_filter) implementations:
* Normalized Least Mean Squares
* Normalized Complex Least Mean Squares

