#pragma once
#include <string>
#include <vector>
#include <memory>
#include "vocasynth/pipeline.h"

namespace vocasynth {

// Wraps the bundled default open-source DiffSinger voice (ONNX-exported,
// e.g. the OpenUtau-format "Opencpop" or similar CC-licensed base model).
// Produces a neutral singing performance from a ScoreProject; this output
// then gets fed into RvcEngine for timbre conversion.
class DiffSingerEngine {
public:
    explicit DiffSingerEngine(const std::string& onnx_model_path);
    ~DiffSingerEngine();

    // Returns mono float32 PCM at the model's native sample rate (usually 44100).
    std::vector<float> synthesize(const ScoreProject& score, int* out_sample_rate);

    std::string lastError() const { return last_error_; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    std::string last_error_;
};

} // namespace vocasynth
