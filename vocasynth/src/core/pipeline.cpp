#include "vocasynth/pipeline.h"
#include "vocasynth/diffsinger_engine.h"
#include "vocasynth/rvc_engine.h"
#include "vocasynth/audio_io.h"

namespace vocasynth {

struct Pipeline::Impl {
    DiffSingerEngine diffsinger;
    RvcEngine rvc;

    Impl(const PipelineConfig& cfg)
        : diffsinger(cfg.diffsinger_model_path)
        , rvc(cfg.hubert_model_path, cfg.rmvpe_model_path) {}
};

Pipeline::Pipeline(PipelineConfig config)
    : config_(std::move(config))
    , impl_(std::make_unique<Impl>(config_)) {}

Pipeline::~Pipeline() = default;

bool Pipeline::render(const ScoreProject& score,
                       const VoiceBank& voicebank,
                       ProgressCallback on_progress) {
    if (on_progress) on_progress(0.05, "Loading voicebank");
    if (!impl_->rvc.loadVoicebank(voicebank)) {
        last_error_ = "Voicebank load failed: " + impl_->rvc.lastError();
        return false;
    }

    if (on_progress) on_progress(0.15, "Synthesizing base vocal (DiffSinger)");
    int neutral_sr = 0;
    std::vector<float> neutral_audio = impl_->diffsinger.synthesize(score, &neutral_sr);
    if (neutral_audio.empty()) {
        last_error_ = "DiffSinger synthesis failed: " + impl_->diffsinger.lastError();
        return false;
    }

    if (on_progress) on_progress(0.55, "Converting timbre (RVC)");
    std::vector<float> converted = impl_->rvc.convert(
        neutral_audio, neutral_sr,
        voicebank.default_pitch_shift,
        config_.rvc_index_rate,
        config_.rvc_protect);
    if (converted.empty()) {
        last_error_ = "RVC conversion failed: " + impl_->rvc.lastError();
        return false;
    }

    if (on_progress) on_progress(0.9, "Writing output");
    if (!writeWav(config_.output_wav_path, converted, voicebank.sample_rate)) {
        last_error_ = "Failed to write output WAV to " + config_.output_wav_path;
        return false;
    }

    if (on_progress) on_progress(1.0, "Done");
    return true;
}

} // namespace vocasynth
