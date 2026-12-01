#pragma once

#include "crow/crow_all.h"
#include "nlohmann/json.hpp"

#include "game.h"

#include <string>
#include <format>
#include <array>

#define OPEN_HANDLER open_socket
#define MESSAGE_HANDLER message
#define CLOSE_HANDLER close_socket

using nlohmann::json;
using crow::websocket::connection;

void open_socket(connection &conn);
void close_socket(connection &conn, const std::string &reason, uint16_t code);
void message(connection &conn, const std::string &data, bool isBinary);

enum MessageType {
    MESSAGE_INFO,
    MESSAGE_ERROR
};
