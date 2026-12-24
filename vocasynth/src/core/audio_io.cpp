#include "vocasynth/audio_io.h"
#include <sndfile.h>
#include <samplerate.h>
#include <cmath>

namespace vocasynth {

bool writeWav(const std::string& path, const std::vector<float>& mono_samples, int sample_rate) {
    SF_INFO info{};
    info.samplerate = sample_rate;
    info.channels = 1;
    info.format = SF_FORMAT_WAV | SF_FORMAT_PCM_16;

    SNDFILE* f = sf_open(path.c_str(), SFM_WRITE, &info);
    if (!f) return false;

    sf_count_t written = sf_write_float(f, mono_samples.data(), static_cast<sf_count_t>(mono_samples.size()));
    sf_close(f);
    return written == static_cast<sf_count_t>(mono_samples.size());
}

std::vector<float> readWav(const std::string& path, int* out_sample_rate) {
    SF_INFO info{};
    SNDFILE* f = sf_open(path.c_str(), SFM_READ, &info);
    if (!f) {
        if (out_sample_rate) *out_sample_rate = 0;
        return {};
    }
    std::vector<float> data(info.frames * info.channels);
    sf_read_float(f, data.data(), data.size());
    sf_close(f);

    if (out_sample_rate) *out_sample_rate = info.samplerate;

    if (info.channels > 1) {
        std::vector<float> mono(info.frames);
        for (sf_count_t i = 0; i < info.frames; ++i) {
            float sum = 0.0f;
            for (int c = 0; c < info.channels; ++c) sum += data[i * info.channels + c];
            mono[i] = sum / info.channels;
        }
        return mono;
    }
    return data;
}

std::vector<float> resample(const std::vector<float>& input, int from_rate, int to_rate) {
    if (from_rate == to_rate) return input;

    double ratio = static_cast<double>(to_rate) / from_rate;
    std::vector<float> output(static_cast<size_t>(input.size() * ratio) + 16);

    SRC_DATA src_data{};
    src_data.data_in = input.data();
    src_data.input_frames = static_cast<long>(input.size());
    src_data.data_out = output.data();
    src_data.output_frames = static_cast<long>(output.size());
    src_data.src_ratio = ratio;

    int err = src_simple(&src_data, SRC_SINC_BEST_QUALITY, 1);
    if (err != 0) return {};

    output.resize(src_data.output_frames_gen);
    return output;
}

} // namespace vocasynth
