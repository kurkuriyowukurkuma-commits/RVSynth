#include "vocasynth/piano_roll_widget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QInputDialog>

namespace vocasynth {

static constexpr int kPixelsPerSecond = 100;
static constexpr int kPixelsPerSemitone = 10;
static constexpr int kLowestMidiShown = 48; // C3
static constexpr int kHighestMidiShown = 84; // C6

PianoRollWidget::PianoRollWidget(QWidget* parent) : QWidget(parent) {
    score_.tempo_bpm = 120.0;
    setMinimumSize(800, (kHighestMidiShown - kLowestMidiShown) * kPixelsPerSemitone);
}

ScoreProject PianoRollWidget::currentScore() const {
    return score_;
}

void PianoRollWidget::setScore(const ScoreProject& score) {
    score_ = score;
    update();
}

void PianoRollWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(30, 30, 34));

    // Grid: horizontal lines per semitone
    p.setPen(QColor(50, 50, 56));
    for (int midi = kLowestMidiShown; midi <= kHighestMidiShown; ++midi) {
        int y = (kHighestMidiShown - midi) * kPixelsPerSemitone;
        p.drawLine(0, y, width(), y);
    }

    // Notes
    for (const auto& note : score_.notes) {
        int x = static_cast<int>(note.start_sec * kPixelsPerSecond);
        int w = static_cast<int>(note.duration_sec * kPixelsPerSecond);
        int y = (kHighestMidiShown - note.midi_pitch) * kPixelsPerSemitone;

        p.setBrush(QColor(90, 170, 255));
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(x, y, std::max(w, 4), kPixelsPerSemitone - 1, 2, 2);

        p.setPen(Qt::white);
        p.drawText(x + 3, y + kPixelsPerSemitone - 2, QString::fromStdString(note.lyric));
    }
}

void PianoRollWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) return;

    double start_sec = event->pos().x() / static_cast<double>(kPixelsPerSecond);
    int midi = kHighestMidiShown - event->pos().y() / kPixelsPerSemitone;

    bool ok = false;
    QString lyric = QInputDialog::getText(this, "Lyric", "Enter syllable:", QLineEdit::Normal, "la", &ok);
    if (!ok || lyric.isEmpty()) return;

    Note n;
    n.start_sec = start_sec;
    n.duration_sec = 0.5;
    n.midi_pitch = midi;
    n.lyric = lyric.toStdString();
    score_.notes.push_back(n);

    update();
}

} // namespace vocasynth
