


// jamreversCode黑白棋 - v0.3.6
// 吹吹水電腦研究所 - 老詹作品
// 更新內容：一鍵開啟網頁選單、完整提示、Undo/Redo 系統

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <vector>
#include <algorithm>
#include <limits>
#include <cwchar>
#include <cstdio>
#include <shellapi.h> // 跳轉網頁必備

// --- 選單 ID ---
#define IDM_FILE_NEW_EASY   1001
#define IDM_FILE_NEW_MID    1002
#define IDM_FILE_NEW_HARD   1003
#define IDM_FILE_PVP        1004
#define IDM_FILE_UNDO       1005
#define IDM_FILE_REDO       1006
#define IDM_FILE_EXIT       1007
#define IDM_HELP_HOWTOPLAY  1008
#define IDM_HELP_DEVELOPER  1009
#define IDM_HELP_YOUTUBE    1010 // 新增：網頁連結
#define IDM_HELP_FB_MIO     1011
#define IDM_HELP_FB_GROUP   1012

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib") // 跳轉網頁必備

const int BOARD_SIZE = 8;
const int CELL_SIZE = 60;
const int INFO_PANEL_HEIGHT = 50;
const int WINDOW_WIDTH = BOARD_SIZE * CELL_SIZE + 16;
const int WINDOW_HEIGHT = BOARD_SIZE * CELL_SIZE + INFO_PANEL_HEIGHT + 59;

enum Piece { EMPTY = 0, BLACK = 1, WHITE = 2 };
const int DIRS[8][2] = { {-1,-1},{-1,0},{-1,1},{0,-1},{0,1},{1,-1},{1,0},{1,1} };
const int WEIGHTS[8][8] = {
    { 100,-20, 10,  5,  5, 10,-20,100 }, { -20,-50, -2, -2, -2, -2,-50,-20 },
    {  10, -2,  2,  1,  1,  2, -2, 10 }, {   5, -2,  1,  1,  1,  1, -2,  5 },
    {   5, -2,  1,  1,  1,  1, -2,  5 }, {  10, -2,  2,  1,  1,  2, -2, 10 },
    { -20,-50, -2, -2, -2, -2,-50,-20 }, { 100,-20, 10,  5,  5, 10,-20,100 }
};

struct Move { int r, c; };

class ReversiBoard {
public:
    Piece grid[BOARD_SIZE][BOARD_SIZE];
    Piece currentTurn;
    bool isPVP = false;
    int aiDepth = 3;
    std::vector<std::vector<Piece>> history, redoHistory;

    ReversiBoard() { Reset(); }

    void Reset() {
        for (int r = 0; r < BOARD_SIZE; ++r)
            for (int c = 0; c < BOARD_SIZE; ++c) grid[r][c] = EMPTY;
        grid[3][3] = WHITE; grid[3][4] = BLACK;
        grid[4][3] = BLACK; grid[4][4] = WHITE;
        currentTurn = BLACK; history.clear(); redoHistory.clear();
    }

    void SaveHistory() {
        std::vector<Piece> flat;
        for (int r = 0; r < BOARD_SIZE; ++r)
            for (int c = 0; c < BOARD_SIZE; ++c) flat.push_back(grid[r][c]);
        history.push_back(flat);
        redoHistory.clear();
    }

    bool Undo() {
        if (history.empty()) return false;
        std::vector<Piece> cur; for (int i = 0; i < 64; ++i) cur.push_back(grid[i / 8][i % 8]);
        redoHistory.push_back(cur);
        std::vector<Piece> last = history.back(); history.pop_back();
        for (int i = 0; i < 64; ++i) grid[i / 8][i % 8] = last[i];
        currentTurn = (currentTurn == BLACK) ? WHITE : BLACK;
        return true;
    }

    bool Redo() {
        if (redoHistory.empty()) return false;
        std::vector<Piece> cur; for (int i = 0; i < 64; ++i) cur.push_back(grid[i / 8][i % 8]);
        history.push_back(cur);
        std::vector<Piece> next = redoHistory.back(); redoHistory.pop_back();
        for (int i = 0; i < 64; ++i) grid[i / 8][i % 8] = next[i];
        currentTurn = (currentTurn == BLACK) ? WHITE : BLACK;
        return true;
    }

    bool IsValidCoord(int r, int c) const { return r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE; }

    bool IsValidMove(int r, int c, Piece p) const {
        if (grid[r][c] != EMPTY) return false;
        for (int i = 0; i < 8; ++i) {
            int nr = r + DIRS[i][0], nc = c + DIRS[i][1], count = 0;
            Piece opponent = (p == BLACK) ? WHITE : BLACK;
            while (IsValidCoord(nr, nc) && grid[nr][nc] == opponent) { nr += DIRS[i][0]; nc += DIRS[i][1]; count++; }
            if (count > 0 && IsValidCoord(nr, nc) && grid[nr][nc] == p) return true;
        }
        return false;
    }

    std::vector<Move> GetValidMoves(Piece p) const {
        std::vector<Move> m;
        for (int r = 0; r < BOARD_SIZE; ++r)
            for (int c = 0; c < BOARD_SIZE; ++c) if (IsValidMove(r, c, p)) m.push_back({ r, c });
        return m;
    }

    void MakeMove(int r, int c, Piece p) {
        grid[r][c] = p;
        Piece opponent = (p == BLACK) ? WHITE : BLACK;
        for (int i = 0; i < 8; ++i) {
            int dr = DIRS[i][0], dc = DIRS[i][1];
            int nr = r + dr, nc = c + dc, count = 0;
            while (IsValidCoord(nr, nc) && grid[nr][nc] == opponent) { nr += dr; nc += dc; count++; }
            if (count > 0 && IsValidCoord(nr, nc) && grid[nr][nc] == p) {
                int tr = r + dr, tc = c + dc;
                while (grid[tr][tc] == opponent) { grid[tr][tc] = p; tr += dr; tc += dc; }
            }
        }
    }

    void CountPieces(int& b, int& w) const {
        b = 0; w = 0;
        for (int r = 0; r < BOARD_SIZE; ++r)
            for (int c = 0; c < BOARD_SIZE; ++c) { if (grid[r][c] == BLACK) b++; else if (grid[r][c] == WHITE) w++; }
    }

    int Evaluate(Piece ai) const {
        int s = 0; Piece h = (ai == BLACK) ? WHITE : BLACK;
        for (int r = 0; r < BOARD_SIZE; ++r)
            for (int c = 0; c < BOARD_SIZE; ++c) { if (grid[r][c] == ai) s += WEIGHTS[r][c]; else if (grid[r][c] == h) s -= WEIGHTS[r][c]; }
        return s;
    }

    void AddMenus(HWND hwnd) {
        HMENU hMenu = CreateMenu(), hFile = CreatePopupMenu(), hDiff = CreatePopupMenu(), hHelp = CreatePopupMenu(), hLink = CreatePopupMenu();
        AppendMenuW(hDiff, MF_STRING, IDM_FILE_NEW_EASY, L"初級 (Ctrl+1)");
        AppendMenuW(hDiff, MF_STRING, IDM_FILE_NEW_MID, L"中級 (Ctrl+2)");
        AppendMenuW(hDiff, MF_STRING, IDM_FILE_NEW_HARD, L"高級 (Ctrl+3)");
        AppendMenuW(hFile, MF_POPUP, (UINT_PTR)hDiff, L"人機對戰");
        AppendMenuW(hFile, MF_STRING, IDM_FILE_PVP, L"人人對戰 (Ctrl+4)");
        AppendMenuW(hFile, MF_STRING, IDM_FILE_UNDO, L"悔棋 (Ctrl+Z)");
        AppendMenuW(hFile, MF_STRING, IDM_FILE_REDO, L"重行 (Ctrl+X)");
        AppendMenuW(hFile, MF_SEPARATOR, 0, NULL);
        AppendMenuW(hFile, MF_STRING, IDM_FILE_EXIT, L"結束 (Alt+F4)");

        // 官方連結子選單
        AppendMenuW(hLink, MF_STRING, IDM_HELP_YOUTUBE, L"我的 YouTube 頻道");
        AppendMenuW(hLink, MF_STRING, IDM_HELP_FB_MIO, L"澪（Mio）專員 FB");
        AppendMenuW(hLink, MF_STRING, IDM_HELP_FB_GROUP, L"研究所 FB 群組");

        AppendMenuW(hHelp, MF_STRING, IDM_HELP_HOWTOPLAY, L"玩法");
        AppendMenuW(hHelp, MF_STRING, IDM_HELP_DEVELOPER, L"開發者資訊");
        AppendMenuW(hHelp, MF_POPUP, (UINT_PTR)hLink, L"官方連結 (跳轉)");

        AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hFile, L"檔案");
        AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hHelp, L"說明");
        SetMenu(hwnd, hMenu);
    }
};

ReversiBoard g_board;
bool g_isGameOver = false;
int g_elapsedSeconds = 0;
HBRUSH g_hBgBrush, g_hPanelBrush, g_hBlackBrush, g_hWhiteBrush;
HPEN g_hGridPen;
HFONT g_hFont;

int Minimax(ReversiBoard board, int depth, bool isMax, Piece ai) {
    if (depth == 0) return board.Evaluate(ai);
    Piece p = isMax ? ai : ((ai == BLACK) ? WHITE : BLACK);
    auto moves = board.GetValidMoves(p);
    if (moves.empty()) return board.Evaluate(ai);
    int best = isMax ? -1000000 : 1000000;
    for (auto& m : moves) {
        ReversiBoard nb = board; nb.MakeMove(m.r, m.c, p);
        int val = Minimax(nb, depth - 1, !isMax, ai);
        best = isMax ? (std::max)(best, val) : (std::min)(best, val);
    }
    return best;
}

void TriggerAIMove(HWND hwnd) {
    if (g_isGameOver || g_board.currentTurn != WHITE || g_board.isPVP) return;
    auto moves = g_board.GetValidMoves(WHITE);
    if (moves.empty()) {
        g_board.currentTurn = BLACK;
        if (g_board.GetValidMoves(BLACK).empty()) g_isGameOver = true;
    }
    else {
        int bestS = -1000000; Move bestM = moves[0];
        for (auto& m : moves) {
            ReversiBoard nb = g_board; nb.MakeMove(m.r, m.c, WHITE);
            int s = Minimax(nb, g_board.aiDepth, false, WHITE);
            if (s > bestS) { bestS = s; bestM = m; }
        }
        g_board.MakeMove(bestM.r, bestM.c, WHITE);
        g_board.currentTurn = BLACK;
        if (g_board.GetValidMoves(BLACK).empty()) g_isGameOver = true;
    }
    InvalidateRect(hwnd, NULL, FALSE);
}

void Render(HWND hwnd, HDC hdc) {
    RECT rect; GetClientRect(hwnd, &rect);
    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBM = CreateCompatibleBitmap(hdc, rect.right, rect.bottom);
    HBITMAP oldBM = (HBITMAP)SelectObject(memDC, memBM);
    RECT bRect = { 0, 0, rect.right, BOARD_SIZE * CELL_SIZE };
    FillRect(memDC, &bRect, g_hBgBrush);
    SelectObject(memDC, g_hGridPen);
    for (int i = 0; i <= BOARD_SIZE; ++i) {
        MoveToEx(memDC, i * CELL_SIZE, 0, NULL); LineTo(memDC, i * CELL_SIZE, BOARD_SIZE * CELL_SIZE);
        MoveToEx(memDC, 0, i * CELL_SIZE, NULL); LineTo(memDC, BOARD_SIZE * CELL_SIZE, i * CELL_SIZE);
    }
    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (g_board.grid[r][c] != EMPTY) {
                SelectObject(memDC, (g_board.grid[r][c] == BLACK) ? g_hBlackBrush : g_hWhiteBrush);
                Ellipse(memDC, c * CELL_SIZE + 4, r * CELL_SIZE + 4, (c + 1) * CELL_SIZE - 4, (r + 1) * CELL_SIZE - 4);
            }
        }
    }
    if (!g_isGameOver) {
        auto hints = g_board.GetValidMoves(g_board.currentTurn);
        HBRUSH hHint = CreateSolidBrush(RGB(20, 80, 20));
        HBRUSH oldBrush = (HBRUSH)SelectObject(memDC, hHint);
        for (auto& m : hints) Ellipse(memDC, m.c * CELL_SIZE + 24, m.r * CELL_SIZE + 24, m.c * CELL_SIZE + 36, m.r * CELL_SIZE + 36);
        SelectObject(memDC, oldBrush); DeleteObject(hHint);
    }
    RECT pRect = { 0, BOARD_SIZE * CELL_SIZE, rect.right, rect.bottom };
    FillRect(memDC, &pRect, g_hPanelBrush);
    int bC, wC; g_board.CountPieces(bC, wC);
    wchar_t turnStr[64];
    if (g_isGameOver) swprintf_s(turnStr, L"遊戲結束");
    else if (g_board.isPVP) swprintf_s(turnStr, g_board.currentTurn == BLACK ? L"輪到玩家一 (黑)" : L"輪到玩家二 (白)");
    else swprintf_s(turnStr, g_board.currentTurn == BLACK ? L"輪到玩家" : L"AI 思考中...");
    wchar_t buf[256];
    swprintf_s(buf, L"黑: %d | 白: %d | %s | %s", bC, wC, g_board.isPVP ? L"人人對戰" : L"人機對戰", turnStr);
    SetBkMode(memDC, TRANSPARENT); SetTextColor(memDC, RGB(255, 255, 255));
    SelectObject(memDC, g_hFont); DrawTextW(memDC, buf, -1, &pRect, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
    BitBlt(hdc, 0, 0, rect.right, rect.bottom, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBM); DeleteObject(memBM); DeleteDC(memDC);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_KEYDOWN: {
        bool ctrl = (GetKeyState(VK_CONTROL) < 0);
        if (ctrl) {
            if (wp == 'Z') SendMessage(hwnd, WM_COMMAND, IDM_FILE_UNDO, 0);
            if (wp == 'X') SendMessage(hwnd, WM_COMMAND, IDM_FILE_REDO, 0);
            if (wp == '1') SendMessage(hwnd, WM_COMMAND, IDM_FILE_NEW_EASY, 0);
            if (wp == '2') SendMessage(hwnd, WM_COMMAND, IDM_FILE_NEW_MID, 0);
            if (wp == '3') SendMessage(hwnd, WM_COMMAND, IDM_FILE_NEW_HARD, 0);
            if (wp == '4') SendMessage(hwnd, WM_COMMAND, IDM_FILE_PVP, 0);
        }
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDM_FILE_NEW_EASY: g_board.aiDepth = 1; g_board.isPVP = false; g_board.Reset(); break;
        case IDM_FILE_NEW_MID:  g_board.aiDepth = 3; g_board.isPVP = false; g_board.Reset(); break;
        case IDM_FILE_NEW_HARD: g_board.aiDepth = 5; g_board.isPVP = false; g_board.Reset(); break;
        case IDM_FILE_PVP:      g_board.isPVP = true; g_board.Reset(); break;
        case IDM_FILE_UNDO:     g_board.Undo(); break;
        case IDM_FILE_REDO:     g_board.Redo(); break;
        case IDM_FILE_EXIT:     DestroyWindow(hwnd); break;
        case IDM_HELP_YOUTUBE:  ShellExecuteW(NULL, L"open", L"https://www.youtube.com/@old_james", NULL, NULL, SW_SHOWNORMAL); break;
        case IDM_HELP_FB_MIO:   ShellExecuteW(NULL, L"open", L"https://facebook.com/profile.php?id=61589152868315", NULL, NULL, SW_SHOWNORMAL); break;
        case IDM_HELP_FB_GROUP: ShellExecuteW(NULL, L"open", L"https://facebook.com/groups/114054897850083", NULL, NULL, SW_SHOWNORMAL); break;
        case IDM_HELP_HOWTOPLAY: MessageBoxW(hwnd, L"夾住對手棋子即可翻轉，數量多者勝。", L"玩法", 64); break;
        case IDM_HELP_DEVELOPER: MessageBoxW(hwnd, L"老詹 @ 吹吹水電腦研究所\n技術支援：Ask Studio，LM Studio", L"開發者", 64); break;
        }
        InvalidateRect(hwnd, NULL, FALSE); return 0;
   
    case WM_CREATE:
        g_board.AddMenus(hwnd);
        g_hBgBrush = CreateSolidBrush(RGB(34, 139, 34)); g_hPanelBrush = CreateSolidBrush(RGB(45, 45, 45));
        g_hBlackBrush = CreateSolidBrush(RGB(0, 0, 0)); g_hWhiteBrush = CreateSolidBrush(RGB(255, 255, 255));
        g_hGridPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
        g_hFont = CreateFontW(18, 0, 0, 0, FW_BOLD, 0, 0, 0, 1, 0, 0, 0, 0, L"微軟正黑體");
        SetTimer(hwnd, 2, 1000, NULL); return 0;
    
    case WM_LBUTTONDOWN:
        if (!g_isGameOver) {
            int r = HIWORD(lp) / CELL_SIZE, c = LOWORD(lp) / CELL_SIZE;
            if (g_board.IsValidCoord(r, c) && g_board.IsValidMove(r, c, g_board.currentTurn)) {
                g_board.SaveHistory(); g_board.MakeMove(r, c, g_board.currentTurn);
                g_board.currentTurn = (g_board.currentTurn == BLACK) ? WHITE : BLACK;
                if (g_board.GetValidMoves(g_board.currentTurn).empty()) {
                    g_board.currentTurn = (g_board.currentTurn == BLACK) ? WHITE : BLACK;
                    if (g_board.GetValidMoves(g_board.currentTurn).empty()) g_isGameOver = true;
                }
                InvalidateRect(hwnd, NULL, FALSE);
                if (!g_isGameOver && !g_board.isPVP && g_board.currentTurn == WHITE) SetTimer(hwnd, 1, 500, NULL);
            }
        }
        return 0;
   
    case WM_TIMER:
        if (wp == 1) { KillTimer(hwnd, 1); TriggerAIMove(hwnd); }
        else if (wp == 2 && !g_isGameOver) { g_elapsedSeconds++; InvalidateRect(hwnd, NULL, FALSE); }
        return 0;
   
    case WM_PAINT: { PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps); Render(hwnd, hdc); EndPaint(hwnd, &ps); return 0; }
   
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hI, HINSTANCE hP, LPSTR lp, int nS) {
    WNDCLASSW wc = { 0 }; wc.lpfnWndProc = WndProc; wc.hInstance = hI;
    wc.lpszClassName = L"JamReversi"; wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);
    HWND hwnd = CreateWindowW(L"JamReversi", L"JamReversi v0.3.6 - 吹吹水電腦研究所",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT, WINDOW_WIDTH, WINDOW_HEIGHT, NULL, NULL, hI, NULL);
    ShowWindow(hwnd, nS);
    MSG msg; while (GetMessage(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessage(&msg); }
    return (int)msg.wParam;
}

