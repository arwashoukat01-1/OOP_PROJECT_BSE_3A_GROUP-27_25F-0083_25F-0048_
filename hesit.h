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

struct Tile
{
    char tileLetter;
    bool filled;
    Tile();
    bool operator==(const Tile& other) const;
};

struct Clue
{
    char clueLetter;
    int cluePosition;
    WordRow clueRow;
};

struct Location
{
    string locName;
    char letterClueLoc;
    int boardPosLoc;
    WordRow locRow;
    bool locSearchFlag;
    Location();
};

struct PersonData
{
    string name;
    string role;
    string nationality;
    int position;
    char letter;
    bool interviewed;
    bool isCulprit;
};

struct Profile
{
    string role;
    string word1;
    string word2;
};

class GameException
{
private:
    string message;
public:
    GameException(string msg);
    string getMessage() const;
};

template <class T>
class DynamicArray
{
private:
    T* data;
    int capacity;
    int currentSize;

    void resize()
    {
        int newCapacity = capacity * 2;
        T* newData = new T[newCapacity];
        for (int i = 0; i < currentSize; i++)
            newData[i] = data[i];
        delete[] data;
        data = newData;
        capacity = newCapacity;
    }

public:
    DynamicArray(int size = 10)
    {
        capacity = (size > 0) ? size : 10;
        currentSize = 0;
        data = new T[capacity];
    }

    DynamicArray(const DynamicArray<T>& other)
    {
        capacity = other.capacity;
        currentSize = other.currentSize;
        data = new T[capacity];
        for (int i = 0; i < currentSize; i++)
            data[i] = other.data[i];
    }

    DynamicArray<T>& operator=(const DynamicArray<T>& other)
    {
        if (this != &other)
        {
            delete[] data;
            capacity = other.capacity;
            currentSize = other.currentSize;
            data = new T[capacity];
            for (int i = 0; i < currentSize; i++)
                data[i] = other.data[i];
        }
        return *this;
    }

    ~DynamicArray() { delete[] data; }

    void add(const T& value)
    {
        if (currentSize == capacity)
            resize();
        data[currentSize++] = value;
    }

    T& operator[](int index)
    {
        if (index < 0 || index >= currentSize)
            throw GameException("Invalid array index.");
        return data[index];
    }

    const T& operator[](int index) const
    {
        if (index < 0 || index >= currentSize)
            throw GameException("Invalid array index.");
        return data[index];
    }

    int getSize() const { return currentSize; }
    bool isEmpty() const { return currentSize == 0; }
};

class Character
{
protected:
    string characterName;
    string characterRole;
    string nationality;
    bool isCulprit;
public:
    Character(string name, string role, string nation);
    virtual ~Character();
    virtual void display() const = 0;
    string getName() const;
    string getRole() const;
    string getNationality() const;
    bool getIsCulprit() const;
    void setIsCulprit(bool value);
    friend class GameEngine;
};

class Victim : public Character
{
public:
    Victim(string name, string nation);
    void display() const override;
};

class Detective : public Character
{
private:
    int credibility;
    int turns;
public:
    Detective(string name, int startingCredibility);
    void display() const override;
    int getCredibility() const;
    int getTurns() const;
    void setCredibility(int value);
    void setTurns(int value);
};

class Suspect : public Character
{
public:
    Suspect(string name, string role, string nation);
    void display() const override;
};

class BusinessRelations : virtual public Suspect
{
public:
    BusinessRelations(string name, string role, string nation);
};

class CloseRelations : virtual public Suspect
{
public:
    CloseRelations(string name, string role, string nation);
};

class HouseHelp : public Suspect
{
public:
    HouseHelp(string name, string role, string nation);
};

class Partner : public BusinessRelations
{
public:
    Partner(string name, string role, string nation);
};

class PA : public BusinessRelations, public CloseRelations
{
public:
    PA(string name, string nation);
};

class TileRack
{
private:
    DynamicArray<Clue> clues;
    int capacity;
public:
    TileRack(int size = 15);
    void addTile(const Clue& clue);
    void display() const;
    int getSize() const;
    TileRack operator+(const TileRack& other) const;
    friend ostream& operator<<(ostream& out, const TileRack& rack);
};

class Scrabble
{
private:
    DynamicArray<Tile> word1;
    DynamicArray<Tile> word2;
public:
    Scrabble();
    void placeTile(char letter, int position, WordRow row);
    void display() const;
    bool isWordComplete(WordRow row) const;
    string getFormedWord(WordRow row) const;
};

class Cottage
{
private:
    DynamicArray<Location> locations;
public:
    Cottage();
    void addLocation(const Location& location);
    void displayLocations() const;
    Location getLocation(int index) const;
    void markSearched(int index);
    int getLocationCount() const;
};

class LeaderBoard
{
public:
    void display() const;
    void save(const string& name, const string& result,
        int credibility, int turnsLeft, const string& culprit);
};

class GameEngine
{
private:
    static GameEngine* instance;
    GameState state;
    Detective* detective;
    Cottage* cottage;
    Scrabble* scrabble;
    TileRack* locationRack;
    TileRack* characterRack;
    LeaderBoard leaderboard;
    DynamicArray<PersonData> people;
    DynamicArray<Profile> profiles;
    string correctWord1;
    string correctWord2;
    string culpritRole;
    string culpritName;
    int maxTurns;
    int startingCredibility;
    int wrongStepPenalty;
    int wrongWordPenalty;
    bool word1Correct;
    bool word2Correct;

    GameEngine();
    GameEngine(const GameEngine& other);
    GameEngine& operator=(const GameEngine& other);
    void loadRules();
    void loadProfiles();
    friend class LeaderBoard;
    void loadCharacters();
    void loadLocations();
    void startNewGame();
    void gameMenu();
    void visitLocation();
    void interviewPerson();
    void formWord();
    void accuseSuspect();
    void displayAbout() const;
    void displayRules() const;
    void updateTurn();
    void applyWrongStep();
    void checkGameOver();
    void finishGame(const string& result);
    void clearGame();
    int readChoice(int minimum, int maximum) const;
    string readNonEmptyLine(const string& prompt) const;
    string getDate() const;
public:
    static GameEngine& getInstance();
    void run();
    ~GameEngine();
};

#endif
