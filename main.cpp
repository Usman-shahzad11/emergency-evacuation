// =====================================================================
//  FIRE EVACUATION SIMULATOR
//  Concepts used: structures, arrays, pointers, loops, functions,
//                 file handling
//
//  Menu:   Quick Start  = random people and fire, just watch
//          Custom Setup = choose where people and fire start
//
//  Files:  map.txt     (optional) a building layout that is loaded
//                      at the start of every simulation
//          report.txt  (created)  every finished simulation is saved here
// =====================================================================

#include <iostream>
#include <iomanip>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <string>
#include <thread>
#include <chrono>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
using namespace std;

// ---------- Constants ----------
const int ROWS = 7;
const int COLS = 20;
const int MAX_PEOPLE = 9;
const int MAX_EXITS = 5;
const int MAX_TURNS = 80;
const int INF = 9999;
const int FIRE_SPEED = 2;        // fire spreads every 2 turns
const int FRAME_DELAY = 350;     // milliseconds between animation frames

// Person status values
const int MOVING = 0;
const int EVACUATED = 1;
const int TRAPPED = 2;

const string RESET = "\033[0m";

// The 4 directions: up, down, left, right
const int DR[4] = { -1, 1, 0, 0 };
const int DC[4] = { 0, 0, -1, 1 };

// ---------- Structures ----------
struct Person {
    int id;
    int row;
    int col;
    int status;
};

struct Exit {
    int row;
    int col;
};

// Default building: '#' wall, '.' floor, 'E' exit
char DEFAULT_MAP[ROWS][COLS + 1] = {
    "####################",
    "#.......#..........E",
    "#.......#..........#",
    "#..................#",
    "#.......#..........#",
    "E.......#..........#",
    "####################"
};
// ---------- Small helpers ----------
void enableColors() {                       // lets Windows show colours
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(h, &mode);
    SetConsoleMode(h, mode | 0x0004);
#endif
}

void delayMs(int ms) {
    this_thread::sleep_for(chrono::milliseconds(ms));
}

void clearScreen() {
    cout << "\033[2J\033[H";
}

void waitForEnter() {
    string line;
    cout << "\nPress ENTER to continue...";
    getline(cin, line);
}

// Reads a whole number between lo and hi (keeps asking until valid)
int readInt(const string& prompt, int lo, int hi) {
    int v;
    while (true) {
        cout << prompt << " (" << lo << "-" << hi << "): ";
        if (cin >> v && v >= lo && v <= hi) {
            cin.ignore(10000, '\n');
            return v;
        }
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "  Please type a number from " << lo << " to " << hi << ".\n";
    }
}

// Reads "row col" on one line. Returns false if the input is not valid.
bool readPosition(const string& prompt, int& r, int& c) {
    cout << prompt << ": ";
    if (cin >> r >> c && r >= 0 && r < ROWS && c >= 0 && c < COLS) {
        cin.ignore(10000, '\n');
        return true;
    }
    cin.clear();
    cin.ignore(10000, '\n');
    return false;
}

int countStatus(Person* people, int n, int status) {
    int count = 0;
    for (int i = 0; i < n; i++)
        if ((people + i)->status == status) count++;
    return count;
}

void copyMap(char to[ROWS][COLS + 1], char from[ROWS][COLS + 1]) {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c <= COLS; c++)
            to[r][c] = from[r][c];
}

// ---------- File handling ----------

// Loads the building from map.txt (7 lines of 20 characters: # . E).
// If the file is missing or wrong, the default building is used instead.
void loadMap(char grid[ROWS][COLS + 1]) {
    copyMap(grid, DEFAULT_MAP);

    ifstream file("map.txt");
    if (!file) return;

    string lines[ROWS];
    int exitCount = 0;
    for (int r = 0; r < ROWS; r++) {
        if (!getline(file, lines[r])) return;
        if (!lines[r].empty() && lines[r].back() == '\r') lines[r].pop_back();
        if ((int)lines[r].size() != COLS) return;
        for (int c = 0; c < COLS; c++) {
            char ch = lines[r][c];
            if (ch != '#' && ch != '.' && ch != 'E') return;
            if (ch == 'E') exitCount++;
        }
    }
    if (exitCount == 0) return;

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            grid[r][c] = lines[r][c];
}

// Gives a colour code only when colours are wanted (screen yes, file no)
string col(bool on, const string& code) {
    return on ? code : "";
}

// Prints the final report to the screen (colour = true) or a file (colour = false)
void printReport(ostream& out, bool colour, Person* people, int n, int turn) {
    int saved = countStatus(people, n, EVACUATED);
    int trapped = countStatus(people, n, TRAPPED);
    int inside = countStatus(people, n, MOVING);

    out << "\n";
    out << "  " << col(colour, "\033[1;97;44m") << "               SIMULATION REPORT               "
        << col(colour, RESET) << "\n\n";

    for (int i = 0; i < n; i++) {
        out << "    Person " << people[i].id << " : ";
        if (people[i].status == EVACUATED)
            out << col(colour, "\033[1;92m") << "Escaped safely";
        else if (people[i].status == TRAPPED)
            out << col(colour, "\033[1;91m") << "Trapped by fire";
        else
            out << col(colour, "\033[1;93m") << "Still inside (time ran out)";
        out << col(colour, RESET) << "\n";
    }

    out << "\n    Total time  : " << turn << " turns\n";
    out << "    Evacuated   : " << saved << " of " << n << "\n";
    out << "    Trapped     : " << trapped << "\n";
    if (inside > 0) out << "    Still inside: " << inside << "\n";
    out << "    Survival    : " << (saved * 100 / n) << "%\n\n";

    if (saved == n)
        out << "    " << col(colour, "\033[1;92m") << "RESULT: Everyone escaped safely." << col(colour, RESET) << "\n";
    else if (saved == 0)
        out << "    " << col(colour, "\033[1;91m") << "RESULT: Evacuation failed." << col(colour, RESET) << "\n";
    else
        out << "    " << col(colour, "\033[1;93m") << "RESULT: Partial evacuation." << col(colour, RESET) << "\n";
}

// Adds the report at the end of report.txt (older reports are kept)
void saveReport(Person* people, int n, int turn) {
    ofstream file("report.txt", ios::app);
    if (!file) return;
    file << "==================================================\n";
    printReport(file, false, people, n, turn);
    file << "\n";
    cout << "\n    Report saved to report.txt\n";
}