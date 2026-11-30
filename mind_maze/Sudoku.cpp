#include <algorithm>
#include <iostream>
#include <memory>
#include <numeric>
#include <random>
#include <sstream>
#include <string>
#include <vector>

template <typename T>
class Grid {
    T data_[9][9];
public:
    Grid() { fill(T()); }
    void fill(T value) {
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c) data_[r][c] = value;
    }
    T get(int r, int c) const { return data_[r][c]; }
    void set(int r, int c, T value) { data_[r][c] = value; }
};


class Board {
    Grid<int>  cells_;   
    Grid<bool> fixed_;   
public:
    int  get(int r, int c) const { return cells_.get(r, c); }
    void set(int r, int c, int v) { cells_.set(r, c, v); }
    bool isFixed(int r, int c) const { return fixed_.get(r, c); }

    void lockClues() {                      
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c) fixed_.set(r, c, cells_.get(r, c) != 0);
    }

    bool canPlace(int r, int c, int v) const {
        for (int i = 0; i < 9; ++i) {
            if (i != c && cells_.get(r, i) == v) return false;   
            if (i != r && cells_.get(i, c) == v) return false;   // same column
        }
        int br = r / 3 * 3, bc = c / 3 * 3;                      // same 3x3 box
        for (int i = br; i < br + 3; ++i)
            for (int j = bc; j < bc + 3; ++j)
                if ((i != r || j != c) && cells_.get(i, j) == v) return false;
        return true;
    }

    bool findEmpty(int &r, int &c) const {
        for (r = 0; r < 9; ++r)
            for (c = 0; c < 9; ++c)
                if (cells_.get(r, c) == 0) return true;
        return false;
    }
    bool isFull() const { int r, c; return !findEmpty(r, c); }

    void print() const {
        std::cout << "\n    1 2 3   4 5 6   7 8 9\n";
        for (int r = 0; r < 9; ++r) {
            if (r % 3 == 0) std::cout << "  +-------+-------+-------+\n";
            std::cout << r + 1 << " |";
            for (int c = 0; c < 9; ++c) {
                std::cout << ' ';
                if (cells_.get(r, c) == 0) std::cout << '.';
                else std::cout << cells_.get(r, c);
                if (c % 3 == 2) std::cout << " |";
            }
            std::cout << '\n';
        }
        std::cout << "  +-------+-------+-------+\n";
    }
};


class Solver {
public:
    static bool solve(Board &b) {
        int r, c;
        if (!b.findEmpty(r, c)) return true;          // nothing empty = solved
        for (int v = 1; v <= 9; ++v) {
            if (b.canPlace(r, c, v)) {
                b.set(r, c, v);
                if (solve(b)) return true;
                b.set(r, c, 0);                       // undo and try the next number
            }
        }
        return false;
    }
};

class Level {
public:
    virtual ~Level() = default;
    virtual std::string name() const = 0;   
    virtual int holes() const = 0;          
};
class EasyLevel : public Level {
public:
    std::string name() const override { return "Easy"; }
    int holes() const override { return 30; }
};
class MediumLevel : public Level {
public:
    std::string name() const override { return "Medium"; }
    int holes() const override { return 40; }
};
class HardLevel : public Level {
public:
    std::string name() const override { return "Hard"; }
    int holes() const override { return 50; }
};

class Generator {
    std::mt19937 rng_{std::random_device{}()};

    bool fillRandom(Board &b) {                       // random full valid grid
        int r, c;
        if (!b.findEmpty(r, c)) return true;
        std::vector<int> digits(9);
        std::iota(digits.begin(), digits.end(), 1);
        std::shuffle(digits.begin(), digits.end(), rng_);
        for (int v : digits) {
            if (b.canPlace(r, c, v)) {
                b.set(r, c, v);
                if (fillRandom(b)) return true;
                b.set(r, c, 0);
            }
        }
        return false;
    }
public:
    Board create(int holes) {
        Board b;
        fillRandom(b);
        std::vector<int> cells(81);
        std::iota(cells.begin(), cells.end(), 0);
        std::shuffle(cells.begin(), cells.end(), rng_);
        for (int i = 0; i < holes; ++i) b.set(cells[i] / 9, cells[i] % 9, 0);
        b.lockClues();
        return b;
    }
};

class SudokuGame {
    Board board_;
    std::unique_ptr<Level> level_;
    Generator generator_;

    void chooseLevel() {
        std::cout << "Level: 1) Easy  2) Medium  3) Hard : ";
        std::string line;
        std::getline(std::cin, line);
        if (line == "1")      level_ = std::make_unique<EasyLevel>();
        else if (line == "3") level_ = std::make_unique<HardLevel>();
        else                  level_ = std::make_unique<MediumLevel>();
        board_ = generator_.create(level_->holes()); 
        std::cout << "Starting a " << level_->name() << " game.\n";
    }

    void help() const {
        std::cout << "Commands:\n"
                  << "  <row> <col> <value>   place a number (0 clears a cell)\n"
                  << "  h                     hint\n"
                  << "  n                     new game\n"
                  << "  q                     quit\n";
    }

    void place(int r, int c, int v) {
        if (r < 0 || r > 8 || c < 0 || c > 8 || v < 0 || v > 9)
            { std::cout << "Row/col must be 1-9 and value 0-9.\n"; return; }
        if (board_.isFixed(r, c))
            { std::cout << "That cell is part of the puzzle.\n"; return; }
        if (v != 0 && !board_.canPlace(r, c, v))
            { std::cout << "Invalid move: conflicts with row, column or box.\n"; return; }
        board_.set(r, c, v);
    }

    void hint() {
        Board copy = board_;               
        if (!Solver::solve(copy)) {
            std::cout << "No solution from here. Clear some of your numbers.\n";
            return;
        }
        int r, c;
        board_.findEmpty(r, c);
        board_.set(r, c, copy.get(r, c));
        std::cout << "Hint: row " << r + 1 << ", col " << c + 1
                  << " = " << board_.get(r, c) << "\n";
    }

public:
    void run() {
        std::cout << "=== Sudoku ===\n";
        chooseLevel();
        help();
        std::string line;
        while (true) {
            board_.print();
            if (board_.isFull()) { std::cout << "Congratulations! You solved it!\n"; return; }
            std::cout << "> ";
            if (!std::getline(std::cin, line)) return;
            std::istringstream in(line);
            std::string first;
            if (!(in >> first)) continue;
            if (first == "q") return;
            if (first == "n") { chooseLevel(); continue; }
            if (first == "h") { hint(); continue; }
            int r, c, v;
            try { r = std::stoi(first); } catch (...) { std::cout << "Unknown command.\n"; continue; }
            if (!(in >> c >> v)) { std::cout << "Usage: <row> <col> <value>\n"; continue; }
            place(r - 1, c - 1, v);
        }
    }
};

int main() {
    SudokuGame game;
    game.run();
    return 0;
}