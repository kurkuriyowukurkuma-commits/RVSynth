#pragma once
#include <string>
#include <vector>
#include <memory>
#include "vocasynth/voicebank.h"

namespace vocasynth {

// Loads and runs an RVC voicebank entirely via ONNX Runtime's C++ API.
// Pipeline (all native, no Python):
//   1. HuBERT/ContentVec ONNX graph -> content features from input audio
//   2. RMVPE ONNX graph -> f0 (pitch) curve from input audio
//   3. Voicebank generator ONNX graph -> converted waveform, conditioned on
//      (content features, f0, speaker id / retrieval-blended features)
class RvcEngine {
public:
    RvcEngine(const std::string& hubert_onnx_path,
              const std::string& rmvpe_onnx_path);
    ~RvcEngine();

    bool loadVoicebank(const VoiceBank& vb);

    // input_audio: mono float32 PCM at native_sample_rate (DiffSinger output)
    // Returns converted waveform at vb.sample_rate.
    std::vector<float> convert(const std::vector<float>& input_audio,
                                int native_sample_rate,
                                float pitch_shift_semitones,
                                float index_rate,
                                float protect);

    std::string lastError() const { return last_error_; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    std::string last_error_;
};

} // namespace vocasynth
