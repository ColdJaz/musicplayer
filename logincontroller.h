#ifndef LOGINCONTROLLER_H
#define LOGINCONTROLLER_H

#include <QObject>
#include <QString>

class NavidromeClient;

// The bridge between the QML login page and NavidromeClient.
// QML reads the properties and calls login(). It never talks to the server itself.
class LoginController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)

public:
    explicit LoginController(NavidromeClient *client, QObject *parent = nullptr);

    bool busy() const { return isBusy; }
    QString errorMessage() const { return error; }

    // Q_INVOKABLE lets QML call this function
    Q_INVOKABLE void login(const QString &serverUrl, const QString &username, const QString &password);

signals:
    void busyChanged();
    void errorMessageChanged();
    void loggedIn();

private:
    void setBusy(bool busy);
    void setErrorMessage(const QString &message);

    NavidromeClient *navidrome;   // owned by MainWindow
    bool isBusy = false;
    QString error;
};

#endif // LOGINCONTROLLER_H
