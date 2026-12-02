#include "handler.h"

static void set_id(connection *conn, const std::string &id);
static const std::string* get_id(connection *conn);
static void delete_id(connection *conn);

static std::unordered_map<std::string, Room> rooms;

void open_socket(connection &conn) {
    std::cout << conn.get_remote_ip() << " connected" << std::endl;
    conn.userdata(nullptr);
}

void close_socket(connection &conn, const std::string &reason, uint16_t code) {
    std::string playerRoom = "";
    if (auto *id = get_id(&conn)) playerRoom = *id;

    Room *curr_room = nullptr;
    if (playerRoom != "") {
        auto it = rooms.find(playerRoom);
        if (it != rooms.end())
            curr_room = &it->second;
    }

    if (curr_room) {
        curr_room->removePlayer(&conn);
        if (curr_room->isEmpty())
            rooms.erase(playerRoom);
        else
            msg::broadcastState(curr_room->getX(), curr_room->getO(), curr_room->getGame());
    }

    delete_id(&conn);
}

void message(connection &conn, const std::string &data, bool isBinary) {
    std::string playerRoom = "";
    if (auto *id = get_id(&conn)) playerRoom = *id;

    Room *curr_room = nullptr;
    if (playerRoom != "") {
        auto it = rooms.find(playerRoom);
        if (it == rooms.end()) {
            // Should Never Reach Here
            delete_id(&conn);
            msg::sendError(&conn, "You are in an invalid room. Room will be cleared");
            return;
        }
        curr_room = &it->second;
    }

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
        if (type == "createRoom") {
            if (curr_room) {
                msg::sendError(&conn, "Cannot create a new room while in a room");
                return;
            }
            std::string room_id;
            do {room_id = generate_id();} while (rooms.contains(room_id));
            auto &room = rooms.emplace(room_id, Room(room_id)).first->second;

            auto m = room.addPlayer(&conn);
            set_id(&conn, room_id);

            msg::sendJoin(&conn, m, room_id);
            msg::sendState(&conn, room.getGame());
        }
        else if (type == "joinRoom") {
            if (curr_room) {
                msg::sendError(&conn, "Cannot join a new room while in a room");
                return;
            }
            if (!req.contains("roomId") || !req["roomId"].is_string()) {
                msg::sendError(&conn, "Missing or invalid room code");
                return;
            }

            auto room_id = req["roomId"].get<std::string>();
            auto it = rooms.find(room_id);
            if (it == rooms.end()) {
                msg::sendError(&conn, "No room with given room code");
                return;
            }
            auto &room = it->second;

            auto m = room.addPlayer(&conn);
            if (m == Mark::Empty) {
                msg::sendError(&conn, "Room is full");
                return;
            }
            set_id(&conn, room_id);

            msg::sendJoin(&conn, m, room_id);
            msg::broadcastState(room.getX(), room.getO(), room.getGame());
        }
        else if (type == "leaveRoom") {
            if (!curr_room) {
                msg::sendError(&conn, "You are not in a room");
                return;
            }

            curr_room->removePlayer(&conn);
            delete_id(&conn);

            msg::sendLeft(&conn);

            if (curr_room->isEmpty())
                rooms.erase(playerRoom);
            else
                msg::broadcastState(curr_room->getX(), curr_room->getO(), curr_room->getGame());
        }

        else if (type == "playMove") {
            if (!curr_room) {
                msg::sendError(&conn, "You are not in a room");
                return;
            }

            if (!req.contains("cell") || !req["cell"].is_number_integer()) {
                msg::sendError(&conn, "Invalid or missing cell");
                return;
            }

            auto &game = curr_room->getGame();

            auto r = game.applyMove(curr_room->seatOf(&conn), req["cell"].get<int>());
            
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
                // Purely for debug
                game.draw_board();

                msg::broadcastState(curr_room->getX(), curr_room->getO(), game);
            }
        }
        else if (type == "restartGame") {
            if (!curr_room) {
                msg::sendError(&conn, "You are not in a room");
                return;
            }

            auto &game = curr_room->getGame();
            if (game.getStatus() != Status::Draw && game.getStatus() != Status::Won) {
                msg::sendError(&conn, "Can only restart completed games");
                return;
            }

            curr_room->restartGame();

            game.draw_board();

            msg::broadcastState(curr_room->getX(), curr_room->getO(), game);
        }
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

void set_id(connection *conn, const std::string &id) {
    if (auto *existing = static_cast<std::string *>(conn->userdata())) {
        *existing = id;
    }
    else {
        conn->userdata(new std::string(id));
    }
}

const std::string* get_id(connection *conn) {
    return static_cast<std::string *>(conn->userdata());
}

void delete_id(connection *conn) {
    delete static_cast<std::string *>(conn->userdata());
    conn->userdata(nullptr);
}
