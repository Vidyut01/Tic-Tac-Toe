#include "room.h"

Mark Room::addPlayer(connection *conn) {
    if (!x) {
        x = conn;
        std::cout << "Player X on\n\n";
    }
    else if (!o) {
        o = conn;
        std::cout << "Player O on\n\n";
    }
    else return Mark::Empty;
    
    if (x && o) game.startGame();

    return seatOf(conn);
}

void Room::removePlayer(connection *conn) {
    auto m = seatOf(conn);
    if (m == Mark::X) {
        x = nullptr;
        std::cout << "Player X out\n\n";
    }
    else if (m == Mark::O) {
        o = nullptr;
        std::cout << "Player O out\n\n";
    }
    else return;

    game = Game{};
}

void Room::restartGame() {
    (game = Game{}).startGame();
}
