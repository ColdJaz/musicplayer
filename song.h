#ifndef SONG_H
#define SONG_H

#include <QString>

struct Song {
    QString title;
    QString filePath;
    qint64 duration;

    Song* prev;
    Song* next;

    //constructor to prevent dangling pointers
    Song(const QString &title, const QString &filePath, qint64 duration)
        : title(title)
        , filePath(filePath)
        , duration(duration)
        , prev(nullptr)
        , next(nullptr)
    {}
};

#endif // SONG_H
