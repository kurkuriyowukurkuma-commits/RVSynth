#include "vocasynth/convert_bridge.h"
#include <QCoreApplication>
#include <QDir>
#include <QRegularExpression>

namespace vocasynth {

ConvertBridge::ConvertBridge(QObject* parent) : QObject(parent) {}

QString ConvertBridge::embeddedPythonExecutablePath() const {
    QString appDir = QCoreApplication::applicationDirPath();
#ifdef Q_OS_WIN
    return QDir(appDir).filePath("tools/pth2onnx/runtime/python.exe");
#elif defined(Q_OS_MAC)
    return QDir(appDir).filePath("../Resources/tools/pth2onnx/runtime/bin/python3");
#else
    return QDir(appDir).filePath("tools/pth2onnx/runtime/bin/python3");
#endif
}

QString ConvertBridge::converterScriptPath() const {
    QString appDir = QCoreApplication::applicationDirPath();
    return QDir(appDir).filePath("tools/pth2onnx/convert.py");
}

void ConvertBridge::convertPthToOnnx(const QString& pth_path,
                                      const QString& output_dir,
                                      const QString& voicebank_name) {
    QDir().mkpath(output_dir);
    pending_output_path_ = QDir(output_dir).filePath(voicebank_name + ".onnx");

    process_ = new QProcess(this);
    process_->setProcessChannelMode(QProcess::MergedChannels);

    connect(process_, &QProcess::readyReadStandardOutput, this, &ConvertBridge::onProcessOutput);
    connect(process_, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &ConvertBridge::onProcessFinished);

    QStringList args;
    args << converterScriptPath()
         << "--input" << pth_path
         << "--output" << pending_output_path_
         << "--name" << voicebank_name
         << "--progress-json"; // script prints {"progress": 0.4, "stage": "..."} lines to stdout

    // Isolate the embedded interpreter completely from any system Python:
    // no PYTHONPATH/PYTHONHOME inheritance, no reliance on user's own install.
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.remove("PYTHONPATH");
    env.remove("PYTHONHOME");
    process_->setProcessEnvironment(env);

    emit progress(0.0, "Starting conversion");
    process_->start(embeddedPythonExecutablePath(), args);
}

void ConvertBridge::onProcessOutput() {
    const QByteArray chunk = process_->readAllStandardOutput();
    for (const QByteArray& lineBytes : chunk.split('\n')) {
        QString line = QString::fromUtf8(lineBytes).trimmed();
        if (line.isEmpty()) continue;

        static const QRegularExpression progressRe(
            "\"progress\"\\s*:\\s*([0-9.]+).*\"stage\"\\s*:\\s*\"([^\"]*)\"");
        auto match = progressRe.match(line);
        if (match.hasMatch()) {
            emit progress(match.captured(1).toDouble(), match.captured(2));
        }
    }
}

void ConvertBridge::onProcessFinished(int exit_code, QProcess::ExitStatus status) {
    bool ok = (status == QProcess::NormalExit && exit_code == 0);
    if (ok) {
        emit finished(true, pending_output_path_, QString());
    } else {
        QString err = QString::fromUtf8(process_->readAllStandardError());
        emit finished(false, QString(), err.isEmpty() ? "Conversion process exited abnormally" : err);
    }
    process_->deleteLater();
    process_ = nullptr;
}

} // namespace vocasynth
