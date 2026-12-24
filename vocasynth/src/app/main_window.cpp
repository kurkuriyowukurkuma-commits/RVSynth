#include "vocasynth/main_window.h"
#include "vocasynth/voicebank_manager.h"
#include "vocasynth/piano_roll_widget.h"
#include "vocasynth/pipeline.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QListWidget>
#include <QProgressBar>
#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QWidget>
#include <QLabel>

namespace vocasynth {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    voicebank_manager_ = new VoicebankManager(this);
    buildUi();
    refreshVoicebankList();

    connect(voicebank_manager_, &VoicebankManager::conversionStarted, this,
            [this](const QString& name) {
        progress_bar_->setValue(0);
        progress_bar_->setFormat("Converting '" + name + "'... %p%");
        progress_bar_->setVisible(true);
    });
    connect(voicebank_manager_, &VoicebankManager::conversionProgress, this,
            [this](const QString&, double frac) {
        progress_bar_->setValue(static_cast<int>(frac * 100));
    });
    connect(voicebank_manager_, &VoicebankManager::voicebankReady, this,
            [this](const QString& name) {
        progress_bar_->setVisible(false);
        refreshVoicebankList();
        QMessageBox::information(this, "Voicebank ready",
                                  "'" + name + "' is ready to use.");
    });
    connect(voicebank_manager_, &VoicebankManager::conversionFailed, this,
            [this](const QString& name, const QString& error) {
        progress_bar_->setVisible(false);
        QMessageBox::warning(this, "Conversion failed",
                              "Could not prepare voicebank '" + name + "':\n" + error);
    });
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi() {
    auto* central = new QWidget(this);
    auto* mainLayout = new QHBoxLayout(central);

    // Left: piano roll / score editor
    piano_roll_ = new PianoRollWidget(this);
    mainLayout->addWidget(piano_roll_, /*stretch*/ 3);

    // Right: voicebank panel
    auto* rightPanel = new QWidget(this);
    auto* rightLayout = new QVBoxLayout(rightPanel);

    rightLayout->addWidget(new QLabel("Voicebanks", this));

    voicebank_list_ = new QListWidget(this);
    rightLayout->addWidget(voicebank_list_);

    auto* uploadBtn = new QPushButton("Upload voicebank (.pth / .onnx)", this);
    connect(uploadBtn, &QPushButton::clicked, this, &MainWindow::onUploadVoicebankClicked);
    rightLayout->addWidget(uploadBtn);

    progress_bar_ = new QProgressBar(this);
    progress_bar_->setVisible(false);
    rightLayout->addWidget(progress_bar_);

    render_button_ = new QPushButton("Render", this);
    connect(render_button_, &QPushButton::clicked, this, &MainWindow::onRenderClicked);
    rightLayout->addWidget(render_button_);

    mainLayout->addWidget(rightPanel, /*stretch*/ 1);

    setCentralWidget(central);
    resize(1200, 700);
    setWindowTitle("VocaSynth");
}

void MainWindow::refreshVoicebankList() {
    voicebank_list_->clear();
    for (const auto& vb : voicebank_manager_->listInstalled()) {
        voicebank_list_->addItem(QString::fromStdString(vb.name));
    }
}

void MainWindow::onUploadVoicebankClicked() {
    QString file = QFileDialog::getOpenFileName(
        this, "Select RVC voicebank file", QString(),
        "RVC Voicebank (*.pth *.onnx)");
    if (file.isEmpty()) return;

    bool ok = false;
    QString name = QInputDialog::getText(this, "Voicebank name",
                                          "Display name for this voicebank:",
                                          QLineEdit::Normal, "", &ok);
    if (!ok || name.trimmed().isEmpty()) return;

    // Note to user: .pth triggers a brief one-time internal conversion step;
    // .onnx is registered immediately. Either way no Python is ever surfaced.
    voicebank_manager_->importVoicebankFile(file, name.trimmed());
}

void MainWindow::onRenderClicked() {
    auto selected = voicebank_list_->currentItem();
    if (!selected) {
        QMessageBox::warning(this, "No voicebank selected", "Please select or upload a voicebank first.");
        return;
    }

    QString outPath = QFileDialog::getSaveFileName(this, "Save rendered vocal", "output.wav", "WAV (*.wav)");
    if (outPath.isEmpty()) return;

    PipelineConfig cfg;
    cfg.diffsinger_model_path = "models/default_voice/model.onnx";
    cfg.hubert_model_path = "models/hubert_base.onnx";
    cfg.rmvpe_model_path = "models/rmvpe.onnx";
    cfg.output_wav_path = outPath.toStdString();

    ScoreProject score = piano_roll_->currentScore();

    for (const auto& vb : voicebank_manager_->listInstalled()) {
        if (QString::fromStdString(vb.name) != selected->text()) continue;

        Pipeline pipeline(cfg);
        progress_bar_->setVisible(true);
        progress_bar_->setFormat("Rendering... %p%");
        bool ok = pipeline.render(score, vb, [this](double frac, const std::string& stage) {
            progress_bar_->setValue(static_cast<int>(frac * 100));
            progress_bar_->setFormat(QString::fromStdString(stage) + " %p%");
        });
        progress_bar_->setVisible(false);

        if (!ok) {
            QMessageBox::warning(this, "Render failed", QString::fromStdString(pipeline.lastError()));
        } else {
            QMessageBox::information(this, "Done", "Rendered to " + outPath);
        }
        return;
    }
}

} // namespace vocasynth
