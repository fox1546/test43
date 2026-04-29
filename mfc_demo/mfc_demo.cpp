// mfc_demo.cpp : 定义应用程序的入口点。
//

#include "framework.h"
#include "mfc_demo.h"

#include <vector>
#include <algorithm>
#include <random>

#define MAX_LOADSTRING 100

enum PieceType
{
    NONE = 0,
    KING,
    ADVISOR,
    BISHOP,
    KNIGHT,
    ROOK,
    CANNON,
    PAWN
};

enum PieceColor
{
    RED = 0,
    BLACK
};

struct Piece
{
    PieceType type;
    PieceColor color;
    int id;
    bool captured;

    Piece() : type(NONE), color(RED), id(-1), captured(false) {}
    Piece(PieceType t, PieceColor c, int i) : type(t), color(c), id(i), captured(false) {}
};

struct Move
{
    int fromRow;
    int fromCol;
    int toRow;
    int toCol;
    int score;

    Move() : fromRow(-1), fromCol(-1), toRow(-1), toCol(-1), score(0) {}
    Move(int fr, int fc, int tr, int tc) : fromRow(fr), fromCol(fc), toRow(tr), toCol(tc), score(0) {}
};

struct GameState
{
    Piece board[10][9];
    PieceColor currentPlayer;
    int selectedRow;
    int selectedCol;
    bool gameStarted;
    bool gameEnded;
    int gameMode;
    std::vector<Move> validMoves;

    GameState() : currentPlayer(RED), selectedRow(-1), selectedCol(-1), gameStarted(false), gameEnded(false), gameMode(0)
    {
        memset(board, 0, sizeof(board));
    }
};

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

GameState g_gameState;
int g_cellSize = 50;
int g_boardOffsetX = 50;
int g_boardOffsetY = 50;
HBITMAP g_hBackBuffer = NULL;
HDC g_hBackDC = NULL;
int g_backBufferWidth = 0;
int g_backBufferHeight = 0;

ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

void InitBoard();
bool IsValidMove(int fromRow, int fromCol, int toRow, int toCol, PieceType type, PieceColor color);
bool IsValidKingMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsValidAdvisorMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsValidBishopMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsValidKnightMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsValidRookMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsValidCannonMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsValidPawnMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsInBoard(int row, int col);
bool IsInPalace(int row, int col, PieceColor color);
int CountPiecesBetween(int row1, int col1, int row2, int col2);
bool IsBasicKingMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsBasicAdvisorMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsBasicBishopMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsBasicKnightMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsBasicRookMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsBasicCannonMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsBasicPawnMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
bool IsKingInCheck(PieceColor color);
bool WillKingBeInCheck(int fromRow, int fromCol, int toRow, int toCol, PieceColor color);
void GetAllValidMoves(PieceColor color, std::vector<Move>& moves);
void MakeMove(Move& move);
void UndoMove(Move& move, Piece capturedPiece);
Move GetBestMove(int depth);
int EvaluateBoard();
int MinMax(int depth, int alpha, int beta, bool isMaximizing);
void DrawBoard(HDC hdc);
void DrawPiece(HDC hdc, int row, int col, Piece piece);
void UpdateBackBuffer(HWND hWnd);
bool IsGameOver(PieceColor color);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    if (g_hBackDC)
        DeleteDC(g_hBackDC);
    if (g_hBackBuffer)
        DeleteObject(g_hBackBuffer);

    return (int) msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance;

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, 700, 650, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   InitBoard();

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

void InitBoard()
{
    memset(&g_gameState.board, 0, sizeof(g_gameState.board));
    g_gameState.currentPlayer = RED;
    g_gameState.selectedRow = -1;
    g_gameState.selectedCol = -1;
    g_gameState.gameStarted = false;
    g_gameState.gameEnded = false;
    g_gameState.validMoves.clear();

    int pieceId = 0;

    g_gameState.board[0][0] = Piece(ROOK, BLACK, pieceId++);
    g_gameState.board[0][1] = Piece(KNIGHT, BLACK, pieceId++);
    g_gameState.board[0][2] = Piece(BISHOP, BLACK, pieceId++);
    g_gameState.board[0][3] = Piece(ADVISOR, BLACK, pieceId++);
    g_gameState.board[0][4] = Piece(KING, BLACK, pieceId++);
    g_gameState.board[0][5] = Piece(ADVISOR, BLACK, pieceId++);
    g_gameState.board[0][6] = Piece(BISHOP, BLACK, pieceId++);
    g_gameState.board[0][7] = Piece(KNIGHT, BLACK, pieceId++);
    g_gameState.board[0][8] = Piece(ROOK, BLACK, pieceId++);

    g_gameState.board[2][1] = Piece(CANNON, BLACK, pieceId++);
    g_gameState.board[2][7] = Piece(CANNON, BLACK, pieceId++);

    g_gameState.board[3][0] = Piece(PAWN, BLACK, pieceId++);
    g_gameState.board[3][2] = Piece(PAWN, BLACK, pieceId++);
    g_gameState.board[3][4] = Piece(PAWN, BLACK, pieceId++);
    g_gameState.board[3][6] = Piece(PAWN, BLACK, pieceId++);
    g_gameState.board[3][8] = Piece(PAWN, BLACK, pieceId++);

    g_gameState.board[9][0] = Piece(ROOK, RED, pieceId++);
    g_gameState.board[9][1] = Piece(KNIGHT, RED, pieceId++);
    g_gameState.board[9][2] = Piece(BISHOP, RED, pieceId++);
    g_gameState.board[9][3] = Piece(ADVISOR, RED, pieceId++);
    g_gameState.board[9][4] = Piece(KING, RED, pieceId++);
    g_gameState.board[9][5] = Piece(ADVISOR, RED, pieceId++);
    g_gameState.board[9][6] = Piece(BISHOP, RED, pieceId++);
    g_gameState.board[9][7] = Piece(KNIGHT, RED, pieceId++);
    g_gameState.board[9][8] = Piece(ROOK, RED, pieceId++);

    g_gameState.board[7][1] = Piece(CANNON, RED, pieceId++);
    g_gameState.board[7][7] = Piece(CANNON, RED, pieceId++);

    g_gameState.board[6][0] = Piece(PAWN, RED, pieceId++);
    g_gameState.board[6][2] = Piece(PAWN, RED, pieceId++);
    g_gameState.board[6][4] = Piece(PAWN, RED, pieceId++);
    g_gameState.board[6][6] = Piece(PAWN, RED, pieceId++);
    g_gameState.board[6][8] = Piece(PAWN, RED, pieceId++);
}

bool IsInBoard(int row, int col)
{
    return row >= 0 && row < 10 && col >= 0 && col < 9;
}

bool IsInPalace(int row, int col, PieceColor color)
{
    if (color == RED)
    {
        return row >= 7 && row <= 9 && col >= 3 && col <= 5;
    }
    else
    {
        return row >= 0 && row <= 2 && col >= 3 && col <= 5;
    }
}

int CountPiecesBetween(int row1, int col1, int row2, int col2)
{
    int count = 0;

    if (row1 == row2)
    {
        int minCol = min(col1, col2);
        int maxCol = max(col1, col2);
        for (int col = minCol + 1; col < maxCol; col++)
        {
            if (g_gameState.board[row1][col].type != NONE)
                count++;
        }
    }
    else if (col1 == col2)
    {
        int minRow = min(row1, row2);
        int maxRow = max(row1, row2);
        for (int row = minRow + 1; row < maxRow; row++)
        {
            if (g_gameState.board[row][col1].type != NONE)
                count++;
        }
    }

    return count;
}

bool IsBasicKingMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    if (!IsInPalace(toRow, toCol, color))
        return false;

    int rowDiff = abs(toRow - fromRow);
    int colDiff = abs(toCol - fromCol);

    if ((rowDiff == 1 && colDiff == 0) || (rowDiff == 0 && colDiff == 1))
    {
        Piece& target = g_gameState.board[toRow][toCol];
        if (target.type == NONE || target.color != color)
        {
            return true;
        }
    }

    if (g_gameState.board[toRow][toCol].type == KING && g_gameState.board[toRow][toCol].color != color)
    {
        if (fromCol == toCol && CountPiecesBetween(fromRow, fromCol, toRow, toCol) == 0)
        {
            return true;
        }
    }

    return false;
}

bool IsBasicAdvisorMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    if (!IsInPalace(toRow, toCol, color))
        return false;

    int rowDiff = abs(toRow - fromRow);
    int colDiff = abs(toCol - fromCol);

    if (rowDiff == 1 && colDiff == 1)
    {
        Piece& target = g_gameState.board[toRow][toCol];
        if (target.type == NONE || target.color != color)
        {
            return true;
        }
    }

    return false;
}

bool IsBasicBishopMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    int rowDiff = toRow - fromRow;
    int colDiff = toCol - fromCol;

    if (abs(rowDiff) != 2 || abs(colDiff) != 2)
        return false;

    if (color == RED && toRow < 5)
        return false;
    if (color == BLACK && toRow > 4)
        return false;

    int midRow = fromRow + rowDiff / 2;
    int midCol = fromCol + colDiff / 2;

    if (g_gameState.board[midRow][midCol].type != NONE)
        return false;

    Piece& target = g_gameState.board[toRow][toCol];
    if (target.type == NONE || target.color != color)
    {
        return true;
    }

    return false;
}

bool IsBasicKnightMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    int rowDiff = abs(toRow - fromRow);
    int colDiff = abs(toCol - fromCol);

    if (!((rowDiff == 2 && colDiff == 1) || (rowDiff == 1 && colDiff == 2)))
        return false;

    if (rowDiff == 2)
    {
        int midRow = fromRow + (toRow - fromRow) / 2;
        if (g_gameState.board[midRow][fromCol].type != NONE)
            return false;
    }
    else
    {
        int midCol = fromCol + (toCol - fromCol) / 2;
        if (g_gameState.board[fromRow][midCol].type != NONE)
            return false;
    }

    Piece& target = g_gameState.board[toRow][toCol];
    if (target.type == NONE || target.color != color)
    {
        return true;
    }

    return false;
}

bool IsBasicRookMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    if (fromRow != toRow && fromCol != toCol)
        return false;

    if (CountPiecesBetween(fromRow, fromCol, toRow, toCol) > 0)
        return false;

    Piece& target = g_gameState.board[toRow][toCol];
    if (target.type == NONE || target.color != color)
    {
        return true;
    }

    return false;
}

bool IsBasicCannonMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    if (fromRow != toRow && fromCol != toCol)
        return false;

    int piecesBetween = CountPiecesBetween(fromRow, fromCol, toRow, toCol);
    Piece& target = g_gameState.board[toRow][toCol];

    if (target.type == NONE)
    {
        if (piecesBetween == 0)
        {
            return true;
        }
    }
    else if (target.color != color)
    {
        if (piecesBetween == 1)
        {
            return true;
        }
    }

    return false;
}

bool IsBasicPawnMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    int rowDiff = toRow - fromRow;
    int colDiff = abs(toCol - fromCol);

    if (color == RED)
    {
        if (rowDiff > 0)
            return false;
    }
    else
    {
        if (rowDiff < 0)
            return false;
    }

    if (abs(rowDiff) != 1 || colDiff > 1)
        return false;

    if (colDiff == 1)
    {
        if (color == RED && fromRow > 4)
            return false;
        if (color == BLACK && fromRow < 5)
            return false;
    }

    Piece& target = g_gameState.board[toRow][toCol];
    if (target.type == NONE || target.color != color)
    {
        if (target.type == NONE && colDiff == 1)
            return false;
        return true;
    }

    return false;
}

bool IsValidKingMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    return IsBasicKingMove(fromRow, fromCol, toRow, toCol, color);
}

bool IsValidAdvisorMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    return IsBasicAdvisorMove(fromRow, fromCol, toRow, toCol, color);
}

bool IsValidBishopMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    return IsBasicBishopMove(fromRow, fromCol, toRow, toCol, color);
}

bool IsValidKnightMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    return IsBasicKnightMove(fromRow, fromCol, toRow, toCol, color);
}

bool IsValidRookMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    return IsBasicRookMove(fromRow, fromCol, toRow, toCol, color);
}

bool IsValidCannonMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    return IsBasicCannonMove(fromRow, fromCol, toRow, toCol, color);
}

bool IsValidPawnMove(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    return IsBasicPawnMove(fromRow, fromCol, toRow, toCol, color);
}

bool IsValidMove(int fromRow, int fromCol, int toRow, int toCol, PieceType type, PieceColor color)
{
    switch (type)
    {
    case KING:
        return IsValidKingMove(fromRow, fromCol, toRow, toCol, color);
    case ADVISOR:
        return IsValidAdvisorMove(fromRow, fromCol, toRow, toCol, color);
    case BISHOP:
        return IsValidBishopMove(fromRow, fromCol, toRow, toCol, color);
    case KNIGHT:
        return IsValidKnightMove(fromRow, fromCol, toRow, toCol, color);
    case ROOK:
        return IsValidRookMove(fromRow, fromCol, toRow, toCol, color);
    case CANNON:
        return IsValidCannonMove(fromRow, fromCol, toRow, toCol, color);
    case PAWN:
        return IsValidPawnMove(fromRow, fromCol, toRow, toCol, color);
    default:
        return false;
    }
}

bool IsKingInCheck(PieceColor color)
{
    int kingRow = -1, kingCol = -1;

    for (int r = 0; r < 10; r++)
    {
        for (int c = 0; c < 9; c++)
        {
            if (g_gameState.board[r][c].type == KING && g_gameState.board[r][c].color == color)
            {
                kingRow = r;
                kingCol = c;
                break;
            }
        }
    }

    if (kingRow == -1)
        return true;

    for (int r = 0; r < 10; r++)
    {
        for (int c = 0; c < 9; c++)
        {
            Piece& piece = g_gameState.board[r][c];
            if (piece.type != NONE && piece.color != color)
            {
                bool canCapture = false;

                Piece originalKing = g_gameState.board[kingRow][kingCol];
                Piece originalTarget = g_gameState.board[kingRow][kingCol];
                g_gameState.board[kingRow][kingCol] = Piece();

                switch (piece.type)
                {
                case KING:
                    if (c == kingCol && CountPiecesBetween(r, c, kingRow, kingCol) == 0)
                        canCapture = true;
                    break;
                case ROOK:
                    if (r == kingRow || c == kingCol)
                    {
                        if (CountPiecesBetween(r, c, kingRow, kingCol) == 0)
                            canCapture = true;
                    }
                    break;
                case CANNON:
                    {
                        if (r == kingRow || c == kingCol)
                        {
                            int piecesBetween = CountPiecesBetween(r, c, kingRow, kingCol);
                            if (piecesBetween == 1)
                                canCapture = true;
                        }
                    }
                    break;
                case KNIGHT:
                    {
                        int rowDiff = abs(kingRow - r);
                        int colDiff = abs(kingCol - c);
                        if ((rowDiff == 2 && colDiff == 1) || (rowDiff == 1 && colDiff == 2))
                        {
                            if (rowDiff == 2)
                            {
                                int midRow = r + (kingRow - r) / 2;
                                if (g_gameState.board[midRow][c].type == NONE)
                                    canCapture = true;
                            }
                            else
                            {
                                int midCol = c + (kingCol - c) / 2;
                                if (g_gameState.board[r][midCol].type == NONE)
                                    canCapture = true;
                            }
                        }
                    }
                    break;
                case PAWN:
                    {
                        int rowDiff = kingRow - r;
                        int colDiff = abs(kingCol - c);

                        if (piece.color == RED)
                        {
                            if (rowDiff < 0 && abs(rowDiff) == 1)
                            {
                                if (colDiff == 0 || (colDiff == 1 && r <= 4))
                                    canCapture = true;
                            }
                        }
                        else
                        {
                            if (rowDiff > 0 && rowDiff == 1)
                            {
                                if (colDiff == 0 || (colDiff == 1 && r >= 5))
                                    canCapture = true;
                            }
                        }
                    }
                    break;
                }

                g_gameState.board[kingRow][kingCol] = originalKing;

                if (canCapture)
                    return true;
            }
        }
    }

    return false;
}

bool WillKingBeInCheck(int fromRow, int fromCol, int toRow, int toCol, PieceColor color)
{
    Piece fromPiece = g_gameState.board[fromRow][fromCol];
    Piece toPiece = g_gameState.board[toRow][toCol];

    g_gameState.board[toRow][toCol] = fromPiece;
    g_gameState.board[fromRow][fromCol] = Piece();

    bool inCheck = IsKingInCheck(color);

    g_gameState.board[fromRow][fromCol] = fromPiece;
    g_gameState.board[toRow][toCol] = toPiece;

    return inCheck;
}

void GetAllValidMoves(PieceColor color, std::vector<Move>& moves)
{
    moves.clear();

    for (int r = 0; r < 10; r++)
    {
        for (int c = 0; c < 9; c++)
        {
            Piece& piece = g_gameState.board[r][c];
            if (piece.type != NONE && piece.color == color)
            {
                for (int tr = 0; tr < 10; tr++)
                {
                    for (int tc = 0; tc < 9; tc++)
                    {
                        if (IsValidMove(r, c, tr, tc, piece.type, piece.color))
                        {
                            moves.push_back(Move(r, c, tr, tc));
                        }
                    }
                }
            }
        }
    }
}

void MakeMove(Move& move)
{
    move.score = 0;
    Piece& captured = g_gameState.board[move.toRow][move.toCol];
    if (captured.type != NONE)
    {
        switch (captured.type)
        {
        case KING: move.score = 10000; break;
        case ROOK: move.score = 900; break;
        case CANNON: move.score = 450; break;
        case KNIGHT: move.score = 400; break;
        case BISHOP: move.score = 200; break;
        case ADVISOR: move.score = 200; break;
        case PAWN: move.score = 100; break;
        }
    }

    g_gameState.board[move.toRow][move.toCol] = g_gameState.board[move.fromRow][move.fromCol];
    g_gameState.board[move.fromRow][move.fromCol] = Piece();
}

void UndoMove(Move& move, Piece capturedPiece)
{
    g_gameState.board[move.fromRow][move.fromCol] = g_gameState.board[move.toRow][move.toCol];
    g_gameState.board[move.toRow][move.toCol] = capturedPiece;
}

int EvaluateBoard()
{
    int score = 0;
    int pieceValues[] = { 0, 10000, 200, 200, 400, 900, 450, 100 };

    for (int r = 0; r < 10; r++)
    {
        for (int c = 0; c < 9; c++)
        {
            Piece& piece = g_gameState.board[r][c];
            if (piece.type != NONE)
            {
                int value = pieceValues[piece.type];

                if (piece.color == RED)
                {
                    score -= value;
                    if (piece.type == PAWN)
                    {
                        if (r < 5) score -= 50;
                    }
                }
                else
                {
                    score += value;
                    if (piece.type == PAWN)
                    {
                        if (r >= 5) score += 50;
                    }
                }
            }
        }
    }

    return score;
}

int MinMax(int depth, int alpha, int beta, bool isMaximizing)
{
    if (depth == 0)
    {
        return EvaluateBoard();
    }

    PieceColor currentColor = isMaximizing ? BLACK : RED;
    std::vector<Move> moves;
    GetAllValidMoves(currentColor, moves);

    if (moves.empty())
    {
        if (IsKingInCheck(currentColor))
        {
            return isMaximizing ? -100000 : 100000;
        }
        return 0;
    }

    if (isMaximizing)
    {
        int maxEval = INT_MIN;
        for (Move& move : moves)
        {
            Piece captured = g_gameState.board[move.toRow][move.toCol];
            MakeMove(move);
            int eval = MinMax(depth - 1, alpha, beta, false);
            UndoMove(move, captured);

            maxEval = max(maxEval, eval);
            alpha = max(alpha, eval);
            if (beta <= alpha)
                break;
        }
        return maxEval;
    }
    else
    {
        int minEval = INT_MAX;
        for (Move& move : moves)
        {
            Piece captured = g_gameState.board[move.toRow][move.toCol];
            MakeMove(move);
            int eval = MinMax(depth - 1, alpha, beta, true);
            UndoMove(move, captured);

            minEval = min(minEval, eval);
            beta = min(beta, eval);
            if (beta <= alpha)
                break;
        }
        return minEval;
    }
}

Move GetBestMove(int depth)
{
    std::vector<Move> moves;
    GetAllValidMoves(BLACK, moves);

    if (moves.empty())
        return Move();

    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(moves.begin(), moves.end(), g);

    int bestScore = INT_MIN;
    Move bestMove;

    for (Move& move : moves)
    {
        Piece captured = g_gameState.board[move.toRow][move.toCol];
        MakeMove(move);
        int score = MinMax(depth - 1, INT_MIN, INT_MAX, false);
        UndoMove(move, captured);

        if (score > bestScore)
        {
            bestScore = score;
            bestMove = move;
        }
    }

    return bestMove;
}

bool IsGameOver(PieceColor color)
{
    std::vector<Move> moves;
    GetAllValidMoves(color, moves);

    if (moves.empty())
    {
        if (IsKingInCheck(color))
        {
            return true;
        }
    }

    for (int r = 0; r < 10; r++)
    {
        for (int c = 0; c < 9; c++)
        {
            if (g_gameState.board[r][c].type == KING && g_gameState.board[r][c].color == color)
            {
                return false;
            }
        }
    }

    return true;
}

void UpdateBackBuffer(HWND hWnd)
{
    RECT rect;
    GetClientRect(hWnd, &rect);
    int width = rect.right - rect.left;
    int height = rect.bottom - rect.top;

    if (g_hBackBuffer == NULL || width != g_backBufferWidth || height != g_backBufferHeight)
    {
        if (g_hBackDC)
            DeleteDC(g_hBackDC);
        if (g_hBackBuffer)
            DeleteObject(g_hBackBuffer);

        HDC hdc = GetDC(hWnd);
        g_hBackDC = CreateCompatibleDC(hdc);
        g_hBackBuffer = CreateCompatibleBitmap(hdc, width, height);
        SelectObject(g_hBackDC, g_hBackBuffer);
        ReleaseDC(hWnd, hdc);

        g_backBufferWidth = width;
        g_backBufferHeight = height;
    }
}

void DrawBoard(HDC hdc)
{
    RECT rect;
    GetClientRect(GetDesktopWindow(), &rect);

    COLORREF boardColor = RGB(236, 204, 160);
    HBRUSH hBrush = CreateSolidBrush(boardColor);
    RECT boardRect;
    boardRect.left = g_boardOffsetX;
    boardRect.top = g_boardOffsetY;
    boardRect.right = g_boardOffsetX + 8 * g_cellSize;
    boardRect.bottom = g_boardOffsetY + 9 * g_cellSize;
    FillRect(hdc, &boardRect, hBrush);
    DeleteObject(hBrush);

    HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    for (int i = 0; i < 10; i++)
    {
        int y = g_boardOffsetY + i * g_cellSize;
        if (i == 0 || i == 9)
        {
            MoveToEx(hdc, g_boardOffsetX, y, NULL);
            LineTo(hdc, g_boardOffsetX + 8 * g_cellSize, y);
        }
        else if (i == 5)
        {
            MoveToEx(hdc, g_boardOffsetX, y, NULL);
            LineTo(hdc, g_boardOffsetX + 8 * g_cellSize, y);
        }
        else
        {
            MoveToEx(hdc, g_boardOffsetX, y, NULL);
            LineTo(hdc, g_boardOffsetX + 8 * g_cellSize, y);
        }
    }

    for (int i = 0; i < 9; i++)
    {
        int x = g_boardOffsetX + i * g_cellSize;
        MoveToEx(hdc, x, g_boardOffsetY, NULL);
        LineTo(hdc, x, g_boardOffsetY + 4 * g_cellSize);

        MoveToEx(hdc, x, g_boardOffsetY + 5 * g_cellSize, NULL);
        LineTo(hdc, x, g_boardOffsetY + 9 * g_cellSize);
    }

    MoveToEx(hdc, g_boardOffsetX, g_boardOffsetY, NULL);
    LineTo(hdc, g_boardOffsetX + 8 * g_cellSize, g_boardOffsetY);
    LineTo(hdc, g_boardOffsetX + 8 * g_cellSize, g_boardOffsetY + 9 * g_cellSize);
    LineTo(hdc, g_boardOffsetX, g_boardOffsetY + 9 * g_cellSize);
    LineTo(hdc, g_boardOffsetX, g_boardOffsetY);

    MoveToEx(hdc, g_boardOffsetX + 3 * g_cellSize, g_boardOffsetY, NULL);
    LineTo(hdc, g_boardOffsetX + 5 * g_cellSize, g_boardOffsetY + 2 * g_cellSize);
    MoveToEx(hdc, g_boardOffsetX + 5 * g_cellSize, g_boardOffsetY, NULL);
    LineTo(hdc, g_boardOffsetX + 3 * g_cellSize, g_boardOffsetY + 2 * g_cellSize);

    MoveToEx(hdc, g_boardOffsetX + 3 * g_cellSize, g_boardOffsetY + 7 * g_cellSize, NULL);
    LineTo(hdc, g_boardOffsetX + 5 * g_cellSize, g_boardOffsetY + 9 * g_cellSize);
    MoveToEx(hdc, g_boardOffsetX + 5 * g_cellSize, g_boardOffsetY + 7 * g_cellSize, NULL);
    LineTo(hdc, g_boardOffsetX + 3 * g_cellSize, g_boardOffsetY + 9 * g_cellSize);

    HFONT hFont = CreateFont(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        GB2312_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"楷体");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    SetTextColor(hdc, RGB(0, 0, 0));
    SetBkMode(hdc, TRANSPARENT);

    TextOutW(hdc, g_boardOffsetX + 1 * g_cellSize, g_boardOffsetY + 4 * g_cellSize + 15, L"楚 河", 3);
    TextOutW(hdc, g_boardOffsetX + 6 * g_cellSize, g_boardOffsetY + 4 * g_cellSize + 15, L"汉 界", 3);

    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);

    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);

    for (int i = 0; i < 10; i++)
    {
        for (int j = 0; j < 9; j++)
        {
            if (g_gameState.board[i][j].type != NONE)
            {
                DrawPiece(hdc, i, j, g_gameState.board[i][j]);
            }
        }
    }

    if (g_gameState.selectedRow != -1 && g_gameState.selectedCol != -1)
    {
        HPEN hSelectPen = CreatePen(PS_SOLID, 3, RGB(255, 0, 0));
        HPEN hOldSelectPen = (HPEN)SelectObject(hdc, hSelectPen);

        int x = g_boardOffsetX + g_gameState.selectedCol * g_cellSize - g_cellSize / 2;
        int y = g_boardOffsetY + g_gameState.selectedRow * g_cellSize - g_cellSize / 2;

        MoveToEx(hdc, x, y, NULL);
        LineTo(hdc, x + 15, y);
        MoveToEx(hdc, x, y, NULL);
        LineTo(hdc, x, y + 15);

        x = g_boardOffsetX + g_gameState.selectedCol * g_cellSize + g_cellSize / 2;
        MoveToEx(hdc, x, y, NULL);
        LineTo(hdc, x - 15, y);
        MoveToEx(hdc, x, y, NULL);
        LineTo(hdc, x, y + 15);

        y = g_boardOffsetY + g_gameState.selectedRow * g_cellSize + g_cellSize / 2;
        MoveToEx(hdc, x, y, NULL);
        LineTo(hdc, x - 15, y);
        MoveToEx(hdc, x, y, NULL);
        LineTo(hdc, x, y - 15);

        x = g_boardOffsetX + g_gameState.selectedCol * g_cellSize - g_cellSize / 2;
        MoveToEx(hdc, x, y, NULL);
        LineTo(hdc, x + 15, y);
        MoveToEx(hdc, x, y, NULL);
        LineTo(hdc, x, y - 15);

        SelectObject(hdc, hOldSelectPen);
        DeleteObject(hSelectPen);

        for (auto& move : g_gameState.validMoves)
        {
            if (move.fromRow == g_gameState.selectedRow && move.fromCol == g_gameState.selectedCol)
            {
                int mx = g_boardOffsetX + move.toCol * g_cellSize;
                int my = g_boardOffsetY + move.toRow * g_cellSize;

                HBRUSH hDotBrush = CreateSolidBrush(RGB(0, 150, 0));
                RECT dotRect;
                dotRect.left = mx - 8;
                dotRect.top = my - 8;
                dotRect.right = mx + 8;
                dotRect.bottom = my + 8;
                FillRect(hdc, &dotRect, hDotBrush);
                DeleteObject(hDotBrush);
            }
        }
    }

    if (g_gameState.gameStarted && !g_gameState.gameEnded)
    {
        HFONT hStatusFont = CreateFont(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            GB2312_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"微软雅黑");
        HFONT hOldStatusFont = (HFONT)SelectObject(hdc, hStatusFont);
        SetBkMode(hdc, TRANSPARENT);

        WCHAR statusText[64];
        if (g_gameState.currentPlayer == RED)
        {
            SetTextColor(hdc, RGB(200, 0, 0));
            swprintf_s(statusText, L"当前回合：红方");
        }
        else
        {
            SetTextColor(hdc, RGB(0, 0, 0));
            swprintf_s(statusText, L"当前回合：黑方");
        }

        TextOutW(hdc, g_boardOffsetX, g_boardOffsetY + 10 * g_cellSize, statusText, (int)wcslen(statusText));

        if (IsKingInCheck(g_gameState.currentPlayer))
        {
            SetTextColor(hdc, RGB(255, 100, 0));
            TextOutW(hdc, g_boardOffsetX + 150, g_boardOffsetY + 10 * g_cellSize, L"【将军！】", 6);
        }

        SelectObject(hdc, hOldStatusFont);
        DeleteObject(hStatusFont);
    }
}

void DrawPiece(HDC hdc, int row, int col, Piece piece)
{
    int x = g_boardOffsetX + col * g_cellSize;
    int y = g_boardOffsetY + row * g_cellSize;
    int radius = g_cellSize / 2 - 5;

    COLORREF pieceColor = (piece.color == RED) ? RGB(255, 240, 220) : RGB(255, 255, 200);
    COLORREF textColor = (piece.color == RED) ? RGB(200, 0, 0) : RGB(0, 0, 0);

    HBRUSH hBrush = CreateSolidBrush(pieceColor);
    HPEN hPen = CreatePen(PS_SOLID, 2, textColor);

    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    Ellipse(hdc, x - radius, y - radius, x + radius, y + radius);

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);

    const WCHAR* pieceNames[][2] = {
        {L"", L""},
        {L"帥", L"將"},
        {L"仕", L"士"},
        {L"相", L"象"},
        {L"馬", L"馬"},
        {L"車", L"車"},
        {L"炮", L"砲"},
        {L"兵", L"卒"}
    };

    HFONT hFont = CreateFont(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        GB2312_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"楷体");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    SetTextColor(hdc, textColor);
    SetBkMode(hdc, TRANSPARENT);

    const WCHAR* name = pieceNames[piece.type][piece.color];
    SIZE textSize;
    GetTextExtentPoint32W(hdc, name, (int)wcslen(name), &textSize);

    int textX = x - textSize.cx / 2;
    int textY = y - textSize.cy / 2;

    TextOutW(hdc, textX, textY, name, (int)wcslen(name));

    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            case IDM_GAME_START:
                if (!g_gameState.gameStarted)
                {
                    InitBoard();
                    g_gameState.gameStarted = true;
                    g_gameState.gameEnded = false;
                    InvalidateRect(hWnd, NULL, FALSE);
                }
                else
                {
                    int result = MessageBoxW(hWnd, L"游戏已开始，是否重新开始？", L"确认", MB_YESNO | MB_ICONQUESTION);
                    if (result == IDYES)
                    {
                        InitBoard();
                        g_gameState.gameStarted = true;
                        g_gameState.gameEnded = false;
                        InvalidateRect(hWnd, NULL, FALSE);
                    }
                }
                break;
            case IDM_MODE_TWO_PLAYERS:
                g_gameState.gameMode = 0;
                MessageBoxW(hWnd, L"已设置为双人对战模式", L"提示", MB_OK | MB_ICONINFORMATION);
                break;
            case IDM_MODE_AI:
                g_gameState.gameMode = 1;
                MessageBoxW(hWnd, L"已设置为人机对战模式（执红棋）", L"提示", MB_OK | MB_ICONINFORMATION);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_LBUTTONDOWN:
        {
            if (!g_gameState.gameStarted || g_gameState.gameEnded)
                break;

            int mouseX = LOWORD(lParam);
            int mouseY = HIWORD(lParam);

            int col = (mouseX - g_boardOffsetX + g_cellSize / 2) / g_cellSize;
            int row = (mouseY - g_boardOffsetY + g_cellSize / 2) / g_cellSize;

            if (!IsInBoard(row, col))
                break;

            int centerX = g_boardOffsetX + col * g_cellSize;
            int centerY = g_boardOffsetY + row * g_cellSize;
            int radius = g_cellSize / 2;

            int dx = mouseX - centerX;
            int dy = mouseY - centerY;
            if (dx * dx + dy * dy > radius * radius)
            {
                g_gameState.selectedRow = -1;
                g_gameState.selectedCol = -1;
                g_gameState.validMoves.clear();
                InvalidateRect(hWnd, NULL, FALSE);
                break;
            }

            Piece& clickedPiece = g_gameState.board[row][col];

            if (g_gameState.selectedRow == -1)
            {
                if (clickedPiece.type != NONE && clickedPiece.color == g_gameState.currentPlayer)
                {
                    g_gameState.selectedRow = row;
                    g_gameState.selectedCol = col;
                    GetAllValidMoves(g_gameState.currentPlayer, g_gameState.validMoves);
                    InvalidateRect(hWnd, NULL, FALSE);
                }
            }
            else
            {
                if (clickedPiece.type != NONE && clickedPiece.color == g_gameState.currentPlayer)
                {
                    g_gameState.selectedRow = row;
                    g_gameState.selectedCol = col;
                    GetAllValidMoves(g_gameState.currentPlayer, g_gameState.validMoves);
                    InvalidateRect(hWnd, NULL, FALSE);
                }
                else
                {
                    bool isValidMove = false;
                    for (auto& move : g_gameState.validMoves)
                    {
                        if (move.fromRow == g_gameState.selectedRow &&
                            move.fromCol == g_gameState.selectedCol &&
                            move.toRow == row && move.toCol == col)
                        {
                            isValidMove = true;
                            break;
                        }
                    }

                    if (isValidMove)
                    {
                        Piece fromPiece = g_gameState.board[g_gameState.selectedRow][g_gameState.selectedCol];
                        g_gameState.board[row][col] = fromPiece;
                        g_gameState.board[g_gameState.selectedRow][g_gameState.selectedCol] = Piece();

                        g_gameState.currentPlayer = (g_gameState.currentPlayer == RED) ? BLACK : RED;
                        g_gameState.selectedRow = -1;
                        g_gameState.selectedCol = -1;
                        g_gameState.validMoves.clear();

                        InvalidateRect(hWnd, NULL, FALSE);

                        if (IsGameOver(RED))
                        {
                            g_gameState.gameEnded = true;
                            MessageBoxW(hWnd, L"黑方获胜！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
                        }
                        else if (IsGameOver(BLACK))
                        {
                            g_gameState.gameEnded = true;
                            MessageBoxW(hWnd, L"红方获胜！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
                        }
                        else if (g_gameState.gameMode == 1 && g_gameState.currentPlayer == BLACK)
                        {
                            Sleep(300);
                            Move aiMove = GetBestMove(3);
                            if (aiMove.fromRow != -1)
                            {
                                Piece aiFromPiece = g_gameState.board[aiMove.fromRow][aiMove.fromCol];
                                g_gameState.board[aiMove.toRow][aiMove.toCol] = aiFromPiece;
                                g_gameState.board[aiMove.fromRow][aiMove.fromCol] = Piece();

                                g_gameState.currentPlayer = RED;
                                InvalidateRect(hWnd, NULL, FALSE);

                                if (IsGameOver(RED))
                                {
                                    g_gameState.gameEnded = true;
                                    MessageBoxW(hWnd, L"黑方获胜！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
                                }
                                else if (IsGameOver(BLACK))
                                {
                                    g_gameState.gameEnded = true;
                                    MessageBoxW(hWnd, L"红方获胜！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
                                }
                            }
                        }
                    }
                }
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);

            UpdateBackBuffer(hWnd);

            RECT rect;
            GetClientRect(hWnd, &rect);
            COLORREF bgColor = GetSysColor(COLOR_WINDOW);
            HBRUSH hBgBrush = CreateSolidBrush(bgColor);
            FillRect(g_hBackDC, &rect, hBgBrush);
            DeleteObject(hBgBrush);

            DrawBoard(g_hBackDC);

            BitBlt(hdc, 0, 0, rect.right - rect.left, rect.bottom - rect.top,
                g_hBackDC, 0, 0, SRCCOPY);

            EndPaint(hWnd, &ps);
        }
        break;
    case WM_ERASEBKGND:
        return TRUE;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}
