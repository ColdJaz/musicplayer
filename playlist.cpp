#include "playlist.h"
#include <QDebug>

Playlist::Playlist()
    : head(nullptr)
    , tail(nullptr)
    , current(nullptr)
    , count(0)
{}

Playlist::~Playlist(){
    // go thru the list and delete every node
    Song* song = head;
    while (song != nullptr){
        Song* next = song->next;
        delete song;
        song = next;

    }
}

void Playlist::addSong(const QString &title, const QString &filePath, qint64 duration, const QString &songId){
    Song* newSong= new Song(title, filePath, duration, songId);

    if (head ==nullptr){
        // then set as first song
        head = newSong;
        tail = newSong;
        current = newSong;
    } else {
        // put at the end
        newSong->prev = tail;
        tail->next = newSong;
        tail = newSong;
    }

    count++;
    qDebug() << "Added song:" << title;

}

void Playlist::removeSong(Song* song){
    if (song == nullptr){
        return;
    }

    // correct neighbour links
    if (song->prev) song->prev->next = song->next;
    if (song->next) song->next->prev = song->prev;

    // if we also need to update tail and head
    if (song == head) head = song->next;
    if (song == tail) tail = song->prev;

    // incase removing current song
    if (song == current) current = song->next ? song->next : song->prev;

    count--;
    delete song;

}

void Playlist::clear(){
    // removeSong() moves head forward each time, until the list is empty
    while (head != nullptr)
        removeSong(head);
}

Song* Playlist::next(){
    if (current && current->next){
        current = current->next;
        qDebug() << "Next song:" << current->title;
        return current;
    }

    return nullptr;
}

Song* Playlist::previous() {
    if (current && current->prev){
        current = current->prev;
        qDebug() << "Previous song:" << current->title;
        return current;
    }
    return nullptr;
}

Song* Playlist::getCurrent() const {
    return current;
}

// helping to display the playlist
Song* Playlist::setCurrentByIndex(int index){
    if (index < 0 || index >= count) return nullptr;

    // walk the list from the head, index steps forward
    Song* node = head;
    for (int i =0; i < index; i++)
        node = node->next;

    current = node;
    return current;

}

Song* Playlist::getAt(int index) const {
    if (index < 0 || index >= count) return nullptr;
    Song* node = head;
    for (int i = 0; i < index; i++)
        node = node->next;
    return node;

}


Song* Playlist::getHead() const{
    return head;
}

int Playlist::size() const{
    return count;
}