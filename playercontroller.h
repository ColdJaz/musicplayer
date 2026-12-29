#ifndef PLAYERCONTROLLER_H
#define PLAYERCONTROLLER_H

#include <QObject>
#include <QList>
#include <QMediaPlayer>
#include <QString>
#include <QUrl>
#include "navidromeclient.h"
#include "playlist.h"

class QAudioOutput;

// Owns the music: the QMediaPlayer, the volume and the Playlist.
// It knows nothing about windows, buttons or sliders. The UI calls its
// functions and listens to its signals, so widgets and QML can both use it.
class PlayerController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(qint64 duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(QString currentTitle READ currentTitle NOTIFY currentSongChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentIndexChanged)

public:
    explicit PlayerController(NavidromeClient *client, QObject *parent = nullptr);
    ~PlayerController() override;

    bool playing() const;
    qint64 position() const;       // milliseconds
    qint64 duration() const;       // milliseconds
    int volume() const { return volumePercent; }   // 0 to 100
    QString currentTitle() const;  // empty if there is no song
    int currentIndex() const;      // -1 if there is no song

    void addLocalFile(const QString &filePath);
    void addRemoteSongs(const QList<RemoteSong> &songs);

public slots:   // QML can call public slots, just like Q_INVOKABLE functions
    void playPause();
    void next();
    void previous();
    void stop();
    void seek(qint64 position);
    void setVolume(int percent);
    void playAt(int index);
    void removeAt(int index);
    void clear();                  // stops and empties the playlist

signals:
    void playingChanged();
    void positionChanged();
    void durationChanged();
    void volumeChanged();
    void currentSongChanged();     // a different song, or none
    void currentIndexChanged();    // its place in the list, which also shifts when songs are removed

    // what the playlist on screen needs to copy
    void songAdded(const QString &title);
    void songRemoved(int index);
    void playlistCleared();

private:
    void playCurrent();            // loads and plays the playlist's current song
    void unload();                 // stops and lets go of the loaded song
    QUrl urlFor(const Song *song) const;   // local file or Navidrome stream
    void onDurationChanged(qint64 duration);
    void onMediaStatusChanged(QMediaPlayer::MediaStatus status);

    NavidromeClient *navidrome;    // owned by MainWindow
    QMediaPlayer *player;
    QAudioOutput *audioOutput;
    Playlist playlist;
    int volumePercent = 100;
};

#endif // PLAYERCONTROLLER_H
