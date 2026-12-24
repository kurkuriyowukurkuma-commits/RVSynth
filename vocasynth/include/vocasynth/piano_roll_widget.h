#pragma once
#include <QWidget>
#include "vocasynth/pipeline.h"

namespace vocasynth {

// Minimal piano-roll style note editor. v1 scope: add/edit notes with
// pitch+duration+lyric, enough to drive the DiffSinger->RVC pipeline.
// A full UTAU/VSQx-style editor can replace this later.
class PianoRollWidget : public QWidget {
    Q_OBJECT
public:
    explicit PianoRollWidget(QWidget* parent = nullptr);

    ScoreProject currentScore() const;
    void setScore(const ScoreProject& score);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    ScoreProject score_;
};

} // namespace vocasynth
