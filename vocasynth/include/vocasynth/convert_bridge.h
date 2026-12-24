#pragma once
#include <QObject>
#include <QProcess>
#include <QString>

namespace vocasynth {

// Launches the bundled, embedded Python interpreter (shipped inside the app's
// own install folder, e.g. tools/pth2onnx/runtime/python.exe on Windows or an
// embedded python-build-standalone binary on macOS/Linux) to run convert.py
// against a single uploaded .pth file.
//
// The end user:
//   - never installs Python
//   - never sees a terminal or Python error
//   - never needs Python on PATH or anywhere else on their system
//
// This is identical in spirit to how apps like Blender or DaVinci Resolve
// ship a private, versioned Python purely for their own internal use.
class ConvertBridge : public QObject {
    Q_OBJECT
public:
    explicit ConvertBridge(QObject* parent = nullptr);

    // Fire-and-forget async conversion. Reports progress/completion via signals.
    void convertPthToOnnx(const QString& pth_path,
                          const QString& output_dir,
                          const QString& voicebank_name);

signals:
    void progress(double fraction, const QString& stage);
    void finished(bool success, const QString& output_onnx_path, const QString& error);

private slots:
    void onProcessOutput();
    void onProcessFinished(int exit_code, QProcess::ExitStatus status);

private:
    QProcess* process_ = nullptr;
    QString pending_output_path_;

    QString embeddedPythonExecutablePath() const;
    QString converterScriptPath() const;
};

} // namespace vocasynth
