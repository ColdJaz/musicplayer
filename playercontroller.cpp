#include "playercontroller.h"

#include <QAudioOutput>
#include <QDebug>
#include <QFileInfo>

PlayerController::PlayerController(NavidromeClient *client, QObject *parent)
    : QObject(parent)
    , navidrome(client)
    , player(new QMediaPlayer(this))
    , audioOutput(new QAudioOutput(this))
{
    player->setAudioOutput(audioOutput);

    connect(player, &QMediaPlayer::errorOccurred, this,
            [](QMediaPlayer::Error, const QString &errorString){
        qDebug() << "Error:" << errorString;
    });

    // pass the player's news on to whoever is showing it
    connect(player, &QMediaPlayer::playbackStateChanged, this, &PlayerController::playingChanged);
    connect(player, &QMediaPlayer::positionChanged, this, &PlayerController::positionChanged);

    connect(player, &QMediaPlayer::durationChanged, this, &PlayerController::onDurationChanged);
    connect(player, &QMediaPlayer::mediaStatusChanged, this, &PlayerController::onMediaStatusChanged);
}

PlayerController::~PlayerController() = default;

// ---------------- What the UI can read ----------------

bool PlayerController::playing() const {
    return player->playbackState() == QMediaPlayer::PlayingState;
}

qint64 PlayerController::position() const {
    return player->position();
}

qint64 PlayerController::duration() const {
    return player->duration();
}

QString PlayerController::currentTitle() const {
    Song* current = playlist.getCurrent();
    return current ? current->title : QString();
}

int PlayerController::currentIndex() const {
    Song* current = playlist.getCurrent();
    if (!current) return -1;

    // walking from the head to find the index of the current song
    int index = 0;
    Song* node = playlist.getHead();
    while (node && node != current){
        node = node->next;
        index++;
    }
    return index;
}

// ---------------- Playback ----------------

void PlayerController::playPause(){
    if (playing()){
        player->pause();
    } else {
        player->play();
    }
}

void PlayerController::next(){
    if (playlist.next())
        playCurrent();
    else
        qDebug() << "already at the end of the playlist";
}

void PlayerController::previous(){
    if (playlist.previous())
        playCurrent();
    else
        qDebug() << "Already at the beginning of the playlist";
}

void PlayerController::stop(){
    player->stop();
}

void PlayerController::seek(qint64 position){
    player->setPosition(position);
}

void PlayerController::setVolume(int percent){
    percent = qBound(0, percent, 100);
    if (percent == volumePercent) return;

    volumePercent = percent;
    audioOutput->setVolume(percent / 100.0f);
    emit volumeChanged();
}

void PlayerController::playAt(int index){
    if (playlist.setCurrentByIndex(index))
        playCurrent();
}

void PlayerController::playCurrent(){
    Song* song = playlist.getCurrent();
    if (!song) return;

    player->setSource(urlFor(song));
    player->play();
    qDebug() << "Now playing:" << song->title;
    emit currentSongChanged();
    emit currentIndexChanged();
}

void PlayerController::unload(){
    player->stop();
    player->setSource(QUrl());
}

// Decides where a song's audio comes from
QUrl PlayerController::urlFor(const Song *song) const {
    if (!song->songId.isEmpty())
        return navidrome->streamUrl(song->songId);   // remote: build a fresh stream URL
    return QUrl::fromLocalFile(song->filePath);        // local file
}

void PlayerController::onDurationChanged(qint64 duration){
    if (playlist.getCurrent())
        playlist.getCurrent()->duration = duration;
    emit durationChanged();
}

// auto advance
void PlayerController::onMediaStatusChanged(QMediaPlayer::MediaStatus status){
    if (status == QMediaPlayer::EndOfMedia) {
        Song* current = playlist.getCurrent();
        if (current && current->next)
            next();
    }
}

// ---------------- Playlist ----------------

void PlayerController::addLocalFile(const QString &filePath){
    QString title = QFileInfo(filePath).baseName();
    playlist.addSong(title, filePath, 0);
    emit songAdded(title);

    // If nothing is playing, start the song we just added
    if (!playing())
        playAt(playlist.size() - 1);
}

void PlayerController::addRemoteSongs(const QList<RemoteSong> &songs){
    int firstNewIndex = playlist.size();

    for (const RemoteSong &s : songs){
        QString title = s.artist.isEmpty() ? s.title : s.artist + " - " + s.title;
        // filePath stays empty: remote songs are found by their ID instead
        playlist.addSong(title, QString(), s.durationMs, s.id);
        emit songAdded(title);
    }
    qDebug() << "Loaded" << songs.size() << "songs from Navidrome";

    // If nothing is playing, start the first song we just added
    if (!songs.isEmpty() && !playing())
        playAt(firstNewIndex);
}

void PlayerController::removeAt(int index){
    Song* song = playlist.getAt(index);
    if (!song) return;

    bool wasCurrent = (song == playlist.getCurrent());

    playlist.removeSong(song);
    emit songRemoved(index);

    if (wasCurrent && playlist.getCurrent()){
        playCurrent();               // move along to the song that took its place
    } else if (wasCurrent){
        unload();                    // that was the last song, reset to idle
        emit currentSongChanged();
        emit currentIndexChanged();
    } else {
        emit currentIndexChanged();  // same song, but its index may have shifted
    }
}

void PlayerController::clear(){
    unload();
    playlist.clear();
    emit playlistCleared();
    emit currentSongChanged();
    emit currentIndexChanged();
}
