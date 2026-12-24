#pragma once
#include "vocasynth/pipeline.h"
#include <string>

namespace vocasynth {

// Loads/saves a .vsproj (VocaSynth project) JSON file: notes, tempo, language.
// Deliberately simple/own format for v1; a .ustx/VSQx importer can be layered
// on top later by converting into this same ScoreProject struct.
bool loadScoreProject(const std::string& path, ScoreProject& out);
bool saveScoreProject(const ScoreProject& project, const std::string& path);

} // namespace vocasynth
