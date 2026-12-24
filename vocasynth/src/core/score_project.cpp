#include "vocasynth/score_project.h"
#include <fstream>
#include <sstream>

namespace vocasynth {

bool saveScoreProject(const ScoreProject& project, const std::string& path) {
    std::ofstream f(path);
    if (!f) return false;
    f << "{\n  \"tempo_bpm\": " << project.tempo_bpm
      << ",\n  \"language\": \"" << project.language << "\",\n  \"notes\": [\n";
    for (size_t i = 0; i < project.notes.size(); ++i) {
        const auto& n = project.notes[i];
        f << "    {\"start_sec\": " << n.start_sec
          << ", \"duration_sec\": " << n.duration_sec
          << ", \"midi_pitch\": " << n.midi_pitch
          << ", \"lyric\": \"" << n.lyric << "\"}"
          << (i + 1 < project.notes.size() ? ",\n" : "\n");
    }
    f << "  ]\n}\n";
    return true;
}

bool loadScoreProject(const std::string& path, ScoreProject& out) {
    std::ifstream f(path);
    if (!f) return false;
    std::stringstream buf;
    buf << f.rdbuf();
    std::string content = buf.str();

    // Minimal parse sufficient for our own emitted format (v1 scope).
    // A full JSON lib (e.g. nlohmann::json) should replace this once the
    // project format stabilizes / a real score editor (piano roll) is wired up.
    auto find_double = [&](const std::string& key, size_t from = 0) -> std::pair<double, size_t> {
        auto pos = content.find("\"" + key + "\"", from);
        if (pos == std::string::npos) return {0.0, std::string::npos};
        pos = content.find(':', pos);
        size_t end = content.find_first_of(",}\n", pos);
        return {std::stod(content.substr(pos + 1, end - pos - 1)), end};
    };

    out.tempo_bpm = find_double("tempo_bpm").first;

    size_t search_from = 0;
    while (true) {
        auto start_pos = content.find("\"start_sec\"", search_from);
        if (start_pos == std::string::npos) break;

        Note n;
        auto [start_sec, p1] = find_double("start_sec", search_from);
        auto [dur, p2] = find_double("duration_sec", p1);
        auto [pitch, p3] = find_double("midi_pitch", p2);
        n.start_sec = start_sec;
        n.duration_sec = dur;
        n.midi_pitch = static_cast<int>(pitch);

        auto lyric_pos = content.find("\"lyric\"", p3);
        auto qstart = content.find('"', content.find(':', lyric_pos)) + 1;
        auto qend = content.find('"', qstart);
        n.lyric = content.substr(qstart, qend - qstart);

        out.notes.push_back(n);
        search_from = qend;
    }

    return true;
}

} // namespace vocasynth
