#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QListWidgetItem>
#include <QMainWindow>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QFileDialog>
#include <QUrl>
#include "playlist.h"
#include "navidromeclient.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    // allows us to do exactly what it says
public slots:


private slots:
    void openFile();
    void playPause();
    void nextSong();
    void previousSong();
    void onPositionChanged(qint64 position);
    void onDurationChanged(qint64 duration);
    void onVolumeChanged(int value);
    void onPlaybackStateChanged(QMediaPlayer::PlaybackState state);
    void onSliderMoved(int position);
    void onPlaylistItemClicked(QListWidgetItem *item);
    void onMediaStatusChanged(QMediaPlayer::MediaStatus status);
    void removeSelectedSong();
    void stopPlayback();
    void connectToDemoServer();
    void previewLoginPage();
    void onNavidromeSongs(const QList<RemoteSong> &songs);


private:
    Ui::MainWindow *ui;

    QString formatTime(qint64 ms);
    Playlist *playlist;
    QMediaPlayer *player;
    QAudioOutput *audioOutput;
    void updatePlaylistSelection();

    NavidromeClient *navidrome;
    QUrl urlFor(const Song* song) const;   // local file or Navidrome stream

};
#endif // MAINWINDOW_H
