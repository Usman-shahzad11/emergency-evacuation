# emergency-evacuation-simulator
A C++ console  that models fire spreading through a building and finds the shortest safe evacuation route to the nearest exit.
# SafeExit: Fire Evacuation Route Planner and Simulator

A C++ console program that simulates a fire spreading through a building and
finds the shortest safe route for each person to reach an exit.

**Course:** Computer Programming (BSE-1B), 1st Semester
**Deadline:** December 11, 2026

## Team Members

| Name | Registration No. | GitHub Username | Role |
|------|------------------|-----------------|------|
| Qazi Muhammad Fassih ur Rehman | 09-131262-113 | [fassih--1] |
| Muhammad Jan                   | 09-131262-064 | [jan3023-skater] |
| Usman Shahzad                 | 09-131262-104 | [Usman-shahzad11] | 

## Problem Statement

In a building fire, people have only a few minutes to escape. Panic, blocked
corridors and unknown exits cost lives. SafeExit shows how a fire spreads
over time and calculates the shortest safe path to the nearest exit, which
helps in understanding and planning evacuations.

## Features

- Building layout stored as a 2D grid (walls, floors, exits, people, fire)
- Fire starts at a chosen location and spreads every time step
- Shortest safe path to the nearest exit for every person
- Step-by-step simulation shown in the console
- Final summary: people escaped, people trapped, time taken
- Menu-driven interface with input validation
- Bonus: load building layouts from a file and save the simulation report

## C++ Concepts Used

| Concept | How it is used |
|---------|----------------|
| Loops | Spread fire across the grid, move people, print the map |
| Conditional statements | Check walls, fire, exits and valid input |
| Functions | Printing, fire spreading, pathfinding, movement, reporting |
| Arrays | The building grid, the list of people, distance values |
| Pointers | Pass the grid and people to functions, update each person |
| Structures | Person, Exit and Building data |
| File handling (bonus) | Load layouts and save reports |



## Sample Output


# # # # # # # # #
# P . . F F . E #
# . # # . F . . #
# . . . . . . . #
# # # # E # # # #

Escaped: 1   Trapped: 0   Still moving: 2
```

Legend: `#` wall, `.` floor, `F` fire, `P` person, `E` exit

