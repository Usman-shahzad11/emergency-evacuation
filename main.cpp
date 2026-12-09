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

// ---------- Drawing ----------
void printTitle() {
    cout << "\033[1;97;44m                                                        \033[0m\n";
    cout << "\033[1;97;44m               FIRE EVACUATION SIMULATOR                \033[0m\n";
    cout << "\033[1;97;44m                                                        \033[0m\n\n";
}

void printLegend() {
    cout << "  \033[1;30;103mP1\033[0m Person   "
        << "\033[1;93;41m^ \033[0m Fire   "
        << "\033[1;30;102mEX\033[0m Exit   "
        << "\033[100m  \033[0m Wall   "
        << "\033[1;97;41mX1\033[0m Trapped\033[K\n";
}

// Draws the map (each cell is 2 characters wide)
void drawMap(char grid[ROWS][COLS + 1], Person* people, int n, int turn) {
    cout << "    ";
    for (int c = 0; c < COLS; c++) cout << setw(2) << c;
    cout << "   <- column\033[K\n";

    for (int r = 0; r < ROWS; r++) {
        cout << " " << r << "  ";
        for (int c = 0; c < COLS; c++) {

            Person* who = NULL;                       // pointer loop
            for (Person* p = people; p < people + n; p++)
                if (p->status != EVACUATED && p->row == r && p->col == c)
                    who = p;

            if (who != NULL) {
                if (who->status == TRAPPED)
                    cout << "\033[1;97;41mX" << who->id << RESET;
                else
                    cout << "\033[1;30;103mP" << who->id << RESET;
            }
            else if (grid[r][c] == '#') cout << "\033[100m  " << RESET;
            else if (grid[r][c] == 'E') cout << "\033[1;30;102mEX" << RESET;
            else if (grid[r][c] == 'F') {
                if ((r + c + turn) % 2 == 0) cout << "\033[1;93;41m^ " << RESET;
                else                         cout << "\033[1;93;41m ^" << RESET;
            }
            else cout << "\033[90;40m. " << RESET;
        }
        cout << "\033[K\n";
    }
    cout << "row\033[K\n";
}

// One animation frame (cursor returns to top-left, so the screen doesn't scroll)
void drawFrame(char grid[ROWS][COLS + 1], Person* people, int n, int turn, const string& msg) {
    int saved = countStatus(people, n, EVACUATED);
    int trapped = countStatus(people, n, TRAPPED);
    int moving = countStatus(people, n, MOVING);

    cout << "\033[H";
    printTitle();
    drawMap(grid, people, n, turn);
    cout << "\033[K\n";
    printLegend();
    cout << "\033[K\n";

    // progress bar
    int filled = saved * 30 / n;
    cout << "  Evacuated: ";
    for (int i = 0; i < 30; i++)
        cout << (i < filled ? "\033[42m " : "\033[100m ") << RESET;
    cout << " " << saved << "/" << n << "\033[K\n";

    cout << "  Time: " << setw(2) << turn << "   "
        << "\033[1;92mSafe: " << saved << RESET << "   "
        << "\033[1;91mTrapped: " << trapped << RESET << "   "
        << "\033[1;93mMoving: " << moving << RESET << "\033[K\n";
    cout << "\033[K\n";
    cout << "  \033[1;96mStatus:\033[0m " << msg << "\033[K\n";
}

// ---------- Setup (placing people and fire) ----------
bool isOccupied(Person* people, int count, int r, int c) {
    for (Person* p = people; p < people + count; p++)
        if (p->row == r && p->col == c) return true;
    return false;
}

// Setup screen: title + map + instructions
void showSetup(char grid[ROWS][COLS + 1], Person* people, int placed,
    const string& title, const string& msg) {
    clearScreen();
    printTitle();
    cout << "  \033[1;96m" << title << RESET << "\n\n";
    drawMap(grid, people, placed, 0);
    cout << "\n  Type the ROW number, a space, then the COLUMN number.  Example:  3 5\n";
    if (msg != "") cout << "  \033[1;93m" << msg << RESET << "\n";
    cout << "\n";
}

// Asks the user for a free floor cell (keeps asking until it is valid)
void askFreeCell(char grid[ROWS][COLS + 1], Person* people, int placed,
    const string& title, const string& prompt,
    const string& takenMsg, int& r, int& c) {
    string msg = "";
    while (true) {
        showSetup(grid, people, placed, title, msg);
        if (!readPosition(prompt, r, c)) {
            msg = "Invalid input. Please type two numbers, for example: 3 5";
            continue;
        }
        if (grid[r][c] != '.' || isOccupied(people, placed, r, c)) {
            msg = takenMsg;
            continue;
        }
        return;
    }
}

// Picks a random free floor cell
void randomFreeCell(char grid[ROWS][COLS + 1], Person* people, int placed, int& r, int& c) {
    do {
        r = rand() % ROWS;
        c = rand() % COLS;
    } while (grid[r][c] != '.' || isOccupied(people, placed, r, c));
}

// Places n people, either chosen by the user (manual) or random
void placePeople(char grid[ROWS][COLS + 1], Person* people, int n, bool manual) {
    for (int i = 0; i < n; i++) {
        int r, c;
        if (manual)
            askFreeCell(grid, people, i,
                "STEP: Place person " + to_string(i + 1) + " of " + to_string(n),
                "  Person " + to_string(i + 1) + " position (row col)",
                "That spot is a wall, exit or already taken. Choose a free floor cell (.)",
                r, c);
        else
            randomFreeCell(grid, people, i, r, c);

        people[i].id = i + 1;
        people[i].row = r;
        people[i].col = c;
        people[i].status = MOVING;
    }
}

// Starts the fire, either where the user chooses (manual) or random
void placeFire(char grid[ROWS][COLS + 1], Person* people, int n, bool manual) {
    int r, c;
    if (manual)
        askFreeCell(grid, people, n, "STEP: Choose where the FIRE starts",
            "  Fire position (row col)",
            "That spot is a wall, exit or has a person. Choose a free floor cell (.)",
            r, c);
    else
        randomFreeCell(grid, people, n, r, c);
    grid[r][c] = 'F';
}

// ---------- Simulation ----------

int findExits(char grid[ROWS][COLS + 1], Exit exits[]) {
    int count = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (grid[r][c] == 'E' && count < MAX_EXITS) {
                exits[count].row = r;
                exits[count].col = c;
                count++;
            }
    return count;
}

// Breadth-first search from every exit: dist[r][c] = steps to the nearest
// exit, walking around walls and fire. INF means "no safe route".
void computeDistances(char grid[ROWS][COLS + 1], int dist[ROWS][COLS],
    Exit exits[], int numExits) {
    int qr[ROWS * COLS], qc[ROWS * COLS];     // the queue
    int head = 0, tail = 0;

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            dist[r][c] = INF;

    for (int i = 0; i < numExits; i++) {      // start from the exits
        dist[exits[i].row][exits[i].col] = 0;
        qr[tail] = exits[i].row;
        qc[tail] = exits[i].col;
        tail++;
    }

    while (head < tail) {
        int r = qr[head], c = qc[head];
        head++;
        for (int d = 0; d < 4; d++) {
            int nr = r + DR[d], nc = c + DC[d];
            if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS) continue;
            if (grid[nr][nc] == '#' || grid[nr][nc] == 'F') continue;
            if (dist[nr][nc] != INF) continue;
            dist[nr][nc] = dist[r][c] + 1;
            qr[tail] = nr;
            qc[tail] = nc;
            tail++;
        }
    }
}

// Moves one person one step toward the nearest exit
void movePerson(Person* p, char grid[ROWS][COLS + 1], int dist[ROWS][COLS]) {
    if (p->status != MOVING) return;

    if (dist[p->row][p->col] >= INF) {        // no safe route left
        p->status = TRAPPED;
        return;
    }

    int bestR = p->row, bestC = p->col;
    int bestD = dist[p->row][p->col];

    for (int d = 0; d < 4; d++) {             // pick the neighbour closest to an exit
        int nr = p->row + DR[d], nc = p->col + DC[d];
        if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS) continue;
        if (dist[nr][nc] < bestD) {
            bestD = dist[nr][nc];
            bestR = nr;
            bestC = nc;
        }
    }
    p->row = bestR;
    p->col = bestC;

    if (grid[p->row][p->col] == 'E')
        p->status = EVACUATED;
}

// Fire spreads to every neighbouring floor cell
void spreadFire(char grid[ROWS][COLS + 1]) {
    char next[ROWS][COLS + 1];
    copyMap(next, grid);

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (grid[r][c] == 'F')
                for (int d = 0; d < 4; d++) {
                    int nr = r + DR[d], nc = c + DC[d];
                    if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS && grid[nr][nc] == '.')
                        next[nr][nc] = 'F';
                }

    copyMap(grid, next);
}

// People standing in fire become trapped
void checkTrapped(char grid[ROWS][COLS + 1], Person* people, int n) {
    for (Person* p = people; p < people + n; p++)
        if (p->status == MOVING && grid[p->row][p->col] == 'F')
            p->status = TRAPPED;
}

// Runs the animation, then prints and saves the final report
void runSimulation(char grid[ROWS][COLS + 1], Person* people, int n) {
    Exit exits[MAX_EXITS];
    int dist[ROWS][COLS];
    int numExits = findExits(grid, exits);
    int before[MAX_PEOPLE];

    clearScreen();
    int turn = 0;
    string msg = "Fire alarm! Everyone is heading to the nearest exit.";
    drawFrame(grid, people, n, turn, msg);
    delayMs(FRAME_DELAY * 3);

    while (countStatus(people, n, MOVING) > 0 && turn < MAX_TURNS) {
        turn++;
        for (int i = 0; i < n; i++) before[i] = people[i].status;

        computeDistances(grid, dist, exits, numExits);
        for (int i = 0; i < n; i++)
            movePerson(&people[i], grid, dist);

        bool spread = false;
        if (turn % FIRE_SPEED == 0) {
            spreadFire(grid);
            spread = true;
        }
        checkTrapped(grid, people, n);

        // build a short status message about what just happened
        string events = "";
        for (int i = 0; i < n; i++) {
            if (before[i] == MOVING && people[i].status == EVACUATED)
                events += "Person " + to_string(people[i].id) + " reached the exit safely. ";
            if (before[i] == MOVING && people[i].status == TRAPPED)
                events += "Person " + to_string(people[i].id) + " is TRAPPED! ";
        }
        if (events != "") msg = events;
        else if (spread) msg = "The fire is spreading...";

        drawFrame(grid, people, n, turn, msg);
        delayMs(FRAME_DELAY);
    }

    printReport(cout, true, people, n, turn);
    saveReport(people, n, turn);
}

// ---------- Menu screens ----------
void showHelp() {
    clearScreen();
    printTitle();
    cout << "  \033[1;96mHOW IT WORKS\033[0m\n\n";
    cout << "  - A fire starts inside a building with walls and two exits.\n";
    cout << "  - People find the shortest safe path to an exit and walk to it.\n";
    cout << "  - The fire slowly spreads and can block routes or trap people.\n";
    cout << "  - The simulation ends when everyone is safe or trapped.\n\n";
    cout << "  \033[1;96mSYMBOLS\033[0m\n\n";
    printLegend();
    cout << "\n  \033[1;96mCUSTOM SETUP\033[0m\n\n";
    cout << "  Positions are typed as ROW then COLUMN, for example  3 5\n";
    cout << "  (the numbers are shown around the map).\n";
    waitForEnter();
}

// Builds a new simulation, either quick (random) or custom
void startSimulation(bool custom) {
    char grid[ROWS][COLS + 1];
    loadMap(grid);

    Person people[MAX_PEOPLE];
    int n;

    if (!custom) {
        n = 4 + rand() % 3;                 // 4 to 6 people
        placePeople(grid, people, n, false);
        placeFire(grid, people, n, false);
    }
    else {
        Person none[1];
        showSetup(grid, none, 0, "CUSTOM SETUP", "");
        n = readInt("  How many people are in the building", 1, MAX_PEOPLE);
        int pmode = readInt("  Place people:  1 = I choose  2 = Random", 1, 2);
        placePeople(grid, people, n, pmode == 1);

        showSetup(grid, people, n, "CUSTOM SETUP", "");
        int fmode = readInt("  Start fire:    1 = I choose  2 = Random", 1, 2);
        placeFire(grid, people, n, fmode == 1);

        showSetup(grid, people, n, "READY TO START", "");
        cout << "  The simulation is ready.";
        waitForEnter();
    }

    runSimulation(grid, people, n);
    waitForEnter();
}

// ---------- Main ----------
int main() {
    enableColors();
    srand((unsigned)time(NULL));

    int choice = 0;
    while (choice != 4) {
        clearScreen();
        printTitle();
        cout << "  \033[1;96mMAIN MENU\033[0m\n\n";
        cout << "    1.  Quick Start    - random people and fire, just watch\n";
        cout << "    2.  Custom Setup   - choose people and fire yourself\n";
        cout << "    3.  How it works\n";
        cout << "    4.  Quit\n\n";
        choice = readInt("  Select an option", 1, 4);

        if (choice == 1) startSimulation(false);
        else if (choice == 2) startSimulation(true);
        else if (choice == 3) showHelp();
    }

    clearScreen();
    cout << "Thank you for using the Fire Evacuation Simulator. Stay safe!\n";
    return 0;
}
