#include "handler.h"

// Private Declarations
static void sendMessage(MessageType type, connection *conn, const std::string &msg);
static void sendState(connection *conn);
static json getState();

static connection *playerx = nullptr;
static connection *playero = nullptr;

static Game game;

void open_socket(connection &conn) {
    json mesg;
    if (!playerx){
        playerx = &conn;
        mesg = {
            {"type", "join"},
            {"player", "X"}
        };
        conn.send_text(mesg.dump());

        sendMessage(MESSAGE_INFO, &conn, "Waiting for Player 2");

        sendState(playerx);

        std::cout << "Player X in\n\n";
    }
    else if (!playero) {
        playero = &conn;
        mesg = {
            {"type", "join"},
            {"player", "O"}
        };
        conn.send_text(mesg.dump());

        game.startGame();
        sendMessage(MESSAGE_INFO, &conn, "Game Started, X to play");
        sendMessage(MESSAGE_INFO, playerx, "Game Started, X to play");

        sendState(playerx);
        sendState(playero);

        std::cout << "Player O on\n\nGame Started\n\n";
        
        game.draw_board();
    }
    else {
        sendMessage(MESSAGE_ERROR, &conn, "No Spots Left. Closing connection");
        conn.close();
    }
}

void close_socket(connection &conn, const std::string &reason, uint16_t code) {
    if (&conn == playerx) {
        if (playero){
            sendMessage(MESSAGE_INFO, playero, "Other player left, waiting for new player");
            json mesg = {
                {"type", "reassign"},
                {"player", "X"}
            };
            playero->send_text(mesg.dump());
            playerx = playero;
            playero = nullptr;
        }
        else playerx = nullptr;
    }
    else if (&conn == playero) {
        if (playerx) {
            sendMessage(MESSAGE_INFO, playerx, "Other player left, waiting for new player");
        }
        playero = nullptr;
    }
    else return;
    game = Game();
    if (playerx) sendState(playerx);
    if (playero) sendState(playero);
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
        sendMessage(MESSAGE_ERROR, &conn, "Invalid format");
        return;
    }
    if (!req.contains("type")) {
        sendMessage(MESSAGE_ERROR, &conn, "Missing message type");
        return;
    }

    try {
        auto type = req["type"];
        if (type == "playMove") {
            if (!req.contains("cell") || !req["cell"].is_number_integer()) {
                sendMessage(MESSAGE_ERROR, &conn, "Invalid or missing cell");
                return;
            }

            auto r = game.applyMove(player, req["cell"].get<int>());
            
            if (r == Result::CellOccupied)
                sendMessage(MESSAGE_ERROR, &conn, "Cell is occupied. Try Again");
            else if (r == Result::NotStarted)
                sendMessage(MESSAGE_ERROR, &conn, "Wait for game to start");
            else if (r == Result::NotYourTurn)
                sendMessage(MESSAGE_ERROR, &conn, "Its not your turn");
            else if (r == Result::OutOfRange)
                sendMessage(MESSAGE_ERROR, &conn, "Invalid cell");
            else if (r == Result::GameOver) {
                sendMessage(MESSAGE_ERROR, &conn, "Game is already over");
            }
            else {
                std::string mesg = std::format("{} placed at cell {}", playerChar, req["cell"].get<int>());
                sendMessage(MESSAGE_INFO, playerx, mesg);
                sendMessage(MESSAGE_INFO, playero, mesg);

                game.draw_board();

                if (game.getStatus() != Status::Playing) {
                    if (game.getStatus() == Status::Won) {
                        mesg = std::format("Player {} Wins!", playerChar);
                        sendMessage(MESSAGE_INFO, playerx, mesg);
                        sendMessage(MESSAGE_INFO, playero, mesg);
                    }
                    else if (game.getStatus() == Status::Draw) {
                        mesg = "Game End in Draw";
                        sendMessage(MESSAGE_INFO, playerx, mesg);
                        sendMessage(MESSAGE_INFO, playero, mesg);
                    }
                }
                sendState(playerx);
                sendState(playero);
            }
        }
        else if (type == "restartGame") {
            if (game.getStatus() != Status::Draw && game.getStatus() != Status::Won) {
                sendMessage(MESSAGE_ERROR, &conn, "Can only restart completed games");
                return;
            }
            game = Game();
            std::string mesg = "New Game Created";
            sendMessage(MESSAGE_INFO, playerx, mesg);
            sendMessage(MESSAGE_INFO, playero, mesg);
            
            if (playerx && playero) {
                game.startGame();
                mesg = "Game Started, X to play";
                sendMessage(MESSAGE_INFO, playerx, mesg);
                sendMessage(MESSAGE_INFO, playero, mesg);

                game.draw_board();
            }
            sendState(playerx);
            sendState(playero);
        }
        // All valid types
        // default
        else {
            sendMessage(MESSAGE_ERROR, &conn, "Unknown message type");
            return;
        }
    }
    catch (const json::out_of_range &err) {
        sendMessage(MESSAGE_ERROR, &conn, err.what());
        return;
    }
}

void sendMessage(MessageType type, connection *conn, const std::string &msg) {
    if (!conn) return;
    json res = {{"message", msg}};
    if (type == MESSAGE_ERROR)
        res["type"] = "error";
    else if (type == MESSAGE_INFO)
        res["type"] = "info"; 
    conn->send_text(res.dump());
    return;
}

inline const char* toString(Mark m) {
    switch (m) {
        case Mark::Empty: return "";
        case Mark::X:     return "X";
        case Mark::O:     return "O";
    }
    return "";
}

inline const char* toString(Status s) {
    switch (s) {
        case Status::Waiting: return "waiting";
        case Status::Playing: return "playing";
        case Status::Won:     return "won";
        case Status::Draw:    return "draw";
    }
    return "";
}

json getState() {
    auto board = game.getCurrentBoard();
    std::array<std::string, 9> intBoard;
    for (int i = 0; i < 9; ++i) intBoard[i] = toString(board[i]);
    json state = {
        {"status", toString(game.getStatus())},
        {"turn", toString(game.getTurn())},
        {"winner", toString(game.getWinner())},
        {"board", intBoard}
    };
    return state;
}

void sendState(connection *conn) {
    if (!conn) return;
    json state = {
        {"type", "gameState"},
        {"state", getState()}
    };
    conn->send_text(state.dump());
}
