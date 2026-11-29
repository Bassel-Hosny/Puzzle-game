#include <algorithm>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>
#include <string>
#include <vector>

class Sudoku {
public:
    explicit Sudoku(int holes = 40) : holes_(holes), rng_(std::random_device{}()) {
        newGame();
    }

    void run() {
        std::cout << "=== Sudoku ===\n";
        printHelp();
        std::string line;
        while (true) {
            print();
            if (isComplete()) {
                std::cout << "Congratulations! You solved it!\n";
                return;
            }
            std::cout << "> ";
            if (!std::getline(std::cin, line)) return;
            if (!handleCommand(line)) return;
        }
    }

private:
    static const int N = 9;
    int board_[N][N];
    int solution_[N][N];
    bool fixed_[N][N];
    int holes_;
    std::mt19937 rng_;

    // ---------- game setup ----------
    void newGame() {
        clear(board_);
        fill();                       // build a full random valid grid
        copy(solution_, board_);
        removeCells();                // dig holes while keeping a unique solution
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c) fixed_[r][c] = board_[r][c] != 0;
    }

    static void clear(int g[N][N]) {
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c) g[r][c] = 0;
    }

    static void copy(int dst[N][N], const int src[N][N]) {
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c) dst[r][c] = src[r][c];
    }

    // ---------- rules ----------
    // Is placing v at (r,c) legal? (ignores the cell itself)
    bool isValid(const int g[N][N], int r, int c, int v) const {
        for (int i = 0; i < N; ++i) {
            if (i != c && g[r][i] == v) return false;
            if (i != r && g[i][c] == v) return false;
        }
        int br = r / 3 * 3, bc = c / 3 * 3;
        for (int i = br; i < br + 3; ++i)
            for (int j = bc; j < bc + 3; ++j)
                if ((i != r || j != c) && g[i][j] == v) return false;
        return true;
    }

    bool findEmpty(const int g[N][N], int &r, int &c) const {
        for (r = 0; r < N; ++r)
            for (c = 0; c < N; ++c)
                if (g[r][c] == 0) return true;
        return false;
    }

    // ---------- generation / solving ----------
    // Randomized backtracking: fills board_ completely.
    bool fill() {
        int r, c;
        if (!findEmpty(board_, r, c)) return true;
        int digits[N];
        std::iota(digits, digits + N, 1);
        std::shuffle(digits, digits + N, rng_);
        for (int v : digits) {
            if (isValid(board_, r, c, v)) {
                board_[r][c] = v;
                if (fill()) return true;
                board_[r][c] = 0;
            }
        }
        return false;
    }

    // Counts solutions of g, stopping at `limit`.
    int countSolutions(int g[N][N], int limit) const {
        int r, c;
        if (!findEmpty(g, r, c)) return 1;
        int count = 0;
        for (int v = 1; v <= N && count < limit; ++v) {
            if (isValid(g, r, c, v)) {
                g[r][c] = v;
                count += countSolutions(g, limit - count);
                g[r][c] = 0;
            }
        }
        return count;
    }

    void removeCells() {
        std::vector<int> cells(N * N);
        std::iota(cells.begin(), cells.end(), 0);
        std::shuffle(cells.begin(), cells.end(), rng_);
        int removed = 0;
        for (int idx : cells) {
            if (removed >= holes_) break;
            int r = idx / N, c = idx % N;
            int saved = board_[r][c];
            board_[r][c] = 0;
            int tmp[N][N];
            copy(tmp, board_);
            if (countSolutions(tmp, 2) != 1) board_[r][c] = saved;  // keep unique
            else ++removed;
        }
    }

    // ---------- UI ----------
    void print() const {
        std::cout << "\n    1 2 3   4 5 6   7 8 9\n";
        for (int r = 0; r < N; ++r) {
            if (r % 3 == 0) std::cout << "  +-------+-------+-------+\n";
            std::cout << r + 1 << " |";
            for (int c = 0; c < N; ++c) {
                std::cout << ' ';
                if (board_[r][c] == 0) std::cout << '.';
                else std::cout << board_[r][c];
                if (c % 3 == 2) std::cout << " |";
            }
            std::cout << '\n';
        }
        std::cout << "  +-------+-------+-------+\n";
    }

    static void printHelp() {
        std::cout << "Commands:\n"
                  << "  <row> <col> <value>   place a number (value 0 clears the cell)\n"
                  << "  h                     hint (fills one correct cell)\n"
                  << "  s                     show the solution and quit\n"
                  << "  n                     new game\n"
                  << "  ?                     show this help\n"
                  << "  q                     quit\n";
    }

    bool isComplete() const {
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c)
                if (board_[r][c] != solution_[r][c]) return false;
        return true;
    }

    // returns false when the game should end
    bool handleCommand(const std::string &line) {
        std::istringstream in(line);
        std::string first;
        if (!(in >> first)) return true;

        if (first == "q") return false;
        if (first == "?") { printHelp(); return true; }
        if (first == "n") { newGame(); return true; }
        if (first == "s") {
            copy(board_, solution_);
            print();
            return false;
        }
        if (first == "h") { hint(); return true; }

        int r, c, v;
        try {
            r = std::stoi(first);
        } catch (...) {
            std::cout << "Invalid command. Type ? for help.\n";
            return true;
        }
        if (!(in >> c >> v)) {
            std::cout << "Usage: <row> <col> <value>\n";
            return true;
        }
        place(r - 1, c - 1, v);
        return true;
    }

    void place(int r, int c, int v) {
        if (r < 0 || r >= N || c < 0 || c >= N || v < 0 || v > N) {
            std::cout << "Row/col must be 1-9 and value 0-9.\n";
            return;
        }
        if (fixed_[r][c]) {
            std::cout << "That cell is part of the puzzle and can't be changed.\n";
            return;
        }
        if (v != 0 && !isValid(board_, r, c, v)) {
            std::cout << "Invalid move: " << v << " conflicts with its row, column or box.\n";
            return;
        }
        board_[r][c] = v;
    }

    void hint() {
        std::vector<int> empty;
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c)
                if (board_[r][c] != solution_[r][c]) empty.push_back(r * N + c);
        if (empty.empty()) return;
        int idx = empty[rng_() % empty.size()];
        int r = idx / N, c = idx % N;
        board_[r][c] = solution_[r][c];
        std::cout << "Hint: cell (" << r + 1 << ", " << c + 1 << ") = " << board_[r][c] << "\n";
    }
};

int main() {
    Sudoku game(40);   // number of empty cells (more = harder)
    game.run();
    return 0;
}