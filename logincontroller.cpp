#include "logincontroller.h"
#include "navidromeclient.h"

#include <QSettings>
#include <QUrl>

LoginController::LoginController(NavidromeClient *client, QObject *parent)
    : QObject(parent)
    , navidrome(client)
{
    connect(navidrome, &NavidromeClient::loginSucceeded, this, [this]() {
        setBusy(false);

        // remember these for next time. The password is never saved.
        QSettings settings;
        settings.setValue("login/server", pendingServer);
        settings.setValue("login/username", navidrome->username());

        emit loggedIn();
    });
    connect(navidrome, &NavidromeClient::loginFailed, this, [this](const QString &message) {
        setBusy(false);
        setErrorMessage(message);
    });
}

void LoginController::login(const QString &serverUrl, const QString &username, const QString &password)
{
    if (isBusy) return;   // already waiting for an answer

    QString server = serverUrl.trimmed();
    QString user = username.trimmed();

    // the password isn't trimmed: spaces can be part of it
    if (server.isEmpty() || user.isEmpty() || password.isEmpty()) {
        setErrorMessage("Please fill in all three fields.");
        return;
    }

    // "music.example.com" -> "https://music.example.com"
    if (!server.contains("://"))
        server = "https://" + server;

    QUrl url(server);
    if (url.host().isEmpty() || (url.scheme() != "https" && url.scheme() != "http")) {
        setErrorMessage("That server address doesn't look right.");
        return;
    }

    setErrorMessage("");
    setBusy(true);
    pendingServer = server;
    navidrome->setCredentials(server, user, password);
    navidrome->login();   // the answer arrives later, in the constructor's two connects
}

void LoginController::logout()
{
    navidrome->logout();
    setErrorMessage("");
    emit loggedOut();
}

QString LoginController::savedServer() const
{
    return QSettings().value("login/server").toString();   // empty if nothing was saved
}

QString LoginController::savedUsername() const
{
    return QSettings().value("login/username").toString();
}

void LoginController::setBusy(bool busy)
{
    if (isBusy == busy) return;
    isBusy = busy;
    emit busyChanged();   // tells QML to update everything that uses "busy"
}

void LoginController::setErrorMessage(const QString &message)
{
    if (error == message) return;
    error = message;
    emit errorMessageChanged();
}
