#include "handler.h"

static connection *playerx = nullptr;
static connection *playero = nullptr;

static Game game;

void open_socket(connection &conn) {
    json mesg;
    if (!playerx){
        playerx = &conn;
        msg::sendJoin(&conn, Mark::X);

        msg::sendInfo(&conn, "Waiting for Player 2");
        msg::sendState(playerx, game);

        std::cout << "Player X in\n\n";
    }
    else if (!playero) {
        msg::sendJoin(&conn, Mark::O);

        game.startGame();
        msg::broadcastInfo(playerx, playero, "Game Started, X to play");
        msg::broadcastState(playerx, playero, game);

        std::cout << "Player O on\n\nGame Started\n\n";
        
        game.draw_board();
    }
    else {
        msg::sendError(&conn, "No Spots Left. Closing connection");
        conn.close();
    }
}

void close_socket(connection &conn, const std::string &reason, uint16_t code) {
    if (&conn == playerx) {
        if (playero){
            msg::sendReassign(playero, Mark::X);
            playerx = playero;
            playero = nullptr;
        }
        else playerx = nullptr;
    }
    else if (&conn == playero) {
        msg::sendInfo(playerx, "Other player left, waiting for new player");
        playero = nullptr;
    }
    else return;
    game = Game();
    msg::broadcastState(playerx, playero, game);
}

void message(connection &conn, const std::string &data, bool isBinary) {
    Mark player;
    char playerChar;
    if (&conn == playerx) {
        player = Mark::X;
        playerChar = 'X';
    }
    else if (&conn == playero) {
        player= Mark::O;
        playerChar = 'O';
    }
    else return;

    json req = json::parse(data, nullptr, false);
    if (req.is_discarded() || !req.is_object()) {
        msg::sendError(&conn, "Invalid format");
        return;
    }
    if (!req.contains("type")) {
        msg::sendError(&conn, "Missing message type");
        return;
    }

    try {
        auto type = req["type"];
        if (type == "playMove") {
            if (!req.contains("cell") || !req["cell"].is_number_integer()) {
                msg::sendError(&conn, "Invalid or missing cell");
                return;
            }

            auto r = game.applyMove(player, req["cell"].get<int>());
            
            if (r == Result::CellOccupied)
                msg::sendError(&conn, "Cell is occupied. Try Again");
            else if (r == Result::NotStarted)
                msg::sendError(&conn, "Wait for game to start");
            else if (r == Result::NotYourTurn)
                msg::sendError(&conn, "Its not your turn");
            else if (r == Result::OutOfRange)
                msg::sendError(&conn, "Invalid cell");
            else if (r == Result::GameOver)
                msg::sendError(&conn, "Game is already over");
            else {
                msg::broadcastInfo(playerx, playero,
                    std::format("{} placed at cell {}", playerChar, req["cell"].get<int>())
                );

                game.draw_board();

                if (game.getStatus() != Status::Playing) {
                    if (game.getStatus() == Status::Won) {
                        msg::broadcastInfo(playerx, playero,
                            std::format("Player {} Wins!", playerChar)
                        );
                    }
                    else if (game.getStatus() == Status::Draw) {
                        msg::broadcastInfo(playerx, playero, "Game End in Draw");
                    }
                }
                msg::broadcastState(playerx, playero, game);
            }
        }
        else if (type == "restartGame") {
            if (game.getStatus() != Status::Draw && game.getStatus() != Status::Won) {
                msg::sendError(&conn, "Can only restart completed games");
                return;
            }
            game = Game();
            msg::broadcastInfo(playerx, playero, "New Game Created");
            
            if (playerx && playero) {
                game.startGame();
                msg::broadcastInfo(playerx, playero, "Game Started, X to play");

                game.draw_board();
            }
            msg::broadcastState(playerx, playero, game);
        }
        // All valid types
        // default
        else {
            msg::sendError(&conn, "Unknown message type");
            return;
        }
    }
    catch (const json::out_of_range &err) {
        msg::sendError(&conn, err.what());
        return;
    }
}
