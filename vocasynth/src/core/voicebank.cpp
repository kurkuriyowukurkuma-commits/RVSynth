#include "vocasynth/voicebank.h"
#include <fstream>
#include <sstream>
#include <algorithm>

namespace vocasynth {

static std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

static bool endsWith(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() &&
           s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

VoicebankSourceFormat detectVoicebankFormat(const std::string& uploaded_file_path) {
    std::string lower = toLower(uploaded_file_path);
    if (endsWith(lower, ".onnx")) return VoicebankSourceFormat::Onnx;
    if (endsWith(lower, ".pth"))  return VoicebankSourceFormat::PthLegacy;
    return VoicebankSourceFormat::Unknown;
}

// Minimal hand-rolled JSON (avoids pulling in a JSON lib dependency for 5 fields).
std::optional<VoiceBank> loadVoicebankManifest(const std::string& manifest_json_path) {
    std::ifstream f(manifest_json_path);
    if (!f) return std::nullopt;
    std::stringstream buf;
    buf << f.rdbuf();
    std::string content = buf.str();

    auto extractString = [&](const std::string& key) -> std::string {
        auto pos = content.find("\"" + key + "\"");
        if (pos == std::string::npos) return "";
        pos = content.find(':', pos);
        auto start = content.find('"', pos) + 1;
        auto end = content.find('"', start);
        return content.substr(start, end - start);
    };
    auto extractNumber = [&](const std::string& key, double fallback) -> double {
        auto pos = content.find("\"" + key + "\"");
        if (pos == std::string::npos) return fallback;
        pos = content.find(':', pos);
        auto end = content.find_first_of(",}", pos);
        try {
            return std::stod(content.substr(pos + 1, end - pos - 1));
        } catch (...) {
            return fallback;
        }
    };

    VoiceBank vb;
    vb.name = extractString("name");
    vb.onnx_model_path = extractString("onnx_model_path");
    vb.onnx_index_path = extractString("onnx_index_path");
    vb.sample_rate = static_cast<int>(extractNumber("sample_rate", 40000));
    vb.default_pitch_shift = static_cast<float>(extractNumber("default_pitch_shift", 0.0));

    if (vb.name.empty() || vb.onnx_model_path.empty()) return std::nullopt;
    return vb;
}

bool writeVoicebankManifest(const VoiceBank& vb, const std::string& manifest_json_path) {
    std::ofstream f(manifest_json_path);
    if (!f) return false;
    f << "{\n"
      << "  \"name\": \"" << vb.name << "\",\n"
      << "  \"onnx_model_path\": \"" << vb.onnx_model_path << "\",\n"
      << "  \"onnx_index_path\": \"" << vb.onnx_index_path << "\",\n"
      << "  \"sample_rate\": " << vb.sample_rate << ",\n"
      << "  \"default_pitch_shift\": " << vb.default_pitch_shift << "\n"
      << "}\n";
    return true;
}

} // namespace vocasynth
