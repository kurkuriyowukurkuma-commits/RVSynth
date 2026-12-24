#include "vocasynth/rvc_engine.h"
#include <onnxruntime_cxx_api.h>
#include <cmath>
#include <algorithm>

namespace vocasynth {

struct RvcEngine::Impl {
    Ort::Env env{ORT_LOGGING_LEVEL_WARNING, "vocasynth-rvc"};
    Ort::SessionOptions session_opts;

    std::unique_ptr<Ort::Session> hubert;
    std::unique_ptr<Ort::Session> rmvpe;
    std::unique_ptr<Ort::Session> generator; // current voicebank

    VoiceBank current_vb;

    Impl() {
        session_opts.SetIntraOpNumThreads(4);
        session_opts.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
        // Enable CUDA / DirectML execution provider here if available on the
        // target machine; falls back to CPU automatically otherwise.
    }
};

RvcEngine::RvcEngine(const std::string& hubert_onnx_path,
                      const std::string& rmvpe_onnx_path)
    : impl_(std::make_unique<Impl>()) {
    try {
#ifdef _WIN32
        std::wstring whp(hubert_onnx_path.begin(), hubert_onnx_path.end());
        std::wstring wrp(rmvpe_onnx_path.begin(), rmvpe_onnx_path.end());
        impl_->hubert = std::make_unique<Ort::Session>(impl_->env, whp.c_str(), impl_->session_opts);
        impl_->rmvpe  = std::make_unique<Ort::Session>(impl_->env, wrp.c_str(), impl_->session_opts);
#else
        impl_->hubert = std::make_unique<Ort::Session>(impl_->env, hubert_onnx_path.c_str(), impl_->session_opts);
        impl_->rmvpe  = std::make_unique<Ort::Session>(impl_->env, rmvpe_onnx_path.c_str(), impl_->session_opts);
#endif
    } catch (const Ort::Exception& e) {
        last_error_ = std::string("Failed to load RVC base models: ") + e.what();
    }
}

RvcEngine::~RvcEngine() = default;

bool RvcEngine::loadVoicebank(const VoiceBank& vb) {
    try {
#ifdef _WIN32
        std::wstring wp(vb.onnx_model_path.begin(), vb.onnx_model_path.end());
        impl_->generator = std::make_unique<Ort::Session>(impl_->env, wp.c_str(), impl_->session_opts);
#else
        impl_->generator = std::make_unique<Ort::Session>(impl_->env, vb.onnx_model_path.c_str(), impl_->session_opts);
#endif
        impl_->current_vb = vb;
        return true;
    } catch (const Ort::Exception& e) {
        last_error_ = std::string("Failed to load voicebank '") + vb.name + "': " + e.what();
        return false;
    }
}

std::vector<float> RvcEngine::convert(const std::vector<float>& input_audio,
                                       int native_sample_rate,
                                       float pitch_shift_semitones,
                                       float index_rate,
                                       float protect) {
    if (!impl_->generator) {
        last_error_ = "No voicebank loaded";
        return {};
    }

    Ort::MemoryInfo mem_info = Ort::MemoryInfo::CreateCpu(OrtAllocatorType::OrtArenaAllocator, OrtMemTypeDefault);

    // --- 1. Content features via HuBERT/ContentVec ---
    std::vector<int64_t> audio_shape = {1, static_cast<int64_t>(input_audio.size())};
    Ort::Value audio_tensor = Ort::Value::CreateTensor<float>(
        mem_info, const_cast<float*>(input_audio.data()), input_audio.size(),
        audio_shape.data(), audio_shape.size());

    const char* hubert_inputs[] = {"source"};
    const char* hubert_outputs[] = {"embed"};
    auto hubert_result = impl_->hubert->Run(Ort::RunOptions{nullptr},
                                             hubert_inputs, &audio_tensor, 1,
                                             hubert_outputs, 1);
    float* content_feats = hubert_result[0].GetTensorMutableData<float>();
    auto content_shape = hubert_result[0].GetTensorTypeAndShapeInfo().GetShape();

    // --- 2. Pitch (f0) via RMVPE ---
    Ort::Value audio_tensor_2 = Ort::Value::CreateTensor<float>(
        mem_info, const_cast<float*>(input_audio.data()), input_audio.size(),
        audio_shape.data(), audio_shape.size());
    const char* rmvpe_inputs[] = {"audio"};
    const char* rmvpe_outputs[] = {"f0"};
    auto rmvpe_result = impl_->rmvpe->Run(Ort::RunOptions{nullptr},
                                           rmvpe_inputs, &audio_tensor_2, 1,
                                           rmvpe_outputs, 1);
    float* f0 = rmvpe_result[0].GetTensorMutableData<float>();
    auto f0_shape = rmvpe_result[0].GetTensorTypeAndShapeInfo().GetShape();

    // Apply pitch shift in semitones: f0' = f0 * 2^(shift/12)
    float shift_mult = std::pow(2.0f, pitch_shift_semitones / 12.0f);
    int64_t f0_len = f0_shape.empty() ? 0 : f0_shape.back();
    for (int64_t i = 0; i < f0_len; ++i) f0[i] *= shift_mult;

    // NOTE: index_rate blending against the voicebank's retrieval index is
    // folded into the generator graph as a precomputed nearest-neighbor
    // lookup table baked in at pth->onnx conversion time (see tools/pth2onnx),
    // since ONNX Runtime has no native approximate-NN op. `protect` controls
    // how much of the original content feature leaks through on unvoiced
    // frames to avoid RVC smearing consonants -- applied as a graph input.

    // --- 3. Generator: (content_feats, f0, protect) -> waveform ---
    Ort::Value content_tensor = Ort::Value::CreateTensor<float>(
        mem_info, content_feats,
        content_shape[0] * content_shape[1] * content_shape[2],
        content_shape.data(), content_shape.size());
    Ort::Value f0_tensor = Ort::Value::CreateTensor<float>(
        mem_info, f0, f0_len, f0_shape.data(), f0_shape.size());

    std::vector<int64_t> protect_shape = {1};
    Ort::Value protect_tensor = Ort::Value::CreateTensor<float>(
        mem_info, &protect, 1, protect_shape.data(), protect_shape.size());

    const char* gen_inputs[] = {"content_feats", "f0", "protect"};
    Ort::Value gen_input_tensors[] = {std::move(content_tensor), std::move(f0_tensor), std::move(protect_tensor)};
    const char* gen_outputs[] = {"waveform"};

    try {
        auto gen_result = impl_->generator->Run(Ort::RunOptions{nullptr},
                                                  gen_inputs, gen_input_tensors, 3,
                                                  gen_outputs, 1);
        float* wav = gen_result[0].GetTensorMutableData<float>();
        auto wav_shape = gen_result[0].GetTensorTypeAndShapeInfo().GetShape();
        int64_t n = wav_shape.empty() ? 0 : wav_shape.back();
        return std::vector<float>(wav, wav + n);
    } catch (const Ort::Exception& e) {
        last_error_ = std::string("Generator inference failed: ") + e.what();
        return {};
    }
}

} // namespace vocasynth
