#include "navidromeclient.h"

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonParseError>
#include <QCryptographicHash>
#include <QRandomGenerator>

static const char *API_VERSION = "1.16.1";
static const char *CLIENT_NAME = "musicplayer";

NavidromeClient::NavidromeClient(QObject *parent)
    : QObject(parent)
    , network(new QNetworkAccessManager(this))
{}

void NavidromeClient::setCredentials(const QString &serverUrl, const QString &username, const QString &pw)
{
    server = serverUrl.trimmed();
    while (server.endsWith('/'))   // "https://x.com/" -> "https://x.com"
        server.chop(1);
    user = username;
    password = pw;
    loggedIn = false;
}

// A random string, different for every request
static QString makeSalt()
{
    const QString chars = "abcdefghijklmnopqrstuvwxyz0123456789";
    QString salt;
    for (int i = 0; i < 12; i++)
        salt += chars.at(QRandomGenerator::global()->bounded(chars.size()));
    return salt;
}

QUrlQuery NavidromeClient::authQuery(bool json) const
{
    // Token auth: send md5(password + salt) instead of the password itself
    QString salt = makeSalt();
    QString token = QCryptographicHash::hash((password + salt).toUtf8(),
                                             QCryptographicHash::Md5).toHex();
    QUrlQuery q;
    q.addQueryItem("u", QString::fromLatin1(QUrl::toPercentEncoding(user)));   // keeps "+" and "&" intact
    q.addQueryItem("t", token);
    q.addQueryItem("s", salt);
    q.addQueryItem("v", API_VERSION);
    q.addQueryItem("c", CLIENT_NAME);
    if (json)
        q.addQueryItem("f", "json");   // left off for audio, or the server answers in JSON
    return q;
}

QUrl NavidromeClient::apiUrl(const QString &endpoint, const QUrlQuery &extra, bool json) const
{
    QUrl url(server + "/rest/" + endpoint);
    QUrlQuery q = authQuery(json);
    for (const auto &item : extra.queryItems())
        q.addQueryItem(item.first, item.second);
    url.setQuery(q);
    return url;
}

// Our own messages, because Qt's errorString() can contain the full request URL,
// which includes login details
static QString networkErrorText(QNetworkReply *reply)
{
    switch (reply->error()) {
    case QNetworkReply::HostNotFoundError:
        return "Couldn't find that server. Check the address and your internet connection.";
    case QNetworkReply::ConnectionRefusedError:
        return "The server refused the connection. Is Navidrome running there?";
    case QNetworkReply::OperationCanceledError:   // what our 15 second timeout reports
    case QNetworkReply::TimeoutError:
        return "The server took too long to answer.";
    case QNetworkReply::SslHandshakeFailedError:
        return "Couldn't make a secure connection to that server.";
    case QNetworkReply::ContentNotFoundError:
        return "No Navidrome server found at that address.";
    default:
        return QString("Couldn't reach the server (network error %1).").arg(int(reply->error()));
    }
}

void NavidromeClient::get(const QString &endpoint, const QUrlQuery &extra,
                          std::function<void(const QJsonObject &)> onSuccess,
                          std::function<void(const QString &)> onError)
{
    QNetworkRequest request(apiUrl(endpoint, extra));
    request.setTransferTimeout(15000);   // give up after 15 seconds without data
    QNetworkReply *reply = network->get(request);

    // Runs later, when the server answers
    connect(reply, &QNetworkReply::finished, this, [reply, onSuccess, onError]() {
        reply->deleteLater();

        // Problem reaching the server at all (wrong address, offline, ...)
        if (reply->error() != QNetworkReply::NoError) {
            onError(networkErrorText(reply));
            return;
        }

        QJsonParseError parseError;
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll(), &parseError);
        if (parseError.error != QJsonParseError::NoError) {
            onError("The server's answer wasn't valid JSON. Is this a Navidrome server?");
            return;
        }

        // The Subsonic API answers HTTP 200 even for a wrong password,
        // so the real result is in "status"
        QJsonObject response = doc.object().value("subsonic-response").toObject();
        if (response.value("status").toString() != "ok") {
            QJsonObject err = response.value("error").toObject();
            onError(err.value("message").toString("Unknown server error"));
            return;
        }

        onSuccess(response);
    });
}

void NavidromeClient::login()
{
    get("ping", QUrlQuery(),
        [this](const QJsonObject &) {
            loggedIn = true;
            emit loginSucceeded();
        },
        [this](const QString &message) {
            loggedIn = false;
            emit loginFailed(message);
        });
}

void NavidromeClient::logout()
{
    // Drop requests that are still waiting, so their songs can't show up after logging out
    const QList<QNetworkReply *> waiting = network->findChildren<QNetworkReply *>();
    for (QNetworkReply *reply : waiting) {
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }

    server.clear();
    user.clear();
    password.clear();
    loggedIn = false;
}

void NavidromeClient::fetchRandomSongs(int count)
{
    QUrlQuery extra;
    extra.addQueryItem("size", QString::number(count));

    get("getRandomSongs", extra,
        [this](const QJsonObject &response) {
            QList<RemoteSong> songs;
            const QJsonArray list = response.value("randomSongs").toObject()
                                            .value("song").toArray();
            for (const QJsonValue &value : list) {
                QJsonObject o = value.toObject();
                RemoteSong s;
                s.id = o.value("id").toString();
                s.title = o.value("title").toString();
                s.artist = o.value("artist").toString();
                s.album = o.value("album").toString();
                s.durationMs = qint64(o.value("duration").toInt()) * 1000;  // server gives seconds
                songs.append(s);
            }
            emit songsReceived(songs);
        },
        [this](const QString &message) {
            emit requestFailed(message);
        });
}

QUrl NavidromeClient::streamUrl(const QString &songId) const
{
    QUrlQuery extra;
    extra.addQueryItem("id", songId);
    return apiUrl("stream", extra, false);   // no f=json: we want audio back
}
