#include "vocasynth/voicebank_manager.h"
#include "vocasynth/convert_bridge.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace vocasynth {

VoicebankManager::VoicebankManager(QObject* parent) : QObject(parent) {}

QString VoicebankManager::dataDir() const {
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(base + "/voicebanks");
    return base + "/voicebanks";
}

std::vector<VoiceBank> VoicebankManager::listInstalled() const {
    std::vector<VoiceBank> result;
    QDir dir(dataDir());
    for (const QString& sub : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        QString manifest = dir.filePath(sub + "/manifest.json");
        if (auto vb = loadVoicebankManifest(manifest.toStdString())) {
            result.push_back(*vb);
        }
    }
    return result;
}

void VoicebankManager::importVoicebankFile(const QString& file_path, const QString& display_name) {
    QString ext = QFileInfo(file_path).suffix().toLower();
    QString vb_dir = dataDir() + "/" + display_name;
    QDir().mkpath(vb_dir);

    if (ext == "onnx") {
        // Already in native format -- just register it, no Python involved at all.
        QString dest = vb_dir + "/model.onnx";
        QFile::copy(file_path, dest);

        VoiceBank vb;
        vb.name = display_name.toStdString();
        vb.onnx_model_path = dest.toStdString();
        vb.sample_rate = 40000;
        writeVoicebankManifest(vb, (vb_dir + "/manifest.json").toStdString());

        emit voicebankReady(display_name);
        return;
    }

    if (ext == "pth") {
        emit conversionStarted(display_name);

        auto* bridge = new ConvertBridge(this);
        connect(bridge, &ConvertBridge::progress, this, [this, display_name](double frac, const QString& stage) {
            emit conversionProgress(display_name, frac);
            Q_UNUSED(stage);
        });
        connect(bridge, &ConvertBridge::finished, this,
                [this, display_name, vb_dir, bridge](bool ok, const QString& onnx_path, const QString& error) {
            if (ok) {
                VoiceBank vb;
                vb.name = display_name.toStdString();
                vb.onnx_model_path = onnx_path.toStdString();
                vb.sample_rate = 40000;
                writeVoicebankManifest(vb, (vb_dir + "/manifest.json").toStdString());
                emit voicebankReady(display_name);
            } else {
                emit conversionFailed(display_name, error);
            }
            bridge->deleteLater();
        });

        bridge->convertPthToOnnx(file_path, vb_dir, display_name);
        return;
    }

    emit conversionFailed(display_name, "Unsupported voicebank file type: ." + ext);
}

} // namespace vocasynth
