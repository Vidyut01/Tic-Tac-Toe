#include "game.h"

void Game::draw_board() const {
    const auto symbol = [](Mark s, int i) -> char {
        return (s != Mark::Empty) ? (s == Mark::X) ? 'X' : 'O' : i + '0';
    };
    std::cout << std::endl;
    int i = 0;
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            std::cout << " " << symbol(board[i], i);
            if (col != 2) std::cout << " |";
            ++i;
        }
        std::cout << std::endl;
        if (row != 2) std::cout << "---+---+---" << std::endl;
    }
    std::cout << std::endl;
}

void Game::startGame() {
    if (status != Status::Waiting) return;
    status = Status::Playing;
}

Result Game::applyMove(Mark who, int cell) {
    if (status == Status::Waiting) return Result::NotStarted;
    if (status != Status::Playing) return Result::GameOver;
    if (who != turn) return Result::NotYourTurn;
    if (cell < 0 || cell >= 9) return Result::OutOfRange;
    if (board[cell] != Mark::Empty) return Result::CellOccupied;

    board[cell] = who;

    checkWinner();
    if (status == Status::Playing) turn = (turn == Mark::X) ? Mark::O : Mark::X;

    return Result::Ok;
}

void Game::checkWinner() {
    static constexpr std::tuple<int, int, int> checks[8] = {
        {0,1,2}, {3,4,5}, {6,7,8},
        {0,3,6}, {1,4,7}, {2,5,8},
        {0,4,8}, {2,4,6}
    };

    for (auto [a, b, c]: checks) {
        if (board[a] != Mark::Empty && 
            board[a] == board[b] &&
            board[a] == board[c]
        ) {
            winner = board[a];
            status = Status::Won;
            return;
        }
    }

    // Check Draw
    bool isdraw = true;
    for (auto i: board) {
        if (i == Mark::Empty) {
            isdraw = false;
            break;
        }
    }
    if (isdraw) {
        status = Status::Draw;
    }
}
