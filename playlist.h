#ifndef PLAYLIST_H
#define PLAYLIST_H

#include "song.h"

class Playlist
{
public:
    Playlist();
    ~Playlist();

    void addSong(const QString &title, const QString &filePath, qint64 duration,
                 const QString &songId = QString());
    void removeSong(Song* song);
    void clear();   // removes every song

    Song* next();
    Song* previous();
    Song* getCurrent() const;
    Song* getHead() const;
    // helping display the playlist
    Song* setCurrentByIndex(int index);
    Song* getAt(int index) const;
    int size() const;


private:
    Song* head;
    Song* tail;
    Song* current;
    int count;
};

#endif // PLAYLIST_H
