#include "room.h"

Mark Room::addPlayer(connection *conn) {
    if (!x) x = conn;
    else if (!o) o = conn;
    else return Mark::Empty;
    
    if (x && o) game.startGame();

    return seatOf(conn);
}

void Room::removePlayer(connection *conn) {
    auto m = seatOf(conn);
    if (m == Mark::X) x = nullptr;
    else if (m == Mark::O) o = nullptr;
    else return;

    game = Game{};
}

void Room::restartGame() {
    (game = Game{}).startGame();
}
