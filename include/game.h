#pragma once

#include <iostream>
#include <tuple>
#include <span>


enum class Mark {
    Empty,
    X,
    O
};

enum class Status {
    Waiting,
    Playing,
    Won,
    Draw
};

enum class Result {
    Ok,
    NotYourTurn,
    OutOfRange,
    CellOccupied,
    GameOver,
    NotStarted
};

class Game {
private:
    Mark board[9] = {};
    Mark turn = Mark::X;
    Status status = Status::Waiting;
    Mark winner = Mark::Empty;

public:
    Status getStatus() const {return status;}
    Mark getWinner() const {return winner;}
    Mark getTurn() const {return turn;}
    std::span<const Mark> getCurrentBoard() const {return board;}

    void startGame();
    Result applyMove(Mark who, int cell);

    void draw_board() const;

private:
    void checkWinner();
};