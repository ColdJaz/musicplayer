#ifndef SONG_H
#define SONG_H

#include <QString>

struct Song {
    QString title;
    QString filePath;
    qint64 duration;
    QString songId;   // Navidrome song ID; empty for local files

    Song* prev;
    Song* next;

    //constructor to prevent dangling pointers
    Song(const QString &title, const QString &filePath, qint64 duration,
         const QString &songId = QString())
        : title(title)
        , filePath(filePath)
        , duration(duration)
        , songId(songId)
        , prev(nullptr)
        , next(nullptr)
    {}
};

#endif // SONG_H
