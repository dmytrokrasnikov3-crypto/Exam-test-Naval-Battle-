#include <iostream>
#include <vector>
#include <ctime>
#include <thread>
#include <chrono>
#include <string>
#include <iomanip>

using namespace std;

const int SIZE = 10;
const char EMPTY = '~';
const char SHIP = 'S';
const char HIT = 'X';
const char MISS = '*';

const string RESET   = "\033[0m";
const string BLUE    = "\033[34m";
const string YELLOW  = "\033[33m";
const string RED     = "\033[31m";
const string GRAY    = "\033[90m";
const string GREEN   = "\033[32m";
const string CYAN    = "\033[36m";

enum AIMode { RANDOM, SMART };

struct Point {
    int x, y;
};

bool compHunting = false;
vector<Point> targetsQueue;
string lastAction = "Гра почалася!";

void clearScreen() {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

void printCell(char cell) {
    if (cell == EMPTY) cout << BLUE << EMPTY << " " << RESET;
    else if (cell == SHIP) cout << YELLOW << SHIP << " " << RESET;
    else if (cell == HIT) cout << RED << HIT << " " << RESET;
    else if (cell == MISS) cout << GRAY << MISS << " " << RESET;
}

void drawBoards(char f1[SIZE][SIZE], char f2[SIZE][SIZE], bool hideComp, string name1, string name2) {
    string letters1 = "   A B C D E F G H I J";
    string letters2 = "  A B C D E F G H I J";
    
    cout << "\n       " << CYAN << name1 << RESET << "                     " << CYAN << name2 << RESET << endl;
    cout << CYAN << letters1 << "         " << letters2 << RESET << endl;

    for (int i = 0; i < SIZE; i++) {
        cout << CYAN << setw(2) << i + 1 << " " << RESET; 
        for (int j = 0; j < SIZE; j++) printCell(f1[i][j]);
        
        cout << "       " << CYAN << setw(2) << i + 1 << " " << RESET;
        for (int j = 0; j < SIZE; j++) {
            if (hideComp && f2[i][j] == SHIP) printCell(EMPTY);
            else printCell(f2[i][j]);
        }
        cout << endl;
    }
    cout << CYAN << "------------------------------------------------------\n" << RESET;
    cout << " ОСТАННЯ ПОДІЯ: " << GREEN << lastAction << RESET << endl;
    cout << CYAN << "------------------------------------------------------\n" << RESET;
}

bool canPlace(char field[SIZE][SIZE], int r, int c, int len, bool vert) {
    for (int i = 0; i < len; i++) {
        int currR = r + (vert ? i : 0);
        int currC = c + (vert ? 0 : i);
        if (currR >= SIZE || currC >= SIZE) return false;
        for (int dr = -1; dr <= 1; dr++) {
            for (int dc = -1; dc <= 1; dc++) {
                int nr = currR + dr, nc = currC + dc;
                if (nr >= 0 && nr < SIZE && nc >= 0 && nc < SIZE)
                    if (field[nr][nc] == SHIP) return false;
            }
        }
    }
    return true;
}

void autoPlace(char field[SIZE][SIZE]) {
    int ships[] = {4, 3, 3, 2, 2, 2, 1, 1, 1, 1};
    for (int len : ships) {
        bool placed = false;
        while (!placed) {
            int r = rand() % SIZE, c = rand() % SIZE;
            bool vert = rand() % 2;
            if (canPlace(field, r, c, len, vert)) {
                for (int i = 0; i < len; i++) field[r + (vert ? i : 0)][c + (vert ? 0 : i)] = SHIP;
                placed = true;
            }
        }
    }
}

int letterToColumn(char letter) {
    if (letter >= 'A' && letter <= 'J') return letter - 'A';
    if (letter >= 'a' && letter <= 'j') return letter - 'a';
    return -1;
}

void manualPlace(char field[SIZE][SIZE]) {
    int ships[] = {4, 3, 3, 2, 2, 2, 1, 1, 1, 1};
    for (int len : ships) {
        bool placed = false;
        while (!placed) {
            clearScreen();
            cout << CYAN << "=== РУЧНА РОЗСТАНОВКА КОРАБЛІВ ===\n\n" << RESET;
            cout << CYAN << "   A B C D E F G H I J\n" << RESET;
            for(int i=0; i<SIZE; i++) {
                cout << CYAN << setw(2) << i + 1 << " " << RESET;
                for(int j=0; j<SIZE; j++) printCell(field[i][j]);
                cout << endl;
            }
            cout << "\nРозстановка корабля (" << len << " палуб).\n";
            cout << "Введіть: ряд(1-10) стовпчик(A-J) орієнтація(1-верт, 0-гор) через пробіл\n";
            cout << "Наприклад [1 A 0]: ";
            
            int r, v;
            char cLetter;
            if (!(cin >> r >> cLetter >> v)) { 
                cin.clear(); 
                while (cin.get() != '\n'); 
                continue; 
            }
            
            int c = letterToColumn(cLetter);
            r--;
            
            if (r >= 0 && r < SIZE && c >= 0 && c < SIZE && canPlace(field, r, c, len, v == 1)) {
                for (int i = 0; i < len; i++) {
                    field[r + (v == 1 ? i : 0)][c + (v == 1 ? 0 : i)] = SHIP;
                }
                placed = true;
            } else {
                cout << RED << "\nПомилка розміщення! Спробуйте ще раз...\n" << RESET;
                this_thread::sleep_for(chrono::seconds(2));
            }
        }
    }
}

void addSmartTargets(int r, int c, char field[SIZE][SIZE]) {
    int dr[] = {-1, 1, 0, 0}, dc[] = {0, 0, -1, 1};
    for (int i = 0; i < 4; i++) {
        int nr = r + dr[i], nc = c + dc[i];
        if (nr >= 0 && nr < SIZE && nc >= 0 && nc < SIZE)
            if (field[nr][nc] != HIT && field[nr][nc] != MISS) targetsQueue.push_back({nr, nc});
    }
}

Point getAISHot(char targetField[SIZE][SIZE], AIMode mode) {
    Point p;
    if (mode == SMART && compHunting && !targetsQueue.empty()) {
        p = targetsQueue.back(); targetsQueue.pop_back();
        while ((targetField[p.x][p.y] == HIT || targetField[p.x][p.y] == MISS) && !targetsQueue.empty()) {
            p = targetsQueue.back(); targetsQueue.pop_back();
        }
        if (targetField[p.x][p.y] != HIT && targetField[p.x][p.y] != MISS) return p;
    }
    do { p.x = rand() % SIZE; p.y = rand() % SIZE; } 
    while (targetField[p.x][p.y] == HIT || targetField[p.x][p.y] == MISS);
    return p;
}

int main() {
    srand(time(0));
    while (true) {
        char pField[SIZE][SIZE], cField[SIZE][SIZE];
        for(int i=0; i<SIZE; i++) for(int j=0; j<SIZE; j++) pField[i][j] = cField[i][j] = EMPTY;
        compHunting = false; targetsQueue.clear(); lastAction = "Початок бою!";

        clearScreen();
        cout << CYAN << "=== МОРСЬКИЙ БІЙ ===\n" << RESET;
        cout << "1. Людина - Комп'ютер\n2. Комп'ютер - Комп'ютер\nВибір: ";
        int gameMode; cin >> gameMode;
        
        string name1 = (gameMode == 1) ? "ВАШЕ ПОЛЕ" : "ПОЛЕ К1";
        string name2 = (gameMode == 1) ? "ПОЛЕ КОМП'ЮТЕРА" : "ПОЛЕ К2";

        AIMode diff = (gameMode == 1) ? RANDOM : SMART;
        if (gameMode == 1) {
            cout << "Складність AI (1-Легко, 2-Важко): ";
            int d; cin >> d; if (d == 2) diff = SMART;
        }

        autoPlace(cField);
        if (gameMode == 1) {
            cout << "Розстановка (1-Ручна, 2-Авто): ";
            int pc; cin >> pc; if (pc == 1) manualPlace(pField); else autoPlace(pField);
        } else autoPlace(pField);

        int pDecks = 20, cDecks = 20, pMoves = 0, cMoves = 0;
        bool pTurn = true;
        auto start = chrono::steady_clock::now();

        while (pDecks > 0 && cDecks > 0) {
            clearScreen();
            drawBoards(pField, cField, (gameMode == 1), name1, name2);

            if (pTurn) {
                Point p;
                if (gameMode == 1) {
                    cout << "Ваш хід [ряд(1-10) стовп(A-J)]. Наприклад (1 A) або (-1 X для виходу): ";
                    
                    int inputRow;
                    char inputColLetter;
                    
                    if (!(cin >> inputRow >> inputColLetter)) { 
                        cin.clear(); 
                        while (cin.get() != '\n'); 
                        continue; 
                    }
                    
                    if (inputRow == -1) break;
                    
                    p.x = inputRow - 1;
                    p.y = letterToColumn(inputColLetter);
                    
                    if (p.x < 0 || p.x >= SIZE || p.y < 0 || p.y >= SIZE || cField[p.x][p.y] == HIT || cField[p.x][p.y] == MISS) {
                        lastAction = "Некоректні координати або ви туди вже стріляли!";
                        continue;
                    }
                } else {
                    this_thread::sleep_for(chrono::milliseconds(500));
                    p = getAISHot(cField, SMART);
                }

                pMoves++;
                if (cField[p.x][p.y] == SHIP) {
                    cField[p.x][p.y] = HIT; cDecks--;
                    lastAction = (gameMode == 1 ? "Ви влучили!" : "К1 влучив у К2!");
                } else {
                    cField[p.x][p.y] = MISS; pTurn = false;
                    lastAction = (gameMode == 1 ? "Ви промахнулися." : "К1 промахнувся.");
                }
            } else {
                this_thread::sleep_for(chrono::milliseconds(500));
                Point p = getAISHot(pField, diff);
                cMoves++;
                if (pField[p.x][p.y] == SHIP) {
                    pField[p.x][p.y] = HIT; pDecks--;
                    lastAction = (gameMode == 1 ? "Комп'ютер влучив у вас!" : "К2 влучив у К1!");
                    if (diff == SMART) { compHunting = true; addSmartTargets(p.x, p.y, pField); }
                } else {
                    pField[p.x][p.y] = MISS; pTurn = true;
                    lastAction = (gameMode == 1 ? "Комп'ютер промахнувся." : "К2 промахнувся.");
                }
            }
        }

        auto end = chrono::steady_clock::now();
        auto dur = chrono::duration_cast<chrono::seconds>(end - start);
        clearScreen();
        drawBoards(pField, cField, false, name1, name2);
        
        cout << GREEN << "\n--- СТАТИСТИКА ---\n" << RESET;
        cout << "Переміг: " << YELLOW << (cDecks == 0 ? name1 : name2) << RESET << "\n";
        cout << "Час гри: " << dur.count() << " сек\nХодів: " << pMoves + cMoves << "\n\nЩе раз? (1-Так, 0-Ні): ";
        int r; cin >> r; if (r != 1) break;
    }
    return 0;
}