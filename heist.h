#ifndef HEIST_H
#define HEIST_H

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
using namespace std;

// Enumerations organize the different states and menu choices.
enum GameState { Menu, Playing, Won, Lost, Exit };
enum MenuChoice { NewGame = 1, LeaderBoardChoice, About, Rules, ExitGame };
enum WordRow { Word1, Word2 };

// Represents an individual letter tile used in the word-building board.
struct Tile
{
    char tileLetter;        // Stores the letter displayed on the tile.
    bool filled;            // Indicates whether the tile has been filled.

    Tile();                 // Initializes a tile with default values.
    bool operator==(const Tile& other) const; // Compares two tiles.
};

// Stores a letter clue along with its position and target word row.
struct Clue
{
    char clueLetter;        // Letter obtained from a clue.
    int cluePosition;       // Position where the letter belongs.
    WordRow clueRow;        // Identifies Word1 or Word2.
};

// Stores information about a cottage location and its clue.
struct Location
{
    string locName;         // Name of the cottage location.
    char letterClueLoc;     // Letter clue associated with the location.
    int boardPosLoc;        // Position of the clue on the word board.
    WordRow locRow;         // Word row to which the clue belongs.
    bool locSearchFlag;     // Tracks whether the location has been searched.

    Location();              // Initializes the location with default values.
};

// Stores the information of each person involved in the game.
struct PersonData
{
    string name;             // Name of the person.
    string role;             // Role of the person in the story.
    string nationality;      // Nationality of the person.
    int position;            // Position associated with the person's clue.
    char letter;             // Letter obtained through interviewing.
    bool interviewed;         // Tracks whether the person has been interviewed.
    bool isCulprit;          // Identifies whether the person is the culprit.
};

// Stores the profile information used to generate character clues.
struct Profile
{
    string role;              // Role for which the profile is stored.
    string word1;             // Information used for the first word.
    string word2;             // Information used for the second word.
};

// Custom exception class used to report game-related errors.
class GameException
{
private:
    string message;            // Stores the error message.

public:
    GameException(string msg); // Initializes the exception with a message.
    string getMessage() const; // Returns the stored error message.
};

// Template class that manages a dynamically allocated array of any data type.
template <class T>
class DynamicArray
{
private:
    T* data;                  // Pointer to the dynamically allocated array.
    int capacity;              // Maximum number of elements the array can hold.
    int currentSize;            // Number of elements currently stored.

    // Doubles the array capacity when the existing space becomes insufficient.
    void resize()
    {
        int newCapacity = capacity * 2;
        T* newData = new T[newCapacity];

        // Copies existing elements into the newly allocated array.
        for (int i = 0; i < currentSize; i++)
            newData[i] = data[i];

        // Releases the old memory and updates the array pointer.
        delete[] data;
        data = newData;
        capacity = newCapacity;
    }

public:
    // Allocates memory and initializes the array with the given capacity.
    DynamicArray(int size = 10)
    {
        capacity = (size > 0) ? size : 10;
        currentSize = 0;
        data = new T[capacity];
    }

    // Copy constructor creates an independent copy of another dynamic array.
    DynamicArray(const DynamicArray<T>& other)
    {
        capacity = other.capacity;
        currentSize = other.currentSize;
        data = new T[capacity];

        // Copies the elements from the source array.
        for (int i = 0; i < currentSize; i++)
            data[i] = other.data[i];
    }

    // Assignment operator copies another array while managing existing memory.
    DynamicArray<T>& operator=(const DynamicArray<T>& other)
    {
        // Prevents self-assignment from unnecessarily copying the array.
        if (this != &other)
        {
            delete[] data;
            capacity = other.capacity;
            currentSize = other.currentSize;
            data = new T[capacity];

            // Copies all currently stored elements.
            for (int i = 0; i < currentSize; i++)
                data[i] = other.data[i];
        }
        return *this;
    }

    // Releases dynamically allocated memory when the array is destroyed.
    ~DynamicArray() { delete[] data; }

    // Adds an element and expands the array if its capacity is exhausted.
    void add(const T& value)
    {
        if (currentSize == capacity)
            resize();
        data[currentSize++] = value;
    }

    // Provides access to an element while checking for invalid indices.
    T& operator[](int index)
    {
        if (index < 0 || index >= currentSize)
            throw GameException("Invalid array index.");
        return data[index];
    }

    // Provides read-only access to an element with index validation.
    const T& operator[](int index) const
    {
        if (index < 0 || index >= currentSize)
            throw GameException("Invalid array index.");
        return data[index];
    }

    // Returns the number of elements currently stored in the array.
    int getSize() const { return currentSize; }

    // Checks whether the dynamic array contains any elements.
    bool isEmpty() const { return currentSize == 0; }
};

// Abstract base class representing a person in the game.
class Character
{
protected:
    string characterName;      // Stores the character's name.
    string characterRole;      // Stores the character's role.
    string nationality;        // Stores the character's nationality.
    bool isCulprit;            // Indicates whether the character is the culprit.

public:
    // Initializes the common information shared by all character types.
    Character(string name, string role, string nation);

    // Virtual destructor ensures proper destruction of derived objects.
    virtual ~Character();

    // Pure virtual function requires derived classes to provide their display.
    virtual void display() const = 0;

    // Getter functions provide access to the character's stored information.
    string getName() const;
    string getRole() const;
    string getNationality() const;
    bool getIsCulprit() const;

    // Updates the culprit status of the character.
    void setIsCulprit(bool value);

    // Allows GameEngine to access protected and private character members.
    friend class GameEngine;
};

// Represents the victim of the crime and inherits common character features.
class Victim : public Character
{
public:
    // Initializes the victim's name and nationality.
    Victim(string name, string nation);

    // Displays the victim's information.
    void display() const override;
};

// Represents the detective who investigates the crime.
class Detective : public Character
{
private:
    int credibility;           // Tracks the detective's credibility score.
    int turns;                // Tracks the remaining investigation turns.

public:
    // Initializes the detective with a name and starting credibility.
    Detective(string name, int startingCredibility);

    // Displays the detective's current information.
    void display() const override;

    // Getter functions retrieve the detective's current statistics.
    int getCredibility() const;
    int getTurns() const;

    // Setter functions update credibility and remaining turns.
    void setCredibility(int value);
    void setTurns(int value);
};

// Represents a suspect and provides the common suspect functionality.
class Suspect : public Character
{
public:
    // Initializes a suspect using the inherited character information.
    Suspect(string name, string role, string nation);

    // Displays the suspect's information.
    void display() const override;
};

// Represents suspects connected to the victim through business relations.
class BusinessRelations : virtual public Suspect
{
public:
    // Initializes a suspect belonging to the business-relations category.
    BusinessRelations(string name, string role, string nation);
};

// Represents suspects connected to the victim through close personal relations.
class CloseRelations : virtual public Suspect
{
public:
    // Initializes a suspect belonging to the close-relations category.
    CloseRelations(string name, string role, string nation);
};

// Represents members of the household staff.
class HouseHelp : public Suspect
{
public:
    // Initializes a household staff member.
    HouseHelp(string name, string role, string nation);
};

// Represents a business partner and inherits business-related suspect features.
class Partner : public BusinessRelations
{
public:
    // Initializes a business partner.
    Partner(string name, string role, string nation);
};

// Represents a personal assistant who may belong to multiple relation categories.
class PA : public BusinessRelations, public CloseRelations
{
public:
    // Initializes the personal assistant using multiple inheritance.
    PA(string name, string nation);
};

// Stores and manages the clues collected during the investigation.
class TileRack
{
private:
    DynamicArray<Clue> clues; // Stores the collected letter clues.
    int capacity;             // Stores the maximum rack capacity.

public:
    // Initializes the rack with the specified capacity.
    TileRack(int size = 15);

    // Adds a new clue to the rack.
    void addTile(const Clue& clue);

    // Displays all clues currently stored in the rack.
    void display() const;

    // Returns the number of clues currently stored.
    int getSize() const;

    // Combines clues from two racks into a new rack.
    TileRack operator+(const TileRack& other) const;

    // Allows a TileRack to be displayed directly using cout.
    friend ostream& operator<<(ostream& out, const TileRack& rack);
};

// Manages the two word-building boards used to solve the investigation.
class Scrabble
{
private:
    DynamicArray<Tile> word1; // Stores tiles for the first word.
    DynamicArray<Tile> word2; // Stores tiles for the second word.

public:
    // Initializes both word boards.
    Scrabble();

    // Places a letter at the specified position in the selected word row.
    void placeTile(char letter, int position, WordRow row);

    // Displays both word boards and their current contents.
    void display() const;

    // Checks whether all tiles of the selected word have been filled.
    bool isWordComplete(WordRow row) const;

    // Returns the word formed in the selected row.
    string getFormedWord(WordRow row) const;
};

// Manages the cottage locations available for investigation.
class Cottage
{
private:
    DynamicArray<Location> locations; // Stores all cottage locations.

public:
    // Initializes the cottage and its locations.
    Cottage();

    // Adds a location to the cottage's location collection.
    void addLocation(const Location& location);

    // Displays the locations available for investigation.
    void displayLocations() const;

    // Returns the location stored at the specified index.
    Location getLocation(int index) const;

    // Marks a location as searched to prevent repeated searches.
    void markSearched(int index);

    // Returns the total number of cottage locations.
    int getLocationCount() const;
};

// Handles saving and displaying player investigation results.
class LeaderBoard
{
public:
    // Displays the saved game results.
    void display() const;

    // Saves the player's result and investigation statistics to a file.
    void save(const string& name, const string& result,
        int credibility, int turnsLeft, const string& culprit);
};

// Central class responsible for controlling the entire game.
class GameEngine
{
private:
    static GameEngine* instance; // Stores the single GameEngine instance.

    GameState state;            // Tracks the current game state.
    Detective* detective;       // Pointer to the detective object.
    Cottage* cottage;           // Pointer to the cottage object.
    Scrabble* scrabble;         // Pointer to the word-building boards.
    TileRack* locationRack;     // Stores clues collected from locations.
    TileRack* characterRack;    // Stores clues collected from interviews.

    LeaderBoard leaderboard;    // Handles leaderboard operations.

    // Stores character information and investigation profiles.
    DynamicArray<PersonData> people;
    DynamicArray<Profile> profiles;

    string correctWord1;        // Stores the correct first investigation word.
    string correctWord2;        // Stores the correct second investigation word.
    string culpritRole;          // Stores the culprit's role.
    string culpritName;          // Stores the culprit's name.

    // Stores the limits and penalties applied during the investigation.
    int maxTurns;
    int startingCredibility;
    int wrongStepPenalty;
    int wrongWordPenalty;

    // Tracks whether each investigation word has been correctly solved.
    bool word1Correct;
    bool word2Correct;

    // Private constructor restricts direct object creation for the singleton.
    GameEngine();

    // Prevents copying of the singleton object.
    GameEngine(const GameEngine& other);
    GameEngine& operator=(const GameEngine& other);

    // Loads the game rules and character clue profiles from files.
    void loadRules();
    void loadProfiles();

    // Grants leaderboard access to GameEngine's private members.
    friend class LeaderBoard;

    // Loads character, location and game-related information.
    void loadCharacters();
    void loadLocations();

    // Initializes and prepares a new investigation.
    void startNewGame();

    // Displays and manages the main game menu.
    void gameMenu();

    // Handles the process of investigating a cottage location.
    void visitLocation();

    // Handles interviewing suspects and collecting their clues.
    void interviewPerson();

    // Allows the detective to enter and verify the investigation words.
    void formWord();

    // Handles the final accusation against a suspect.
    void accuseSuspect();

    // Displays information about the game and its storyline.
    void displayAbout() const;

    // Displays the rules and instructions of the game.
    void displayRules() const;

    // Updates the number of remaining investigation turns.
    void updateTurn();

    // Applies the credibility penalty for an incorrect investigation step.
    void applyWrongStep();

    // Checks whether the investigation has reached a winning or losing state.
    void checkGameOver();

    // Records the result and handles the end of the current game.
    void finishGame(const string& result);

    // Releases game resources and resets relevant game data.
    void clearGame();

    // Reads and validates a menu choice within the specified range.
    int readChoice(int minimum, int maximum) const;

    // Reads a non-empty line of input after displaying a prompt.
    string readNonEmptyLine(const string& prompt) const;

    // Returns the current date for recording game results.
    string getDate() const;

public:
    // Returns the shared GameEngine instance used throughout the program.
    static GameEngine& getInstance();

    // Starts and manages the overall game execution.
    void run();

    // Destructor releases resources owned by the GameEngine.
    ~GameEngine();
};

#endif
