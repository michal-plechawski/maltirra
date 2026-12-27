// Functional tests of the system synth, rendered to memory with no audio device.
#include <algorithm>
#include <cmath>
#include <vector>
#include <at/attest/portabletest.h>
#include <midioutput_macos.h>

namespace {
double Energy(const std::vector<float>& samples) {
	double result = 0;
	for (float sample : samples) result += double(sample) * sample;
	return result;
}
}

bool ATTestAltirraMidiOutputMacRender(ATPortableTestContext& context) {
	auto output = ATCreateMacMidiOutput(true);
	AT_PORTABLE_TEST_ASSERT(context, output != nullptr);
	std::vector<float> samples(44100 * 2);
	AT_PORTABLE_TEST_ASSERT(context, output->Render(samples.data(), 44100));
	AT_PORTABLE_TEST_ASSERT(context, Energy(samples) < 1e-8);
	output->WriteShort(0x90 | (60U << 8) | (96U << 16)); // one isolated test note
	AT_PORTABLE_TEST_ASSERT(context, output->Render(samples.data(), 44100));
	AT_PORTABLE_TEST_ASSERT(context, std::all_of(samples.begin(), samples.end(), [](float v) { return std::isfinite(v); }));
	AT_PORTABLE_TEST_ASSERT(context, Energy(samples) > 1e-4);
	output->Reset();
	return true;
}

bool ATTestAltirraMidiOutputMacReset(ATPortableTestContext& context) {
	auto output = ATCreateMacMidiOutput(true);
	std::vector<float> samples(44100 * 2);
	output->WriteShort(0x90 | (60U << 8) | (96U << 16));
	AT_PORTABLE_TEST_ASSERT(context, output->Render(samples.data(), 44100));
	const double active = Energy(samples);
	AT_PORTABLE_TEST_ASSERT(context, active > 1e-4);
	output->Reset();
	AT_PORTABLE_TEST_ASSERT(context, output->Render(samples.data(), 44100));
	AT_PORTABLE_TEST_ASSERT(context, Energy(samples) < active * 0.01);
	return true;
}
