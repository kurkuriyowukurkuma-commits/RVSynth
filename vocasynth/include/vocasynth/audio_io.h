#pragma once
#include <string>
#include <vector>

namespace vocasynth {

// Thin wrappers around libsndfile + libsamplerate. No Python involved;
// these are the same native libs OpenUtau's resampler plugins use.
bool writeWav(const std::string& path, const std::vector<float>& mono_samples, int sample_rate);
std::vector<float> readWav(const std::string& path, int* out_sample_rate);
std::vector<float> resample(const std::vector<float>& input, int from_rate, int to_rate);

} // namespace vocasynth
