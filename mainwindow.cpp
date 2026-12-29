#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include <QUrl>
#include <QFileDialog>
#include <QDir>
#include <QDebug>
#include <QMenuBar>
#include <QAction>
#include <QStackedWidget>
#include <QQuickWidget>
#include <QQmlContext>
#include "logincontroller.h"
#include "navidromeclient.h"
#include "playercontroller.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    navidrome = new NavidromeClient(this);
    player = new PlayerController(navidrome, this);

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
    connect(playPauseAction, &QAction::triggered, player, &PlayerController::playPause);

    playbackMenu->addAction(playPauseAction);

    // more playback menu functionality
    QAction *nextAction = new QAction("Next", this);
    nextAction->setShortcut(QKeySequence("Right"));
    connect(nextAction, &QAction::triggered, player, &PlayerController::next);
    playbackMenu->addAction(nextAction);

    QAction *prevAction = new QAction("Prev", this);
    prevAction->setShortcut(QKeySequence("Left"));
    connect(prevAction, &QAction::triggered, player, &PlayerController::previous);
    playbackMenu->addAction(prevAction);

    playerActions = {openAction, playPauseAction, nextAction, prevAction};

    // the controls tell the player what to do
    connect(ui->prevButton, &QPushButton::clicked, player, &PlayerController::previous);
    connect(ui->playPauseButton, &QPushButton::clicked, player, &PlayerController::playPause);
    connect(ui->nextButton, &QPushButton::clicked, player, &PlayerController::next);
    connect(ui->stopButton, &QPushButton::clicked, player, &PlayerController::stop);
    connect(ui->progressSlider, &QSlider::sliderMoved, player, &PlayerController::seek);
    connect(ui->volumeSlider, &QSlider::valueChanged, player, &PlayerController::setVolume);
    connect(ui->playlistWidget, &QListWidget::itemClicked, this, [this](QListWidgetItem *item){
        player->playAt(ui->playlistWidget->row(item));
    });
    connect(ui->removeButton, &QPushButton::clicked, this, &MainWindow::removeSelectedSong);

    // the player tells the screen what to show
    connect(player, &PlayerController::playingChanged, this, [this](){
        ui->playPauseButton->setText(player->playing() ? "Pause" : "Play");
    });
    connect(player, &PlayerController::durationChanged, this, [this](){
        ui->progressSlider->setMaximum(player->duration());
    });
    connect(player, &PlayerController::volumeChanged, this, [this](){
        ui->volumeLabel->setText(QString("Volume: %1%").arg(player->volume()));
    });
    connect(player, &PlayerController::positionChanged, this, &MainWindow::showPosition);
    connect(player, &PlayerController::currentSongChanged, this, &MainWindow::showCurrentSong);

    // the list on screen copies the playlist
    connect(player, &PlayerController::songAdded, this, [this](const QString &title){
        ui->playlistWidget->addItem(title);
    });
    connect(player, &PlayerController::songRemoved, this, [this](int index){
        delete ui->playlistWidget->takeItem(index);
    });
    connect(player, &PlayerController::playlistCleared, ui->playlistWidget, &QListWidget::clear);

    // start at whatever the slider shows (otherwise audio is 100% while slider says 50%)
    player->setVolume(ui->volumeSlider->value());

    // Navidrome
    connect(navidrome, &NavidromeClient::requestFailed, this, [this](const QString &message){
        statusBar()->showMessage("Navidrome error: " + message);
        qDebug() << "Navidrome error:" << message;
    });
    connect(navidrome, &NavidromeClient::songsReceived, player, &PlayerController::addRemoteSongs);

    setupPages();
}

MainWindow::~MainWindow()
{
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

    if (!filePath.isEmpty())
        player->addLocalFile(filePath);
}

void MainWindow::removeSelectedSong(){
    player->removeAt(ui->playlistWidget->currentRow());   // does nothing if no row is selected
}

// ---------------- Showing the player's state ----------------

void MainWindow::showPosition(){
    static qint64 lastSecond= -1;
    qint64 currentSecond = player->position() / 1000;

    ui->progressSlider->setValue(player->position());

    if (currentSecond != lastSecond){
        lastSecond = currentSecond;

        QString title = player->currentTitle();
        QString status = QString(" %1 / %2 - %3")
                             .arg(formatTime(player->position()))
                             .arg(formatTime(player->duration()))
                             .arg(title.isEmpty() ? "No Song" : title);
        statusBar()->showMessage(status);
    }
}

void MainWindow::showCurrentSong(){
    ui->playlistWidget->setCurrentRow(player->currentIndex());

    if (player->currentIndex() < 0){   // no song, reset to idle
        setWindowTitle("Music Player");
        statusBar()->clearMessage();
    } else {
        setWindowTitle("Music Player - " + player->currentTitle());
    }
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

// ---------------- Pages ----------------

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
    player->clear();   // also empties the list on screen, through playlistCleared
    ui->progressSlider->setValue(0);

    setPlayerActionsEnabled(false);
    setWindowTitle("Music Player");
    statusBar()->clearMessage();

    pages->setCurrentWidget(loginPage);
    loginPage->setFocus();
}
