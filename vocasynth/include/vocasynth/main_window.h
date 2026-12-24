#pragma once
#include <QMainWindow>
#include <memory>
#include "vocasynth/pipeline.h"

QT_BEGIN_NAMESPACE
class QProgressBar;
class QListWidget;
class QPushButton;
QT_END_NAMESPACE

namespace vocasynth {

class PianoRollWidget;
class VoicebankManager;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onUploadVoicebankClicked();
    void onRenderClicked();

private:
    PianoRollWidget* piano_roll_;
    VoicebankManager* voicebank_manager_;
    QListWidget* voicebank_list_;
    QProgressBar* progress_bar_;
    QPushButton* render_button_;

    void buildUi();
    void refreshVoicebankList();
};

} // namespace vocasynth
