#pragma once

#include "crow/crow_all.h"

#include "game.h"

#include <string>

using crow::websocket::connection;

class Room {
private:
    std::string id;
    Game game;
    connection *x = nullptr, *o = nullptr;

public:
    Room(std::string id) : id(id) {}

    Mark seatOf(connection *conn) const {
        if (!conn) return Mark::Empty;
        if (conn == x) return Mark::X;
        if (conn == o) return Mark::O;
        return Mark::Empty;
    }
    bool isEmpty() const {return !x and !o;}
    Game& getGame() {return game;}
    connection* getX() const {return x;}
    connection* getO() const {return o;}

    Mark addPlayer(connection *conn);
    void removePlayer(connection *conn);
    void restartGame();
};
