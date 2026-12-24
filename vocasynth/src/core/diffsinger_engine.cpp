#include "vocasynth/diffsinger_engine.h"
#include <onnxruntime_cxx_api.h>
#include <cmath>

namespace vocasynth {

struct DiffSingerEngine::Impl {
    Ort::Env env{ORT_LOGGING_LEVEL_WARNING, "vocasynth-diffsinger"};
    Ort::SessionOptions session_opts;
    std::unique_ptr<Ort::Session> session;
    int native_sample_rate = 44100;

    Impl() {
        session_opts.SetIntraOpNumThreads(4);
        session_opts.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
    }
};

DiffSingerEngine::DiffSingerEngine(const std::string& onnx_model_path)
    : impl_(std::make_unique<Impl>()) {
    try {
#ifdef _WIN32
        std::wstring wp(onnx_model_path.begin(), onnx_model_path.end());
        impl_->session = std::make_unique<Ort::Session>(impl_->env, wp.c_str(), impl_->session_opts);
#else
        impl_->session = std::make_unique<Ort::Session>(impl_->env, onnx_model_path.c_str(), impl_->session_opts);
#endif
    } catch (const Ort::Exception& e) {
        last_error_ = std::string("Failed to load default DiffSinger voice: ") + e.what();
    }
}

DiffSingerEngine::~DiffSingerEngine() = default;

// Minimal G2P: splits each note's lyric into phoneme IDs using a fixed
// lookup table baked into the bundled model's metadata. For a production
// build this should load the phoneme dictionary shipped alongside the
// default voice (models/default_voice/phonemes.txt).
static std::vector<int64_t> lyricsToPhonemeIds(const ScoreProject& score) {
    std::vector<int64_t> ids;
    ids.reserve(score.notes.size() * 2);
    for (const auto& note : score.notes) {
        // Placeholder: real implementation hashes/looks up `note.lyric`
        // against the model's phoneme vocabulary file.
        ids.push_back(static_cast<int64_t>(std::hash<std::string>{}(note.lyric) % 256));
    }
    return ids;
}

std::vector<float> DiffSingerEngine::synthesize(const ScoreProject& score, int* out_sample_rate) {
    if (!impl_->session) {
        last_error_ = "DiffSinger model not loaded";
        if (out_sample_rate) *out_sample_rate = 0;
        return {};
    }

    std::vector<int64_t> phoneme_ids = lyricsToPhonemeIds(score);
    std::vector<int64_t> midi_pitches;
    std::vector<float> durations;
    for (const auto& note : score.notes) {
        midi_pitches.push_back(note.midi_pitch);
        durations.push_back(static_cast<float>(note.duration_sec));
    }

    Ort::MemoryInfo mem_info = Ort::MemoryInfo::CreateCpu(OrtAllocatorType::OrtArenaAllocator, OrtMemTypeDefault);

    std::vector<int64_t> seq_shape = {1, static_cast<int64_t>(phoneme_ids.size())};
    Ort::Value phoneme_tensor = Ort::Value::CreateTensor<int64_t>(
        mem_info, phoneme_ids.data(), phoneme_ids.size(), seq_shape.data(), seq_shape.size());
    Ort::Value pitch_tensor = Ort::Value::CreateTensor<int64_t>(
        mem_info, midi_pitches.data(), midi_pitches.size(), seq_shape.data(), seq_shape.size());
    Ort::Value dur_tensor = Ort::Value::CreateTensor<float>(
        mem_info, durations.data(), durations.size(), seq_shape.data(), seq_shape.size());

    const char* input_names[] = {"phonemes", "pitch", "durations"};
    Ort::Value inputs[] = {std::move(phoneme_tensor), std::move(pitch_tensor), std::move(dur_tensor)};
    const char* output_names[] = {"waveform"};

    try {
        auto result = impl_->session->Run(Ort::RunOptions{nullptr},
                                           input_names, inputs, 3,
                                           output_names, 1);
        float* wav = result[0].GetTensorMutableData<float>();
        auto shape = result[0].GetTensorTypeAndShapeInfo().GetShape();
        int64_t n = shape.empty() ? 0 : shape.back();
        if (out_sample_rate) *out_sample_rate = impl_->native_sample_rate;
        return std::vector<float>(wav, wav + n);
    } catch (const Ort::Exception& e) {
        last_error_ = std::string("DiffSinger inference failed: ") + e.what();
        if (out_sample_rate) *out_sample_rate = 0;
        return {};
    }
}

} // namespace vocasynth
