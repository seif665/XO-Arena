
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <string>
#include <vector>
#include <algorithm>
#include <random>
#include <ctime>

using namespace std;

// ========================= COLORS =========================
const COLORREF BG       = RGB(15, 23, 42);
const COLORREF PANEL    = RGB(30, 41, 59);
const COLORREF CELL     = RGB(37, 50, 72);
const COLORREF CELL_HOT = RGB(48, 67, 91);
const COLORREF CYAN     = RGB(45, 212, 191);
const COLORREF ORANGE   = RGB(251, 146, 60);
const COLORREF WHITE    = RGB(241, 245, 249);
const COLORREF MUTED    = RGB(148, 163, 184);

// ========================= BOARD =========================
class Board {
    char cells[9];

public:
    Board() { reset(); }

    void reset() {
        fill(cells, cells + 9, ' ');
    }

    bool isValid(int i) const {
        return i >= 0 && i < 9 && cells[i] == ' ';
    }

    bool place(int i, char s) {
        if (!isValid(i)) return false;
        cells[i] = s;
        return true;
    }

    char at(int i) const {
        return cells[i];
    }

    vector<int> available() const {
        vector<int> v;
        for (int i = 0; i < 9; ++i)
            if (cells[i] == ' ') v.push_back(i);
        return v;
    }

    bool full() const {
        return available().empty();
    }

    char winner() const {
        const int lines[8][3] = {
            {0,1,2},{3,4,5},{6,7,8},
            {0,3,6},{1,4,7},{2,5,8},
            {0,4,8},{2,4,6}
        };

        for (const auto& line : lines) {
            char s = cells[line[0]];
            if (s != ' ' &&
                s == cells[line[1]] &&
                s == cells[line[2]])
                return s;
        }

        return ' ';
    }
};

// ========================= PLAYERS =========================
class Player {
protected:
    char symbol;

public:
    explicit Player(char s) : symbol(s) {}
    virtual ~Player() = default;

    char getSymbol() const {
        return symbol;
    }

    virtual bool isComputer() const = 0;
};

class HumanPlayer : public Player {
public:
    explicit HumanPlayer(char s) : Player(s) {}

    bool isComputer() const override {
        return false;
    }
};

class ComputerPlayer : public Player {
    int level;

    static char opposite(char s) {
        return s == 'X' ? 'O' : 'X';
    }

    int minimax(Board b, char turn, int depth) const {
        char w = b.winner();

        if (w == symbol) return 10 - depth;
        if (w == opposite(symbol)) return depth - 10;
        if (b.full()) return 0;

        bool maximizing = (turn == symbol);
        int best = maximizing ? -10000 : 10000;

        for (int move : b.available()) {
            Board next = b;
            next.place(move, turn);

            int score = minimax(
                next,
                opposite(turn),
                depth + 1
            );

            best = maximizing
                ? max(best, score)
                : min(best, score);
        }

        return best;
    }

    bool findImmediate(Board& b, char who, int& result) const {
        for (int move : b.available()) {
            Board test = b;
            test.place(move, who);

            if (test.winner() == who) {
                result = move;
                return true;
            }
        }

        return false;
    }

public:
    ComputerPlayer(char s, int l) : Player(s), level(l) {}

    void setLevel(int l) {
        level = l;
    }

    bool isComputer() const override {
        return true;
    }

    int chooseMove(const Board& board) const {
        vector<int> moves = board.available();

        if (moves.empty()) return -1;

        static mt19937 rng(static_cast<unsigned>(time(nullptr)));

        // EASY
        if (level == 0) {
            uniform_int_distribution<int> d(
                0, static_cast<int>(moves.size()) - 1
            );

            return moves[d(rng)];
        }

        Board copy = board;
        int move = -1;

        // Try to win
        if (findImmediate(copy, symbol, move))
            return move;

        // MEDIUM
        if (level == 1) {
            // Block opponent
            if (findImmediate(copy, opposite(symbol), move))
                return move;

            uniform_int_distribution<int> d(
                0, static_cast<int>(moves.size()) - 1
            );

            return moves[d(rng)];
        }

        // HARD - MINIMAX
        int bestScore = -10000;
        int bestMove = moves.front();

        for (int candidate : moves) {
            Board next = board;
            next.place(candidate, symbol);

            int score = minimax(next, opposite(symbol), 1);

            if (score > bestScore) {
                bestScore = score;
                bestMove = candidate;
            }
        }

        return bestMove;
    }
};

// ========================= GAME =========================
class Game {
    Board board;

    HumanPlayer playerX, playerO;
    ComputerPlayer computer;

    bool computerMode = true;
    bool finished = false;

    char turn = 'X';
    int difficulty = 2;

    int scoreX = 0;
    int scoreO = 0;
    int draws = 0;

    wstring status = L"PLAYER X'S TURN";

    void checkResult() {
        char w = board.winner();

        if (w == 'X') {
            ++scoreX;
            finished = true;
            status = L"PLAYER X WINS!";
        }
        else if (w == 'O') {
            ++scoreO;
            finished = true;

            status = computerMode
                ? L"COMPUTER WINS!"
                : L"PLAYER O WINS!";
        }
        else if (board.full()) {
            ++draws;
            finished = true;
            status = L"IT'S A DRAW!";
        }
    }

    void switchTurn() {
        turn = (turn == 'X') ? 'O' : 'X';

        if (!finished) {
            status = (computerMode && turn == 'O')
                ? L"COMPUTER'S TURN"
                : (turn == 'X'
                    ? L"PLAYER X'S TURN"
                    : L"PLAYER O'S TURN");
        }
    }

public:
    Game()
        : playerX('X'),
          playerO('O'),
          computer('O', 2) {}

    const Board& getBoard() const {
        return board;
    }

    bool isComputerMode() const {
        return computerMode;
    }

    bool isFinished() const {
        return finished;
    }

    char currentTurn() const {
        return turn;
    }

    int getDifficulty() const {
        return difficulty;
    }

    int getScoreX() const {
        return scoreX;
    }

    int getScoreO() const {
        return scoreO;
    }

    int getDraws() const {
        return draws;
    }

    const wstring& getStatus() const {
        return status;
    }

    void setMode(bool useComputer) {
        computerMode = useComputer;
        newRound();
    }

    void setDifficulty(int d) {
        difficulty = d;
        computer.setLevel(d);
        newRound();
    }

    void newRound() {
        board.reset();
        turn = 'X';
        finished = false;
        status = L"PLAYER X'S TURN";
    }

    void resetScore() {
        scoreX = scoreO = draws = 0;
        newRound();
    }

    bool humanMove(int index) {
        if (finished || !board.place(index, turn))
            return false;

        checkResult();

        if (!finished)
            switchTurn();

        return true;
    }

    void computerMove() {
        if (!computerMode || finished || turn != 'O')
            return;

        status = L"COMPUTER IS THINKING...";

        int move = computer.chooseMove(board);

        if (move >= 0) {
            board.place(move, 'O');
            checkResult();

            if (!finished)
                switchTurn();
        }
    }
};

// ========================= WINDOW / LAYOUT =========================
static Game game;
static HWND mainWindow = nullptr;

static HFONT fontTitle = nullptr;
static HFONT fontNormal = nullptr;
static HFONT fontSmall = nullptr;
static HFONT fontMark = nullptr;

static int hoverCell = -1;

// Client area: 800 x 850
const int BOARD_X = 238;
const int BOARD_Y = 280;
const int CELL_SIZE = 100;
const int CELL_GAP = 12;

// ========================= DRAWING =========================
void fillRect(HDC dc, RECT r, COLORREF color) {
    HBRUSH b = CreateSolidBrush(color);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

void roundRect(HDC dc, RECT r, COLORREF color, int radius = 14) {
    HBRUSH b = CreateSolidBrush(color);
    HPEN p = CreatePen(PS_SOLID, 1, color);

    HGDIOBJ oldB = SelectObject(dc, b);
    HGDIOBJ oldP = SelectObject(dc, p);

    RoundRect(
        dc,
        r.left, r.top,
        r.right, r.bottom,
        radius, radius
    );

    SelectObject(dc, oldB);
    SelectObject(dc, oldP);

    DeleteObject(b);
    DeleteObject(p);
}

void drawText(
    HDC dc,
    RECT r,
    const wstring& value,
    COLORREF color,
    HFONT font,
    UINT flags = DT_CENTER | DT_VCENTER | DT_SINGLELINE
) {
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);

    HGDIOBJ old = SelectObject(dc, font);

    DrawTextW(
        dc,
        value.c_str(),
        -1,
        &r,
        flags
    );

    SelectObject(dc, old);
}

void textAt(
    HDC dc,
    int x, int y, int w, int h,
    const wstring& s,
    COLORREF color,
    HFONT font
) {
    RECT r{ x, y, x + w, y + h };
    drawText(dc, r, s, color, font);
}

void button(
    HDC dc,
    RECT r,
    const wchar_t* caption,
    bool active
) {
    roundRect(
        dc,
        r,
        active ? RGB(20, 119, 111) : PANEL,
        12
    );

    drawText(
        dc,
        r,
        caption,
        active ? WHITE : MUTED,
        fontNormal
    );
}

void drawMark(HDC dc, int index, char mark) {
    if (mark == ' ')
        return;

    int row = index / 3;
    int col = index % 3;

    int x = BOARD_X + col * (CELL_SIZE + CELL_GAP);
    int y = BOARD_Y + row * (CELL_SIZE + CELL_GAP);

    RECT r{
        x, y,
        x + CELL_SIZE,
        y + CELL_SIZE
    };

    drawText(
        dc,
        r,
        wstring(1, static_cast<wchar_t>(mark)),
        mark == 'X' ? CYAN : ORANGE,
        fontMark
    );
}

// ========================= MAIN UI =========================
void paint(HDC dc) {
    RECT client{};
    GetClientRect(mainWindow, &client);
    fillRect(dc, client, BG);

    // HEADER
    textAt(
        dc, 0, 22, 800, 48,
        L"XO ARENA",
        WHITE, fontTitle
    );

    textAt(
        dc, 0, 69, 800, 24,
        L"THE CLASSIC GAME. A NEW CHALLENGE.",
        MUTED, fontSmall
    );

    // GAME MODE
    textAt(
        dc, 65, 119, 322, 25,
        L"GAME MODE",
        MUTED, fontSmall
    );

    textAt(
        dc, 420, 119, 320, 25,
        L"AI DIFFICULTY",
        MUTED, fontSmall
    );

    button(
        dc, {65, 151, 285, 198},
        L"2 PLAYERS",
        !game.isComputerMode()
    );

    button(
        dc, {297, 151, 452, 198},
        L"VS COMPUTER",
        game.isComputerMode()
    );

    button(
        dc, {475, 151, 560, 198},
        L"EASY",
        game.getDifficulty() == 0
    );

    button(
        dc, {570, 151, 655, 198},
        L"MEDIUM",
        game.getDifficulty() == 1
    );

    button(
        dc, {665, 151, 750, 198},
        L"HARD",
        game.getDifficulty() == 2
    );

    // STATUS STRIP - SEPARATE FROM BOARD
    roundRect(
        dc,
        {130, 211, 670, 258},
        PANEL,
        13
    );

    drawText(
        dc,
        {145, 211, 655, 258},
        game.getStatus(),
        WHITE,
        fontNormal
    );

    // GAME BOARD
    for (int i = 0; i < 9; ++i) {
        int row = i / 3;
        int col = i % 3;

        int x = BOARD_X + col * (CELL_SIZE + CELL_GAP);
        int y = BOARD_Y + row * (CELL_SIZE + CELL_GAP);

        RECT r{
            x, y,
            x + CELL_SIZE,
            y + CELL_SIZE
        };

        bool hot =
            hoverCell == i &&
            !game.isFinished() &&
            game.getBoard().at(i) == ' ';

        roundRect(
            dc,
            r,
            hot ? CELL_HOT : CELL,
            15
        );

        drawMark(dc, i, game.getBoard().at(i));

        if (hot && game.getBoard().at(i) == ' ') {
            drawText(
                dc, r, L"·",
                RGB(91, 123, 148),
                fontMark
            );
        }
    }

    // SCORE CARDS
    const int scoreY = 635;
    const int scoreH = 88;
    const int cardW = 205;

    const int cardX[3] = {
        65, 297, 529
    };

    for (int i = 0; i < 3; ++i) {
        roundRect(
            dc,
            {
                cardX[i],
                scoreY,
                cardX[i] + cardW,
                scoreY + scoreH
            },
            PANEL,
            14
        );
    }

    textAt(
        dc, 65, 644, cardW, 22,
        L"PLAYER X",
        CYAN, fontSmall
    );

    textAt(
        dc, 65, 665, cardW, 45,
        to_wstring(game.getScoreX()),
        WHITE, fontTitle
    );

    textAt(
        dc, 297, 644, cardW, 22,
        game.isComputerMode() ? L"COMPUTER" : L"PLAYER O",
        ORANGE, fontSmall
    );

    textAt(
        dc, 297, 665, cardW, 45,
        to_wstring(game.getScoreO()),
        WHITE, fontTitle
    );

    textAt(
        dc, 529, 644, cardW, 22,
        L"DRAWS",
        MUTED, fontSmall
    );

    textAt(
        dc, 529, 665, cardW, 45,
        to_wstring(game.getDraws()),
        WHITE, fontTitle
    );

    // ACTION BUTTONS
    button(
        dc, {180, 750, 380, 802},
        L"NEW ROUND",
        true
    );

    button(
        dc, {420, 750, 620, 802},
        L"RESET SCORE",
        false
    );

    // FOOTER
    textAt(
        dc, 0, 816, 800, 18,
        L"OBJECT ORIENTED PROGRAMMING PROJECT",
        MUTED, fontSmall
    );
}

// ========================= MOUSE HIT TEST =========================
int cellFromPoint(int x, int y) {
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            int left =
                BOARD_X + col * (CELL_SIZE + CELL_GAP);

            int top =
                BOARD_Y + row * (CELL_SIZE + CELL_GAP);

            if (
                x >= left &&
                x < left + CELL_SIZE &&
                y >= top &&
                y < top + CELL_SIZE
            ) {
                return row * 3 + col;
            }
        }
    }

    return -1;
}

// ========================= WINDOW PROCEDURE =========================
LRESULT CALLBACK WndProc(
    HWND hwnd,
    UINT msg,
    WPARAM wp,
    LPARAM lp
) {
    switch (msg) {

    case WM_CREATE:
        mainWindow = hwnd;

        fontTitle = CreateFontW(
            31, 0, 0, 0, FW_BOLD,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY,
            DEFAULT_PITCH,
            L"Segoe UI"
        );

        fontNormal = CreateFontW(
            15, 0, 0, 0, FW_SEMIBOLD,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY,
            DEFAULT_PITCH,
            L"Segoe UI"
        );

        fontSmall = CreateFontW(
            11, 0, 0, 0, FW_SEMIBOLD,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY,
            DEFAULT_PITCH,
            L"Segoe UI"
        );

        fontMark = CreateFontW(
            66, 0, 0, 0, FW_BOLD,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY,
            DEFAULT_PITCH,
            L"Segoe UI"
        );

        return 0;

    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lp);
        int y = GET_Y_LPARAM(lp);

        int next = cellFromPoint(x, y);

        if (next != hoverCell) {
            hoverCell = next;
            InvalidateRect(hwnd, nullptr, FALSE);
        }

        TRACKMOUSEEVENT tme{
            sizeof(tme),
            TME_LEAVE,
            hwnd,
            0
        };

        TrackMouseEvent(&tme);
        return 0;
    }

    case WM_MOUSELEAVE:
        hoverCell = -1;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_LBUTTONDOWN: {
        int x = GET_X_LPARAM(lp);
        int y = GET_Y_LPARAM(lp);

        // GAME MODE AND DIFFICULTY
        if (y >= 151 && y <= 198) {
            if (x >= 65 && x <= 285)
                game.setMode(false);

            else if (x >= 297 && x <= 452)
                game.setMode(true);

            else if (x >= 475 && x <= 560)
                game.setDifficulty(0);

            else if (x >= 570 && x <= 655)
                game.setDifficulty(1);

            else if (x >= 665 && x <= 750)
                game.setDifficulty(2);
        }

        // NEW ROUND
        else if (
            x >= 180 && x <= 380 &&
            y >= 750 && y <= 802
        ) {
            game.newRound();
        }

        // RESET SCORE
        else if (
            x >= 420 && x <= 620 &&
            y >= 750 && y <= 802
        ) {
            game.resetScore();
        }

        // BOARD CLICK
        else {
            int cell = cellFromPoint(x, y);

            if (cell != -1 && !game.isFinished()) {
                if (
                    !game.isComputerMode() ||
                    game.currentTurn() == 'X'
                ) {
                    if (
                        game.humanMove(cell) &&
                        game.isComputerMode() &&
                        !game.isFinished()
                    ) {
                        game.computerMove();
                    }
                }
            }
        }

        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);

        paint(dc);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_DESTROY:
        if (fontTitle) DeleteObject(fontTitle);
        if (fontNormal) DeleteObject(fontNormal);
        if (fontSmall) DeleteObject(fontSmall);
        if (fontMark) DeleteObject(fontMark);

        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ========================= MAIN =========================
int WINAPI WinMain(
    HINSTANCE instance,
    HINSTANCE,
    LPSTR,
    int show
) {
    const wchar_t CLASS_NAME[] =
        L"XO_ARENA_FIXED_WINDOW";

    WNDCLASSW wc{};

    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_HAND);
    wc.hbrBackground = nullptr;
    wc.style = CS_HREDRAW | CS_VREDRAW;

    if (!RegisterClassW(&wc))
        return 1;

    RECT r{ 0, 0, 800, 850 };

    DWORD style =
        WS_OVERLAPPED |
        WS_CAPTION |
        WS_SYSMENU |
        WS_MINIMIZEBOX;

    AdjustWindowRect(&r, style, FALSE);

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"XO ARENA - OOP Project",
        style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        r.right - r.left,
        r.bottom - r.top,
        nullptr,
        nullptr,
        instance,
        nullptr
    );

    if (!hwnd)
        return 1;

    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG message{};

    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return static_cast<int>(message.wParam);
}
