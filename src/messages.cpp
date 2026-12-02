#include "messages.h"

namespace {
    enum class MsgType {
        Join,
        Left,
        Reassign,
        GameState,
        Info,
        Error,
    };

    const char* toString(Mark m) {
        switch (m) {
            case Mark::Empty: return "";
            case Mark::X:     return "X";
            case Mark::O:     return "O";
        }
        return "";
    }

    const char* toString(Status s) {
        switch (s) {
            case Status::Waiting: return "waiting";
            case Status::Playing: return "playing";
            case Status::Won:     return "won";
            case Status::Draw:    return "draw";
        }
        return "";
    }

    const char* toString(MsgType t) {
        switch (t) {
            case MsgType::Join:      return "join";
            case MsgType::Left:      return "left";
            case MsgType::Reassign:  return "reassign";
            case MsgType::GameState: return "gameState";
            case MsgType::Info:      return "info";
            case MsgType::Error:     return "error";
        }
        return "";
    }

    // anonymous namespace loads local "send" and
    // prevents overload of "send" syscall wrapper
    void send(connection *conn, MsgType type, const json &data = json::object()) {
        // Return silently if no connection
        if (!conn) return;
        json msg = {
            {"type", toString(type)},
            {"data", data}
        };
        conn->send_text(msg.dump());
    }

    json getState(const Game &game) {
        auto board = game.getCurrentBoard();
        std::array<std::string, 9> intBoard;
        for (int i = 0; i < 9; ++i) intBoard[i] = toString(board[i]);
        json data = {
            {"status", toString(game.getStatus())},
            {"turn", toString(game.getTurn())},
            {"winner", toString(game.getWinner())},
            {"board", intBoard}
        };
        return data;
    }
}

void msg::sendJoin(connection *conn, Mark mark, const std::string &id) {
    json data = {{"mark", toString(mark)}, {"roomId", id}};
    send(conn, MsgType::Join, data);
}

void msg::sendLeft(connection *conn) {
    send(conn, MsgType::Left);
}

void msg::sendReassign(connection *conn, Mark mark) {
    json data = {{"mark", toString(mark)}};
    send(conn, MsgType::Reassign, data);
}

void msg::sendState(connection *conn, const Game &game) {
    send(conn, MsgType::GameState, getState(game));
}

void msg::sendInfo(connection *conn, const std::string &msg) {
    json data = {{"message", msg}};
    send(conn, MsgType::Info, data);
}

void msg::sendError(connection *conn, const std::string &msg) {
    json data = {{"message", msg}};
    send(conn, MsgType::Error, data);
}

void msg::broadcastState(connection *a, connection *b, const Game &game) {
    json data = getState(game);
    send(a, MsgType::GameState, data);
    send(b, MsgType::GameState, data);
}

void msg::broadcastInfo(connection *a, connection *b, const std::string &msg) {
    json data = {{"message", msg}};
    send(a, MsgType::Info, data);
    send(b, MsgType::Info, data);
}
