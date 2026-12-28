#ifndef NAVIDROMECLIENT_H
#define NAVIDROMECLIENT_H

#include <QObject>
#include <QString>
#include <QList>
#include <QUrl>
#include <QUrlQuery>
#include <QJsonObject>
#include <functional>

class QNetworkAccessManager;

// Plain data for one song, as the Navidrome server describes it
struct RemoteSong {
    QString id;          // Navidrome's ID for the song (used to build the stream URL)
    QString title;
    QString artist;
    QString album;
    qint64  durationMs = 0;
};

// Talks to a Navidrome server through the Subsonic API (plain HTTP + JSON)
class NavidromeClient : public QObject
{
    Q_OBJECT
public:
    explicit NavidromeClient(QObject *parent = nullptr);

    void setCredentials(const QString &serverUrl, const QString &username, const QString &password);
    void login();                          // checks the credentials with /rest/ping
    void logout();                         // forgets the login details
    void fetchRandomSongs(int count = 20); // asks the server for some random songs

    // Builds a playable URL for a song. Contains login details, so never save it.
    QUrl streamUrl(const QString &songId) const;

    bool isLoggedIn() const { return loggedIn; }
    QString username() const { return user; }

signals:
    void loginSucceeded();
    void loginFailed(const QString &message);
    void songsReceived(const QList<RemoteSong> &songs);
    void requestFailed(const QString &message);

private:
    // Adds u, t, s, v, c (and f=json for normal API calls) to every request
    QUrlQuery authQuery(bool json) const;
    QUrl apiUrl(const QString &endpoint, const QUrlQuery &extra, bool json = true) const;

    // Sends a GET request and calls onSuccess with the "subsonic-response" object,
    // or onError with a readable message
    void get(const QString &endpoint, const QUrlQuery &extra,
             std::function<void(const QJsonObject &)> onSuccess,
             std::function<void(const QString &)> onError);

    QNetworkAccessManager *network;
    QString server;
    QString user;
    QString password;   // kept in memory only, never written to disk
    bool loggedIn = false;
};

#endif // NAVIDROMECLIENT_H
