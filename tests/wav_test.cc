/*
Test for the WAV reader and writer

Copyright 2026 Ahmet Inan <inan@aicodix.de>
*/

#include <cassert>
#include <cstdio>
#include <cmath>
#include <iostream>
#include <fstream>
#include <iterator>
#include <string>
#include "wav.hh"

void round_trip(int bits, int channels)
{
	const char *name = "wav_test.wav";
	const int rate = 8000, frames = 100;
	float out[frames * 2];
	for (int i = 0; i < frames * channels; ++i)
		out[i] = std::sin(float(i)) * 0.9f;
	{
		DSP::WriteWAV<float> wav(name, rate, bits, channels);
		wav.write(out, frames);
	}
	DSP::ReadWAV<float> wav(name);
	assert(wav.good());
	assert(wav.rate() == rate);
	assert(wav.bits() == bits);
	assert(wav.channels() == channels);
	assert(wav.frames() == frames);
	float inp[frames * 2];
	wav.read(inp, frames);
	assert(wav.good());
	float tolerance = bits == 32 ? 0 : bits == 16 ? 1.f / 32767 : 1.f / 127;
	for (int i = 0; i < frames * channels; ++i)
		assert(std::abs(inp[i] - out[i]) <= tolerance);
	std::remove(name);
}

void invalid(const char *name)
{
	DSP::ReadWAV<float> wav(name);
	assert(wav.rate() == 0);
	assert(wav.bits() == 0);
	assert(wav.channels() == 0);
	assert(wav.frames() == -1);
}

// a file with chunks the reader doesn't know, one of odd size, before and after "fmt "
void chunks(int bits)
{
	const char *name = "wav_test.wav";
	const int rate = 8000, frames = 100;
	float out[frames];
	for (int i = 0; i < frames; ++i)
		out[i] = std::sin(float(i)) * 0.9f;
	{
		DSP::WriteWAV<float> wav(name, rate, bits, 1);
		wav.write(out, frames);
	}
	std::string data;
	{
		std::ifstream is(name, std::ios::binary);
		data.assign(std::istreambuf_iterator<char>(is), std::istreambuf_iterator<char>());
	}
	std::string junk("JUNK\x04\0\0\0abcd", 12);
	std::string list("LIST\x05\0\0\0INFOx\0", 14);
	data.insert(data.find("data"), list);
	data.insert(12, junk);
	{
		std::ofstream os(name, std::ios::binary | std::ios::trunc);
		os.write(data.data(), data.size());
	}
	DSP::ReadWAV<float> wav(name);
	assert(wav.good());
	assert(wav.rate() == rate);
	assert(wav.bits() == bits);
	assert(wav.channels() == 1);
	assert(wav.frames() == frames);
	float inp[frames];
	wav.read(inp, frames);
	assert(wav.good());
	float tolerance = bits == 32 ? 0 : bits == 16 ? 1.f / 32767 : 1.f / 127;
	for (int i = 0; i < frames; ++i)
		assert(std::abs(inp[i] - out[i]) <= tolerance);
	std::remove(name);
}

// a header that starts right but isn't one the reader can read
void broken(const char *head, int size)
{
	const char *name = "wav_test.wav";
	{
		std::ofstream os(name, std::ios::binary | std::ios::trunc);
		os.write(head, size);
		for (int i = 0; i < 1000; ++i)
			os.put(char(i));
	}
	DSP::ReadWAV<float> wav(name);
	assert(!wav.good());
	assert(wav.rate() == 0);
	assert(wav.bits() == 0);
	assert(wav.channels() == 0);
	assert(wav.frames() == -1);
	std::remove(name);
}

// a file that ends within the samples, so the reader reads past its end
void truncated(int bits)
{
	const char *name = "wav_test.wav";
	const int frames = 100;
	float out[frames];
	for (int i = 0; i < frames; ++i)
		out[i] = -0.5f;
	{
		DSP::WriteWAV<float> wav(name, 8000, bits, 1);
		wav.write(out, frames);
	}
	{
		std::ifstream is(name, std::ios::binary);
		std::string data((std::istreambuf_iterator<char>(is)), std::istreambuf_iterator<char>());
		std::ofstream os(name, std::ios::binary | std::ios::trunc);
		os.write(data.data(), data.size() - (frames / 2) * (bits / 8) - 1);
	}
	DSP::ReadWAV<float> wav(name);
	assert(wav.good());
	float inp[frames];
	wav.read(inp, frames);
	assert(!wav.good());
	std::remove(name);
}

int main()
{
	for (int bits = 8; bits <= 32; bits *= 2)
		for (int channels = 1; channels <= 2; ++channels)
			round_trip(bits, channels);
	for (int bits = 8; bits <= 32; bits *= 2)
		truncated(bits);
	for (int bits = 8; bits <= 32; bits *= 2)
		chunks(bits);
	// "data" before "fmt "
	broken("RIFF\xff\0\0\0WAVEdata\x10\0\0\0", 20);
	// 24 bits
	broken("RIFF\xff\0\0\0WAVEfmt \x10\0\0\0\x01\0\x01\0\x40\x1f\0\0\xc0\x5d\0\0\x03\0\x18\0data\x10\0\0\0", 44);
	// no "data" before the end
	broken("RIFF\xff\0\0\0WAVELIST\x10\0\0\0", 20);
	invalid("wav_test.cc");
	invalid("/dev/null");
	invalid("does_not_exist.wav");
	std::cerr << "WAV reader and writer test passed!" << std::endl;
	return 0;
}
