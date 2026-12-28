#include "mainwindow.h"
#include "./ui_mainwindow.h"

//media libraries
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QUrl>
#include <QFileDialog>
#include <QDir>
#include <QDebug>
#include <QMenuBar>
#include <QAction>
#include <QFileInfo>
#include <QStackedWidget>
#include <QQuickWidget>
#include <QQmlContext>
#include "playlist.h"
#include "logincontroller.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    player = new QMediaPlayer(this);
    audioOutput = new QAudioOutput(this);

    player->setAudioOutput(audioOutput);
    // start the audio at whatever the slider shows (otherwise audio is 100% while slider says 50%)
    audioOutput->setVolume(ui->volumeSlider->value() / 100.0f);

    connect(player, &QMediaPlayer::errorOccurred, this,
            [](QMediaPlayer::Error error, const QString &errorString){
        qDebug() << "Error:" << errorString;
    });

    connect(player, &QMediaPlayer::positionChanged, this, &MainWindow::onPositionChanged);
    connect(player, &QMediaPlayer::durationChanged, this, &MainWindow::onDurationChanged);

    // all of the following is working to have a menu bar that is attempting to open a file without ui
    QMenu *fileMenu = menuBar()->addMenu("File");

    QAction *openAction = new QAction("Open File...", this);
    openAction->setShortcut(QKeySequence("Ctrl+O"));
    connect(openAction, &QAction::triggered, this, &MainWindow::openFile);

    fileMenu->addAction(openAction);

    // playback menu
    QMenu *playbackMenu = menuBar()->addMenu("Playback");

    QAction *playPauseAction = new QAction("Play/Pause", this);
    playPauseAction->setShortcut(QKeySequence("Space"));
    connect(playPauseAction, &QAction::triggered, this, &MainWindow::playPause);

    playbackMenu->addAction(playPauseAction);

    playlist = new Playlist();

    // more playback menu functionality
    QAction *nextAction = new QAction("Next", this);
    nextAction->setShortcut(QKeySequence("Right"));
    connect(nextAction, &QAction::triggered, this, &MainWindow::nextSong);
    playbackMenu->addAction(nextAction);

    QAction *prevAction = new QAction("Prev", this);
    prevAction->setShortcut(QKeySequence("Left"));
    connect(prevAction, &QAction::triggered, this, &MainWindow::previousSong);
    playbackMenu->addAction(prevAction);

    playerActions = {openAction, playPauseAction, nextAction, prevAction};

    //volume slider ui link

    connect(ui->volumeSlider, &QSlider::valueChanged,
            this, &MainWindow::onVolumeChanged);

    // navgiation buttons
    connect(ui->prevButton, &QPushButton::clicked,
            this, &MainWindow::previousSong);
    connect(ui->playPauseButton, &QPushButton::clicked,
            this, &MainWindow::playPause);
    connect(ui->nextButton, &QPushButton::clicked,
            this, &MainWindow::nextSong);
    connect(player, &QMediaPlayer::playbackStateChanged,
            this, &MainWindow::onPlaybackStateChanged);

    //progress slider link
    connect(ui->progressSlider, &QSlider::sliderMoved, this, &MainWindow::onSliderMoved);

    //link to playlist item clicked
    connect(ui->playlistWidget, &QListWidget::itemClicked,
            this, &MainWindow::onPlaylistItemClicked);

    //auto advance link
    connect(player, &QMediaPlayer::mediaStatusChanged,
            this, &MainWindow::onMediaStatusChanged);

    //stop n remove buttons
    connect(ui->removeButton, &QPushButton::clicked, this, &MainWindow::removeSelectedSong);
    connect(ui->stopButton, &QPushButton::clicked, this, &MainWindow::stopPlayback);

    // Navidrome client
    navidrome = new NavidromeClient(this);

    connect(navidrome, &NavidromeClient::requestFailed, this, [this](const QString &message){
        statusBar()->showMessage("Navidrome error: " + message);
        qDebug() << "Navidrome error:" << message;
    });
    connect(navidrome, &NavidromeClient::songsReceived,
            this, &MainWindow::onNavidromeSongs);

    setupPages();
}

MainWindow::~MainWindow()
{
    delete playlist;
    delete ui;
}

// basic open file opening
void MainWindow::openFile(){
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "Open Audio File",
        QDir::homePath(),
        // This allows us to prompt the user
        "Audio Files (*.mp3 *.wav *.flac *.ogg *.aiff)"
        );

    if (!filePath.isEmpty()){
        QString title = QFileInfo(filePath).baseName();

        playlist->addSong(title, filePath, 0);

        // adding the song to the visible list

        ui->playlistWidget->addItem(title);

        if (player->playbackState() != QMediaPlayer::PlayingState){

            playlist->setCurrentByIndex(playlist->size() - 1);
            player->setSource(QUrl::fromLocalFile(filePath));
            player->play();
            setWindowTitle("Music Player - " + title);
            updatePlaylistSelection();
        }

        qDebug() << "Added to playlist:" << title;
    }

}

// pause logic
void MainWindow::playPause(){
    if (player->playbackState() == QMediaPlayer::PlayingState){
        player->pause();
    } else {
        player->play();
    }
}

void MainWindow::onPositionChanged(qint64 position){
    static qint64 lastSecond= -1;
    qint64 currentSecond = position / 1000;

    ui->progressSlider->blockSignals(true);
    ui->progressSlider->setValue(position);
    ui->progressSlider->blockSignals(false);


    if (currentSecond != lastSecond){
        lastSecond = currentSecond;

        qint64 duration = player->duration();
        QString status = QString(" %1 / %2 - %3")
                             .arg(formatTime(position))
                             .arg(formatTime(duration))
                             .arg(playlist->getCurrent() ? playlist->getCurrent()->title : "No Song");
        statusBar()->showMessage(status);
    }
}

void MainWindow::onDurationChanged(qint64 duration) {
    qDebug() << "Total duration:" << duration / 1000 << "s";
    ui->progressSlider->setMaximum(duration);

    if (playlist->getCurrent()){
        playlist->getCurrent()->duration = duration;
    }
}

// basic forward and back navigation
void MainWindow::nextSong(){
    Song* song = playlist->next();
    if (song){
        player->setSource(urlFor(song));
        player->play();
        setWindowTitle("Music Player - " + song->title);
        qDebug() << "Now playing:" << song->title;

    } else {
        qDebug() << "already at the end of the playlist";
    }

    updatePlaylistSelection();
}

void MainWindow::previousSong(){
    Song* song = playlist->previous();
    if (song){
        player->setSource(urlFor(song));
        player->play();
        setWindowTitle("Music Player - " + song->title);
        qDebug() << "Now playing:" << song->title;
    } else {
        qDebug() << "Already at the beginning of the playlist";
    }

    updatePlaylistSelection();
}

// making the runtime

QString MainWindow::formatTime(qint64 ms){
    qint64 totalSeconds = ms / 1000;
    qint64 minutes = totalSeconds / 60;
    qint64 seconds = totalSeconds % 60;
    // pads the seconds so its always 00
    return QString("%1:%2")
        .arg(minutes)
        .arg(seconds, 2, 10, QChar('0'));

}

void MainWindow::onVolumeChanged(int value){
    float volume = value / 100.0f;
    audioOutput->setVolume(volume);
    ui->volumeLabel->setText(QString("Volume: %1%").arg(value));
}

void MainWindow::onPlaybackStateChanged(QMediaPlayer::PlaybackState state){
    if (state == QMediaPlayer::PlayingState){
        ui->playPauseButton->setText("Pause");
    } else {
        ui->playPauseButton->setText("Play");
    }
}

// Progress slider stuff
void MainWindow::onSliderMoved(int position) {
    player->setPosition(position);
}

// defining playlist things
void MainWindow::onPlaylistItemClicked(QListWidgetItem *item){
    int index = ui->playlistWidget->row(item);
    Song* song = playlist->setCurrentByIndex(index);

    if (song) {
        player->setSource(urlFor(song));
        player->play();
        setWindowTitle("Music Player - " + song->title);

    }

    updatePlaylistSelection();

}

void MainWindow::updatePlaylistSelection(){
    Song* current = playlist->getCurrent();
    if (!current) return;


    // walking from the head to find the index of the current song
    int index = 0;
    Song* node = playlist->getHead();
    while (node && node != current){
        node = node->next;
        index++;
    }
    ui->playlistWidget->setCurrentRow(index);


}

// auto advance
void MainWindow::onMediaStatusChanged(QMediaPlayer::MediaStatus status){
    if (status == QMediaPlayer::EndOfMedia) {
        Song* current = playlist->getCurrent();
        if (current && current->next){
            nextSong();
        }
    }
}

void MainWindow::removeSelectedSong(){
    int row = ui->playlistWidget->currentRow();

    if (row < 0 ) return;

    Song* song = playlist->getAt(row);
    if (!song) return;

    bool wasCurrent = (song == playlist->getCurrent());

    playlist->removeSong(song);
    delete ui->playlistWidget->takeItem(row);
    // checks if the removed song was playing
    if (wasCurrent){
        Song* newCurrent = playlist->getCurrent();
        if (newCurrent){
            //updating if there is a new song in line, statrts playing it and moves along
            player->setSource(urlFor(newCurrent));
            player->play();
            setWindowTitle("Music Player - " + newCurrent->title);
            updatePlaylistSelection();
        } else { // there is no next song, reset to idle
            player->stop();
            player->setSource(QUrl());
            setWindowTitle("Music Player");
            statusBar()->clearMessage();

        }
    }
}

void MainWindow::stopPlayback(){
    player->stop();
}

// ---------------- Navidrome ----------------

// Decides where a song's audio comes from
QUrl MainWindow::urlFor(const Song* song) const {
    if (!song->songId.isEmpty())
        return navidrome->streamUrl(song->songId);   // remote: build a fresh stream URL
    return QUrl::fromLocalFile(song->filePath);        // local file
}

// Puts the login page and the player in a stack, which shows one page at a time
void MainWindow::setupPages(){
    loginPage = new QQuickWidget(this);

    // child of loginPage, so it stays alive as long as the QML that uses it
    loginController = new LoginController(navidrome, loginPage);
    connect(loginController, &LoginController::loggedIn, this, &MainWindow::onLoggedIn);
    connect(loginController, &LoginController::loggedOut, this, &MainWindow::onLoggedOut);

    QMenu *accountMenu = menuBar()->addMenu("Account");
    QAction *logoutAction = new QAction("Log Out", this);
    connect(logoutAction, &QAction::triggered, loginController, &LoginController::logout);
    accountMenu->addAction(logoutAction);
    playerActions.append(logoutAction);   // off on the login page, like the player's actions

    loginPage->setResizeMode(QQuickWidget::SizeRootObjectToView);   // QML fills the window
    // must come before setSource, so the name exists when the QML file loads
    loginPage->rootContext()->setContextProperty("loginController", loginController);
    loginPage->setSource(QUrl("qrc:/qt/qml/PlayerUi/qml/LoginPage.qml"));

    playerPage = takeCentralWidget();   // everything designed in mainwindow.ui

    pages = new QStackedWidget(this);
    pages->addWidget(loginPage);
    pages->addWidget(playerPage);
    setCentralWidget(pages);

    // start on the login page, with the player's menus and shortcuts switched off
    pages->setCurrentWidget(loginPage);
    loginPage->setFocus();
    setPlayerActionsEnabled(false);
    setWindowTitle("Music Player");
}

void MainWindow::setPlayerActionsEnabled(bool enabled){
    for (QAction *action : playerActions)
        action->setEnabled(enabled);
}

void MainWindow::onLoggedIn(){
    pages->setCurrentWidget(playerPage);
    setPlayerActionsEnabled(true);
    statusBar()->showMessage("Connected to Navidrome as " + navidrome->username());
    navidrome->fetchRandomSongs(20);
}

// Empties the player and goes back to the login page
void MainWindow::onLoggedOut(){
    player->stop();
    player->setSource(QUrl());
    playlist->clear();
    ui->playlistWidget->clear();
    ui->progressSlider->setValue(0);

    setPlayerActionsEnabled(false);
    setWindowTitle("Music Player");
    statusBar()->clearMessage();

    pages->setCurrentWidget(loginPage);
    loginPage->setFocus();
}

void MainWindow::onNavidromeSongs(const QList<RemoteSong> &songs){
    int firstNewIndex = playlist->size();

    for (const RemoteSong &s : songs){
        QString label = s.artist.isEmpty() ? s.title : s.artist + " - " + s.title;
        // filePath stays empty: remote songs are found by their ID instead
        playlist->addSong(label, QString(), s.durationMs, s.id);
        ui->playlistWidget->addItem(label);
    }
    qDebug() << "Loaded" << songs.size() << "songs from Navidrome";

    // If nothing is playing, start the first song we just added
    if (!songs.isEmpty() && player->playbackState() != QMediaPlayer::PlayingState){
        Song* first = playlist->setCurrentByIndex(firstNewIndex);
        if (first){
            player->setSource(urlFor(first));
            player->play();
            setWindowTitle("Music Player - " + first->title);
            updatePlaylistSelection();
        }
    }
}
