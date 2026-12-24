#include <QApplication>
#include "vocasynth/main_window.h"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("VocaSynth");
    QApplication::setOrganizationName("VocaSynth");

    vocasynth::MainWindow window;
    window.show();

    return app.exec();
}
