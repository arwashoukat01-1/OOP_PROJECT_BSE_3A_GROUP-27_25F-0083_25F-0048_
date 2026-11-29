# THE LOCKER HEIST

## Introduction

The Locker Heist is a console-based detective mystery game developed in C++. The player takes the role of a detective who investigates different locations, interviews characters, collects clues, solves two secret words, and identifies the culprit behind the robbery.

## Game Overview

The game revolves around investigating locations, interviewing characters, collecting clues, and forming two secret words to reveal the culprit's role. The detective must manage credibility and remaining turns while progressing through the investigation. The player must identify and accuse the correct suspect before credibility reaches zero or all turns are exhausted.

## Features

- Location investigation and clue collection
- Character interviews and suspect investigation
- Two secret word-solving mechanics
- Suspect accusation system
- Credibility and turn management
- Leaderboard and score saving
- Menu-driven console interface
- Colored console output using ANSI escape codes
- File-based storage for game rules, character profiles, clues, locations and game information

## Additional Feature: Colored Console Interface

ANSI escape codes are used to display colored text in the console interface. These codes allow different messages, menus, clues, game status and outcomes to be displayed in different colors, improving readability and making the game more visually appealing. This feature enhances the user experience without requiring any external graphics library.

## OOP Concepts Used

- Inheritance
- Polymorphism
- Aggregation
- Composition
- Operator Overloading
- Friend Functions
- Templates
- Dynamic Memory Allocation
- Singleton Design Pattern

## Project Files

### C++ Source Files

- `heist.h` – Contains class declarations, structures, enumerations, templates and other declarations.
- `heist.cpp` – Contains the implementation of game logic and class functions.
- `main.cpp` – Entry point of the program that starts the game and handles custom exceptions.

### Text Files

- `characters.txt` – Stores character names, roles, nationality and clue-related information.
- `clue.txt` – Stores culprit roles and the corresponding secret words.
- `locations.txt` – Stores location information and location-based clues.
- `rules.txt` – Stores game settings such as maximum turns, starting credibility, penalties and game-ending conditions.
- `about.txt` – Contains the game introduction and mission information.
- `leader/scoreBoard.txt` – Stores leaderboard records, including results and game-related information.

## Technologies Used

- C++
- Microsoft Visual Studio
- Standard C++ libraries

## How to Run

1. Clone or download the repository.
2. Open the project in Microsoft Visual Studio.
3. Ensure the required text files and leaderboard folder are present in the expected project directory.
4. Build the project.
5. Run the program.

## Known Limitations

- The game is console-based and does not include a graphical user interface.
- The game supports only a single player.
- The storyline, suspects, locations and clues are predefined.
- Players cannot create custom cases, suspects or investigation locations.
- The investigation is restricted to the content and rules provided with the game.

## Team Members

- Student 1 – Arwa Shoukat
- Student 2 – Umeed Ali
