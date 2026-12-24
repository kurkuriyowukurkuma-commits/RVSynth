#pragma once
#include <vector>
#include <string>
#include <memory>

namespace vocasynth {

// Standalone RMVPE-based f0 extractor (ONNX). Shared by RvcEngine and
// available for debugging/visualizing pitch curves in the UI.
class PitchExtractor {
public:
    explicit PitchExtractor(const std::string& rmvpe_onnx_path);
    ~PitchExtractor();

    std::vector<float> extractF0(const std::vector<float>& mono_audio, int sample_rate);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace vocasynth
