#pragma once
#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace vocasynth {

// A single sung note: pitch, timing, phoneme/lyric.
struct Note {
    double start_sec = 0.0;
    double duration_sec = 0.0;
    int    midi_pitch = 60;     // MIDI note number
    std::string lyric;          // e.g. "ka", "sil", "AP"
};

// A full score, equivalent to an OpenUtau .ustx / VSQx project.
struct ScoreProject {
    std::vector<Note> notes;
    double tempo_bpm = 120.0;
    std::string language = "en"; // phoneme set / g2p selection
};

// A loaded "voicebank": the RVC model the user uploaded (converted to ONNX),
// analogous to a Vocaloid/UTAU voicebank folder.
struct VoiceBank {
    std::string name;
    std::string onnx_model_path;   // converted generator network
    std::string onnx_index_path;   // optional: retrieval index, pre-baked into ONNX graph or sidecar
    int sample_rate = 40000;       // typical RVC model sample rate (32k/40k/48k)
    float default_pitch_shift = 0.0f;
};

struct PipelineConfig {
    std::string diffsinger_model_path; // bundled default voice ONNX
    std::string hubert_model_path;     // content/feature encoder ONNX
    std::string rmvpe_model_path;      // pitch extractor ONNX
    std::string output_wav_path;
    float rvc_index_rate = 0.75f;      // retrieval blend strength
    float rvc_protect = 0.33f;         // protects unvoiced consonants from timbre bleed
};

using ProgressCallback = std::function<void(double fraction, const std::string& stage)>;

// Runs: ScoreProject -> DiffSinger (neutral vocal) -> RVC (voicebank timbre) -> WAV
// Entirely native (ONNX Runtime C++ API); no Python process is spawned.
class Pipeline {
public:
    explicit Pipeline(PipelineConfig config);
    ~Pipeline();

    bool render(const ScoreProject& score,
                const VoiceBank& voicebank,
                ProgressCallback on_progress = nullptr);

    std::string lastError() const { return last_error_; }

private:
    PipelineConfig config_;
    std::string last_error_;

    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace vocasynth
