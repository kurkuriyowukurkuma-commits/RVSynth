#pragma once
#include <QObject>
#include <QString>
#include <vector>
#include "vocasynth/voicebank.h"

namespace vocasynth {

// Manages the user's installed voicebanks (stored under the app's data dir,
// e.g. ~/.vocasynth/voicebanks/<name>/{model.onnx, index.onnx, manifest.json}).
//
// When the user uploads a raw RVC .pth, this class calls ConvertBridge to run
// the one-time, fully invisible conversion to ONNX using the bundled,
// embedded Python+PyTorch runtime -- the only place Python exists anywhere
// in this product, and the user never sees or installs it themselves.
class VoicebankManager : public QObject {
    Q_OBJECT
public:
    explicit VoicebankManager(QObject* parent = nullptr);

    std::vector<VoiceBank> listInstalled() const;

    // Handles both .onnx (direct copy) and .pth (triggers background convert).
    // Emits voicebankReady(name) when usable, or conversionFailed(error).
    void importVoicebankFile(const QString& file_path, const QString& display_name);

signals:
    void conversionStarted(const QString& name);
    void conversionProgress(const QString& name, double fraction);
    void voicebankReady(const QString& name);
    void conversionFailed(const QString& name, const QString& error);

private:
    QString dataDir() const;
};

} // namespace vocasynth
