#include "mainwindow.h"

// the main QT classes
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QFileDialog>
#include <QSlider>
#include <QPushButton>
#include <QLabel>


#include <QApplication>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    // "Basic" looks the same on every system and lets us restyle every control
    QQuickStyle::setStyle("Basic");

    MainWindow w;
    w.show();
    return QCoreApplication::exec();
}
