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
