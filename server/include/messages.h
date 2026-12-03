#pragma once

#include "nlohmann/json.hpp"
#include "crow/crow_all.h"

#include "game.h"

#include <span>
#include <array>

using nlohmann::json;
using crow::websocket::connection;

// Holds all used messages to client. All are null-safe and no-op on null connections.
namespace msg {
    void sendJoin(connection *conn, Mark mark, const std::string &id);
    void sendLeft(connection *conn);
    void sendReassign(connection *conn, Mark mark);
    void sendState(connection *conn, const Game& game);
    void sendInfo(connection *conn, const std::string& message);
    void sendError(connection *conn, const std::string& message);
    void broadcastState(connection *a, connection *b, const Game& game);
    void broadcastInfo(connection *a, connection *b, const std::string& message);
}
