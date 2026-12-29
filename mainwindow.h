#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QList>
#include <QMainWindow>

class QAction;
class QStackedWidget;
class QQuickWidget;
class LoginController;
class NavidromeClient;
class PlayerController;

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
    void removeSelectedSong();

    // these copy the player's news onto the screen
    void showPosition();
    void showCurrentSong();

    void onLoggedIn();
    void onLoggedOut();


private:
    Ui::MainWindow *ui;

    QString formatTime(qint64 ms);

    // the two pages of the app, shown one at a time
    void setupPages();
    void setPlayerActionsEnabled(bool enabled);
    QList<QAction*> playerActions;
    QStackedWidget *pages;
    QQuickWidget *loginPage;    // QML
    QWidget *playerPage;        // the widgets from mainwindow.ui
    LoginController *loginController;

    NavidromeClient *navidrome;
    PlayerController *player;   // the music itself
};
#endif // MAINWINDOW_H
