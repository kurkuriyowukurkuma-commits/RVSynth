#include "vocasynth/pitch_extractor.h"
#include <onnxruntime_cxx_api.h>

namespace vocasynth {

struct PitchExtractor::Impl {
    Ort::Env env{ORT_LOGGING_LEVEL_WARNING, "vocasynth-rmvpe"};
    Ort::SessionOptions opts;
    std::unique_ptr<Ort::Session> session;
};

PitchExtractor::PitchExtractor(const std::string& rmvpe_onnx_path)
    : impl_(std::make_unique<Impl>()) {
#ifdef _WIN32
    std::wstring wp(rmvpe_onnx_path.begin(), rmvpe_onnx_path.end());
    impl_->session = std::make_unique<Ort::Session>(impl_->env, wp.c_str(), impl_->opts);
#else
    impl_->session = std::make_unique<Ort::Session>(impl_->env, rmvpe_onnx_path.c_str(), impl_->opts);
#endif
}

PitchExtractor::~PitchExtractor() = default;

std::vector<float> PitchExtractor::extractF0(const std::vector<float>& mono_audio, int /*sample_rate*/) {
    Ort::MemoryInfo mem_info = Ort::MemoryInfo::CreateCpu(OrtAllocatorType::OrtArenaAllocator, OrtMemTypeDefault);
    std::vector<int64_t> shape = {1, static_cast<int64_t>(mono_audio.size())};
    Ort::Value tensor = Ort::Value::CreateTensor<float>(
        mem_info, const_cast<float*>(mono_audio.data()), mono_audio.size(), shape.data(), shape.size());

    const char* in_names[] = {"audio"};
    const char* out_names[] = {"f0"};
    auto result = impl_->session->Run(Ort::RunOptions{nullptr}, in_names, &tensor, 1, out_names, 1);

    float* f0 = result[0].GetTensorMutableData<float>();
    auto out_shape = result[0].GetTensorTypeAndShapeInfo().GetShape();
    int64_t n = out_shape.empty() ? 0 : out_shape.back();
    return std::vector<float>(f0, f0 + n);
}

} // namespace vocasynth
