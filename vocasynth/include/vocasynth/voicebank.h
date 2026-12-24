#pragma once
#include <string>
#include <optional>

namespace vocasynth {

struct VoiceBank {
    std::string name;
    std::string onnx_model_path;
    std::string onnx_index_path;
    int sample_rate = 40000;
    float default_pitch_shift = 0.0f;
};

enum class VoicebankSourceFormat {
    Onnx,       // already-converted, native format -> load directly
    PthLegacy,  // raw RVC .pth checkpoint -> needs offline conversion first
    Unknown
};

VoicebankSourceFormat detectVoicebankFormat(const std::string& uploaded_file_path);

// Reads voicebank.json (name, sample_rate, pitch range, language) that we
// write alongside the converted .onnx + .onnx_index after conversion,
// mirroring how UTAU/Vocaloid voicebank folders carry a character.txt/oto.ini.
std::optional<VoiceBank> loadVoicebankManifest(const std::string& manifest_json_path);

bool writeVoicebankManifest(const VoiceBank& vb, const std::string& manifest_json_path);

} // namespace vocasynth
