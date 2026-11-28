#include "heist.h"
// Helpers for reading and cleaning text-file data.
// Splits a file row wherever the field separator (|) appears.
static int splitLine(const string& line, string parts[], int maximum)
{
    // Each separator closes the current field and starts the next one.
    int count = 0;
    string current = "";
    for (int i = 0; i < (int)line.length(); i++)
    {
        if (line[i] == '|')
        {
            if (count < maximum)
                parts[count++] = current;
            current = "";
        }
        else
            current += line[i];
    }
    if (count < maximum)
        parts[count++] = current;
    return count;
}
// Converts a numeric string and returns fallback if it is not valid.
static int toNumber(const string& value, int fallback)
{
    if (value.length() == 0)
        return fallback;
    int result = 0;
    // Supports negative numbers as well as ordinary positive values.
    int sign = 1;
    int start = 0;
    if (value[0] == '-')
    {
        sign = -1;
        start = 1;
    }
    for (int i = start; i < (int)value.length(); i++)
    {
        if (value[i] < '0' || value[i] > '9')
            return fallback;
        result = result * 10 + (value[i] - '0');
    }
    return result * sign;
}
// Removes spaces and tabs from the beginning and end of a string.
static string trimText(const string& value)
{
    int first = 0;
    int last = (int)value.length() - 1;
    while (first <= last &&
        (value[first] == ' ' || value[first] == '\t'))
        first++;
    while (last >= first &&
        (value[last] == ' ' || value[last] == '\t'))
        last--;
    string result = "";
    for (int i = first; i <= last; i++)
        result += value[i];
    return result;
}
// Converts lowercase English letters to uppercase for comparisons.
static string upperText(const string& value)
{
    string result = value;
    for (int i = 0; i < (int)result.length(); i++)
    {
        if (result[i] >= 'a' && result[i] <= 'z')
            result[i] = result[i] - 32;
    }
    return result;
}
// Maps each role to its matching clue column in the text files.
static int roleColumn(const string& role)
{
    string r = upperText(role);
    if (r == "COOK") return 0;
    if (r == "GUARD") return 1;
    if (r == "SERVANT") return 2;
    if (r == "PARTNER_1" || r == "PARTNER 1") return 3;
    if (r == "PARTNER_2" || r == "PARTNER 2") return 4;
    if (r == "PA") return 5;
    if (r == "CHILD") return 6;
    return -1;
}
// Compares strings after trimming and converting both to uppercase.
static bool sameText(const string& first, const string& second)
{
    return upperText(trimText(first)) == upperText(trimText(second));
}
// Tile and location data structures.
// A tile starts empty and is marked as not filled.
Tile::Tile()
{
    tileLetter = ' ';
    filled = false;
}
bool Tile::operator==(const Tile& other) const
{
    return tileLetter == other.tileLetter;
}
// Initializes a location with default values before file data is assigned.
Location::Location()
{
    locName = "";
    letterClueLoc = ' ';
    boardPosLoc = 0;
    locRow = Word1;
    locSearchFlag = false;
}
// Custom exception used to report game errors.
GameException::GameException(string msg)
{
    message = "HEIST ERROR: " + msg;
}
string GameException::getMessage() const
{
    return message;
}
// Character hierarchy constructors and member functions.
// Stores shared details used by all character types.
Character::Character(string name, string role, string nation)
{
    characterName = name;
    characterRole = role;
    nationality = nation;
    isCulprit = false;
}
Character::~Character()
{
}
string Character::getName() const
{
    return characterName;
}
string Character::getRole() const
{
    return characterRole;
}
string Character::getNationality() const
{
    return nationality;
}
bool Character::getIsCulprit() const
{
    return isCulprit;
}
void Character::setIsCulprit(bool value)
{
    isCulprit = value;
}
// The victim uses the base Character class with a fixed owner role.
Victim::Victim(string name, string nation)
    : Character(name, "Business_Owner", nation)
{
}
void Victim::display() const
{
    cout << characterName << " - Business Owner - "
        << nationality << '\n';
}
// Initializes the player detective with starting credibility and zero turns.
Detective::Detective(string name, int startingCredibility)
    : Character(name, "Detective", "Private Investigator")
{
    credibility = startingCredibility;
    turns = 0;
}
void Detective::display() const
{
    cout << "\nDetective: " << characterName
        << "\nCredibility: " << credibility
        << "\nTurns Used: " << turns << '\n';
}
int Detective::getCredibility() const
{
    return credibility;
}
int Detective::getTurns() const
{
    return turns;
}
void Detective::setCredibility(int value)
{
    credibility = value;
}
void Detective::setTurns(int value)
{
    turns = value;
}
// Suspect forwards its basic details to the Character base class.
Suspect::Suspect(string name, string role, string nation)
    : Character(name, role, nation)
{
}
void Suspect::display() const
{
    cout << characterName << " - " << characterRole
        << " - " << nationality << '\n';
}
BusinessRelations::BusinessRelations(
    string name, string role, string nation)
    : Suspect(name, role, nation)
{
}
CloseRelations::CloseRelations(
    string name, string role, string nation)
    : Suspect(name, role, nation)
{
}
HouseHelp::HouseHelp(string name, string role, string nation)
    : Suspect(name, role, nation)
{
}
// Partner combines the suspect and business-relations inheritance paths.
Partner::Partner(string name, string role, string nation)
    : Suspect(name, role, nation),
    BusinessRelations(name, role, nation)
{
}
// PA combines suspect, business-relations and close-relations traits.
PA::PA(string name, string nation)
    : Suspect(name, "PA", nation),
    BusinessRelations(name, "PA", nation),
    CloseRelations(name, "PA", nation)
{
}
// Clue rack operations.
// Creates a rack with a fixed maximum capacity.
TileRack::TileRack(int size)
    : clues(), capacity(size)
{
}
// Rejects extra clues if the rack has reached its capacity.
void TileRack::addTile(const Clue& clue)
{
    if (clues.getSize() >= capacity)
        throw GameException("The clue rack is full.");
    clues.add(clue);
}
// Shows collected letters and the board positions they belong to.
void TileRack::display() const
{
    if (clues.isEmpty())
    {
        cout << "(No letters collected)\n";
        return;
    }
    for (int i = 0; i < clues.getSize(); i++)
    {
        cout << "\033[93m" << clues[i].clueLetter << "\033[0m"
            << " @ position "
            << clues[i].cluePosition << "   ";
    }
    cout << '\n';
}
int TileRack::getSize() const
{
    return clues.getSize();
}
// Creates a new rack containing the clues from both racks.
TileRack TileRack::operator+(const TileRack& other) const
{
    TileRack combined(clues.getSize() + other.clues.getSize() + 1);
    for (int i = 0; i < clues.getSize(); i++)
        combined.addTile(clues[i]);
    for (int i = 0; i < other.clues.getSize(); i++)
        combined.addTile(other.clues[i]);
    return combined;
}
// Allows a rack to be printed using the stream insertion operator.
ostream& operator<<(ostream& out, const TileRack& rack)
{
    for (int i = 0; i < rack.clues.getSize(); i++)
    {
        out << rack.clues[i].clueLetter
            << "@" << rack.clues[i].cluePosition << " ";
    }
    return out;
}
// Scrabble board operations for the two secret words.
// Builds empty boards sized for the seven-letter and eight-letter words.
Scrabble::Scrabble()
    : word1(7), word2(8)
{
    for (int i = 0; i < 7; i++)
        word1.add(Tile());
    for (int i = 0; i < 8; i++)
        word2.add(Tile());
}
// Places a clue letter in its requested board row and position.
void Scrabble::placeTile(char letter, int position, WordRow row)
{
    // Selects the board that the incoming clue belongs to.
    DynamicArray<Tile>& selected = (row == Word1) ? word1 : word2;
    if (position < 1 || position > selected.getSize())
        throw GameException("Invalid Scrabble board position.");
    int index = position - 1;
    if (selected[index].filled)
        throw GameException("The Scrabble position is already occupied.");
    selected[index].tileLetter = letter;
    selected[index].filled = true;
}
// Displays both word boards, marking filled and empty slots differently.
void Scrabble::display() const
{
    cout << "\033[96m\n========== SCRABBLE BOARD ==========\033[0m\n";
    cout << "\033[93mWORD 1: \033[0m";
    for (int i = 0; i < word1.getSize(); i++)
    {
        if (word1[i].filled)
            cout << "\033[92m[" << word1[i].tileLetter << "] \033[0m";
        else
            cout << "\033[90m[ ] \033[0m";
    }
    cout << "\nWORD 2: ";
    for (int i = 0; i < word2.getSize(); i++)
    {
        if (word2[i].filled)
            cout << "\033[92m[" << word2[i].tileLetter << "] \033[0m";
        else
            cout << "\033[90m[ ] \033[0m";
    }
    cout << "\033[96m\n====================================\033[0m\n";
}
// Returns true only when every slot in the selected word is filled.
bool Scrabble::isWordComplete(WordRow row) const
{
    const DynamicArray<Tile>& selected =
        (row == Word1) ? word1 : word2;
    for (int i = 0; i < selected.getSize(); i++)
    {
        if (!selected[i].filled)
            return false;
    }
    return true;
}
// Builds the word from board letters; returns empty if any slot is missing.
string Scrabble::getFormedWord(WordRow row) const
{
    const DynamicArray<Tile>& selected =
        (row == Word1) ? word1 : word2;
    string result = "";
    for (int i = 0; i < selected.getSize(); i++)
    {
        if (!selected[i].filled)
            return "";
        result += selected[i].tileLetter;
    }
    return result;
}
// Cottage location management.
// Starts the cottage location collection empty.
Cottage::Cottage()
    : locations()
{
}
void Cottage::addLocation(const Location& location)
{
    locations.add(location);
}
// Lists each cottage location and whether it has been searched.
void Cottage::displayLocations() const
{
    cout << "\033[96m========== COTTAGE LOCATIONS ==========\033[0m\n";
    for (int i = 0; i < locations.getSize(); i++)
    {
        cout << "\033[96m[" << i + 1 << "]\033[0m "
            << "\033[97m" << locations[i].locName << "\033[0m";
        if (locations[i].locSearchFlag)
            cout << "  \033[92m[SEARCHED]\033[0m";
        else
            cout << "  \033[93m[NOT SEARCHED]\033[0m";
        cout << '\n';
    }
    cout << "\033[96m=======================================\033[0m\n";
}
// Returns a location after validating its array index.
Location Cottage::getLocation(int index) const
{
    if (index < 0 || index >= locations.getSize())
        throw GameException("Invalid location selection.");
    return locations[index];
}
// Marks the chosen location as searched to track investigation progress.
void Cottage::markSearched(int index)
{
    if (index < 0 || index >= locations.getSize())
        throw GameException("Invalid location selection.");
    locations[index].locSearchFlag = true;
}
int Cottage::getLocationCount() const
{
    return locations.getSize();
}
// Reads and displays saved game records.
void LeaderBoard::display() const
{
    ifstream in("leader/scoreBoard.txt");
    if (!in)
    {
        cout << "\033[93m\nNo previous score records were found.\033[0m\n";
        return;
    }
    string line;
    cout << "\033[96m\n========== LEADER / SCORE BOARD ==========\033[0m\n";
    while (getline(in, line))
        cout << line << '\n';
    in.close();
}
// Appends the finished game and its date to the score file.
void LeaderBoard::save(
    const string& name,
    const string& result,
    int credibility,
    int turnsLeft,
    const string& culprit)
{
    ofstream out("leader/scoreBoard.txt", ios::app);
    if (!out)
        throw GameException(
            "Cannot open leader/scoreBoard.txt for writing.");
    // Gets the current date in DD-MM-YYYY format.
    time_t now = time(0);
    tm local{};
    if (localtime_s(&local, &now) != 0)
        throw GameException("Could not get the current date.");
    char dateBuffer[20];
    strftime(dateBuffer, sizeof(dateBuffer), "%d-%m-%Y", &local);

    out << name << " | "
        << result << " | "
        << credibility << " | "
        << turnsLeft << " | "
        << culprit << " | "
        << dateBuffer
        << '\n';
    out.close();
}
// Game engine singleton and core game management.
GameEngine* GameEngine::instance = 0;
// Sets initial engine state and default game settings.
GameEngine::GameEngine()
{
    state = Menu;
    detective = 0;
    cottage = 0;
    scrabble = 0;
    locationRack = 0;
    characterRack = 0;
    maxTurns = 25;
    startingCredibility = 100;
    wrongStepPenalty = 5;
    wrongWordPenalty = 10;
    word1Correct = false;
    word2Correct = false;
}
// Releases dynamically allocated game objects when the engine is destroyed.
GameEngine::~GameEngine()
{
    clearGame();
}
// Provides the single shared GameEngine instance (singleton access).
GameEngine& GameEngine::getInstance()
{
    if (instance == 0)
        instance = new GameEngine();
    return *instance;
}
// Deletes old game objects and resets their pointers before a new game.
void GameEngine::clearGame()
{
    delete detective;
    delete cottage;
    delete scrabble;
    delete locationRack;
    delete characterRack;
    detective = 0;
    cottage = 0;
    scrabble = 0;
    locationRack = 0;
    characterRack = 0;
}
// Loads game settings from rules.txt.
// Reads settings and falls back to defaults if the file is missing or invalid.
void GameEngine::loadRules()
{
    ifstream in("rules.txt");
    if (!in)
    {
        cout << "\nrules.txt not found. Manual defaults will be used.\n";
        maxTurns = 25;
        startingCredibility = 100;
        wrongStepPenalty = 5;
        wrongWordPenalty = 10;
        return;
    }
    int newTurns = 25;
    int newCredibility = 100;
    int newWrongTurn = 5;
    int newWrongWord = 10;
    string line;
    bool valid = true;
    while (getline(in, line))
    {
        string parts[2];
        if (splitLine(line, parts, 2) != 2)
            continue;
        string key = upperText(trimText(parts[0]));
        int value = toNumber(trimText(parts[1]), -1);
        if (key == "MAX_TURNS")
            newTurns = value;
        else if (key == "STARTING_CREDIBILITY")
            newCredibility = value;
        else if (key == "EVERY_WRONG_TURN")
            newWrongTurn = (value < 0) ? -value : value;
        else if (key == "EVERY_WRONG_WORD")
            newWrongWord = (value < 0) ? -value : value;
    }
    in.close();
    if (newTurns <= 0 || newCredibility <= 0 ||
        newWrongTurn < 0 || newWrongWord < 0)
        valid = false;
    if (!valid)
    {
        cout << "\nInvalid rules.txt. Manual defaults will be used.\n";
        maxTurns = 25;
        startingCredibility = 100;
        wrongStepPenalty = 5;
        wrongWordPenalty = 10;
        return;
    }
    maxTurns = newTurns;
    startingCredibility = newCredibility;
    wrongStepPenalty = newWrongTurn;
    wrongWordPenalty = newWrongWord;
}
// Loads secret-word profiles from clue.txt.
// Loads role-specific secret words and validates their required lengths.
void GameEngine::loadProfiles()
{
    ifstream in("clue.txt");
    if (!in)
        throw GameException("clue.txt was not found.");
    profiles = DynamicArray<Profile>();
    string line;
    getline(in, line);
    while (getline(in, line))
    {
        if (trimText(line).length() == 0)
            continue;
        string parts[3];
        if (splitLine(line, parts, 3) != 3)
            throw GameException("Invalid row in clue.txt.");
        Profile profile;
        profile.role = trimText(parts[0]);
        profile.word1 = upperText(trimText(parts[1]));
        profile.word2 = upperText(trimText(parts[2]));
        if (profile.word1.length() != 7 ||
            profile.word2.length() != 8)
            throw GameException("A clue profile has incorrect word lengths.");
        profiles.add(profile);
    }
    in.close();
    if (profiles.getSize() != 7)
        throw GameException("clue.txt must contain seven role profiles.");
}
// Loads suspects and selects the culprit.
// Loads the people, randomly selects a culprit and retrieves their word profile.
void GameEngine::loadCharacters()
{
    ifstream in("characters.txt");
    if (!in)
        throw GameException("characters.txt was not found.");
    people = DynamicArray<PersonData>();
    string line;
    getline(in, line);
    while (getline(in, line))
    {
        if (trimText(line).length() == 0)
            continue;
        string parts[12];
        if (splitLine(line, parts, 12) != 12)
            throw GameException("Invalid row in characters.txt.");
        PersonData person;
        person.name = trimText(parts[0]);
        person.role = trimText(parts[1]);
        person.nationality = trimText(parts[2]);
        person.position = toNumber(trimText(parts[3]), -1);
        person.letter = ' ';
        person.interviewed = false;
        person.isCulprit = false;
        if (person.name.length() == 0 ||
            person.position < 1 || person.position > 8)
            throw GameException("Invalid character information.");
        people.add(person);
    }
    in.close();
    if (people.getSize() != 7 && people.getSize() != 8)
        throw GameException(
            "characters.txt must contain seven suspects, "
            "or seven suspects plus the business owner.");
    int suspectIndexes[8];
    int suspectCount = 0;
    for (int i = 0; i < people.getSize(); i++)
    {
        if (!sameText(people[i].role, "Business_Owner") &&
            !sameText(people[i].role, "Victim"))
        {
            suspectIndexes[suspectCount++] = i;
        }
    }
    if (suspectCount != 7)
        throw GameException("Exactly seven suspects are required.");
    // Randomly chooses one of the seven suspect indices.
    int selected = rand() % suspectCount;
    int culpritIndex = suspectIndexes[selected];
    people[culpritIndex].isCulprit = true;
    culpritRole = people[culpritIndex].role;
    culpritName = people[culpritIndex].name;
    // The culprit role determines which clue columns are read.
    int column = roleColumn(culpritRole);
    if (column < 0)
        throw GameException("Unknown culprit role in characters.txt.");
    in.open("characters.txt");
    if (!in)
        throw GameException("Cannot reopen characters.txt.");
    getline(in, line);
    int dataIndex = 0;
    while (getline(in, line) && dataIndex < people.getSize())
    {
        if (trimText(line).length() == 0)
            continue;
        string parts[12];
        splitLine(line, parts, 12);
        people[dataIndex].letter =
            trimText(parts[4 + column])[0];
        dataIndex++;
    }
    in.close();
    bool found = false;
    for (int i = 0; i < profiles.getSize(); i++)
    {
        if (sameText(profiles[i].role, culpritRole))
        {
            correctWord1 = profiles[i].word1;
            correctWord2 = profiles[i].word2;
            found = true;
            break;
        }
    }
    if (!found)
        throw GameException("No clue profile matches the culprit's role.");
}
// Loads the cottage locations and their clues.
// Loads seven cottage locations and the culprit-specific location letters.
void GameEngine::loadLocations()
{
    ifstream in("locations.txt");
    if (!in)
        throw GameException("locations.txt was not found.");
    cottage = new Cottage();
    string line;
    getline(in, line);
    int column = roleColumn(culpritRole);
    if (column < 0)
        throw GameException("Invalid culprit role for location clues.");
    while (getline(in, line))
    {
        if (trimText(line).length() == 0)
            continue;
        string parts[9];
        if (splitLine(line, parts, 9) != 9)
            throw GameException("Invalid row in locations.txt.");
        Location location;
        location.locName = trimText(parts[0]);
        location.boardPosLoc = toNumber(trimText(parts[1]), -1);
        location.locRow = Word1;
        location.locSearchFlag = false;
        location.letterClueLoc = trimText(parts[2 + column])[0];
        if (location.locName.length() == 0 ||
            location.boardPosLoc < 1 ||
            location.boardPosLoc > 7)
            throw GameException("Invalid location information.");
        cottage->addLocation(location);
    }
    in.close();
    if (cottage->getLocationCount() != 7)
        throw GameException("locations.txt must contain seven locations.");
}
// Keeps asking until the entered menu choice falls within the allowed range.
int GameEngine::readChoice(int minimum, int maximum) const
{
    string input;
    while (true)
    {
        cout << "\nEnter your choice: ";
        getline(cin, input);
        input = trimText(input);
        int value = toNumber(input, -1);
        if (value >= minimum && value <= maximum)
            return value;
        cout << "Invalid choice. Please enter "
            << minimum << " to " << maximum << ".\n";
    }
}
// Accepts a non-empty single-word name while rejecting spaces.
string GameEngine::readNonEmptyLine(const string& prompt) const
{
    string value;
    while (true)
    {
        cout << prompt;
        getline(cin, value);
        value = trimText(value);
        if (value.length() == 0)
        {
            cout << "Input cannot be empty.\n";
            continue;
        }
        bool valid = true;
        for (int i = 0; i < (int)value.length(); i++)
        {
            if (value[i] == ' ')
                valid = false;
        }
        if (!valid)
        {
            cout << "Use one name without spaces. "
                << "Underscores and dots are allowed.\n";
            continue;
        }
        return value;
    }
}
// Produces the current date in DD-MM-YYYY format.
string GameEngine::getDate() const
{
    time_t now = time(0);
    tm local;
    if (localtime_s(&local, &now) != 0)
        return "Unknown";
    string date = "";
    int day = local.tm_mday;
    int month = local.tm_mon + 1;
    int year = local.tm_year + 1900;
    date += (char)('0' + day / 10);
    date += (char)('0' + day % 10);
    date += "-";
    date += (char)('0' + month / 10);
    date += (char)('0' + month % 10);
    date += "-";
    date += (char)('0' + (year / 1000) % 10);
    date += (char)('0' + (year / 100) % 10);
    date += (char)('0' + (year / 10) % 10);
    date += (char)('0' + year % 10);
    return date;
}
// Counts an action as a turn when a detective object exists.
void GameEngine::updateTurn()
{
    if (detective != 0)
        detective->setTurns(detective->getTurns() + 1);
}
// Applies the configured penalty and prevents credibility going below zero.
void GameEngine::applyWrongStep()
{
    if (detective == 0)
        return;
    detective->setCredibility(
        detective->getCredibility() - wrongStepPenalty);
    if (detective->getCredibility() < 0)
        detective->setCredibility(0);
}
// Ends the game if credibility is depleted or the turn limit is reached.
void GameEngine::checkGameOver()
{
    if (detective == 0)
        return;
    if (detective->getCredibility() <= 0 ||
        detective->getTurns() >= maxTurns)
    {
        finishGame("LOSE");
        state = Lost;
    }
}
// Sets up a fresh game.
// Clears old data, loads files and initializes all objects for a new round.
void GameEngine::startNewGame()
{
    clearGame();
    people = DynamicArray<PersonData>();
    profiles = DynamicArray<Profile>();
    word1Correct = false;
    word2Correct = false;
    loadRules();
    srand((unsigned int)time(0));
    loadProfiles();
    loadCharacters();
    loadLocations();
    string detectiveName =
        readNonEmptyLine("\nEnter your detective name: ");
    detective = new Detective(detectiveName, startingCredibility);
    scrabble = new Scrabble();
    locationRack = new TileRack(7);
    characterRack = new TileRack(8);
    cout << "\033[96m\n========================================\033[0m\n";
    cout << "\033[95m          THE LOCKER HEIST\033[0m\n";
    cout << "========================================\n";
    cout << "\033[93mA valuable locker has been robbed.\033[0m\n";
    cout << "\033[96mInvestigate the cottage, interview people,\033[0m\n";
    cout << "\033[96mform the two secret words and identify the culprit.\033[0m\n";
    cout << "\nYour investigation has begun, "
        << detectiveName << ".\n";
    cout << "\033[92m\nThe suspected role is hidden until both words are solved.\033[0m\n";
    state = Playing;
    gameMenu();
}
// Searches a selected cottage location.
void GameEngine::visitLocation()
{
    if (cottage == 0)
        return;
    cottage->displayLocations();
    cout << "\nSelect a location (1-7), or 0 to return: ";
    int choice = readChoice(0, cottage->getLocationCount());
    if (choice == 0)
        return;
    int index = choice - 1;
    Location location = cottage->getLocation(index);
    if (location.locSearchFlag)
    {
        cout << "\nThis location has already been searched.\n";
        cout << "Search it again? (1 = Yes, 0 = No): ";
        int again = readChoice(0, 1);
        if (again == 0)
            return;
        updateTurn();
        cout << "The clue is " << location.letterClueLoc
            << " at Word 1 position "
            << location.boardPosLoc << ".\n";
        checkGameOver();
        return;
    }
    updateTurn();
    try
    {
        Clue clue;
        clue.clueLetter = location.letterClueLoc;
        clue.cluePosition = location.boardPosLoc;
        clue.clueRow = Word1;
        scrabble->placeTile(
            clue.clueLetter, clue.cluePosition, Word1);
        locationRack->addTile(clue);
        cottage->markSearched(index);
        cout << "\nYou searched " << location.locName << ".\n";
        cout << "Collected letter: " << clue.clueLetter << '\n';
        cout << "Word 1 position: " << clue.cluePosition << '\n';
    }
    catch (const GameException& error)
    {
        cout << error.getMessage() << '\n';
        applyWrongStep();
    }
    checkGameOver();
}
// Interviews a selected person and collects a clue.
void GameEngine::interviewPerson()
{
    cout << "\033[96m\n========== PEOPLE IN THE COTTAGE ==========\033[0m\n";
    for (int i = 0; i < people.getSize(); i++)
    {
        cout << "\033[96m[" << i + 1 << "]\033[0m "
            << "\033[97m" << people[i].name << "\033[0m"
            << "  \033[95m- " << people[i].role << "\033[0m";
        if (people[i].interviewed)
            cout << "  \033[92m[INTERVIEWED]\033[0m";
        else
            cout << "  \033[93m[NOT INTERVIEWED]\033[0m";
        cout << '\n';
    }
    cout << "\033[96m===========================================\033[0m\n";
    cout << "\nSelect a person (1-"
        << people.getSize() << "), or 0 to return: ";
    int choice = readChoice(0, people.getSize());
    if (choice == 0)
        return;
    int index = choice - 1;
    PersonData& person = people[index];
    if (person.interviewed)
    {
        cout << "\nThis person has already been interviewed.\n";
        cout << "Interview again? (1 = Yes, 0 = No): ";
        int again = readChoice(0, 1);
        if (again == 0)
            return;
        updateTurn();
        cout << "The clue is " << person.letter
            << " at Word 2 position "
            << person.position << ".\n";
        checkGameOver();
        return;
    }
    // Different character categories require different credibility levels.
    int requiredCredibility = 0;
    if (sameText(person.role, "Business_Owner") ||
        sameText(person.role, "Victim"))
        requiredCredibility = 80;
    else if (sameText(person.role, "Partner_1") ||
        sameText(person.role, "Partner_2"))
        requiredCredibility = 50;
    else if (sameText(person.role, "PA"))
        requiredCredibility = 35;
    else if (sameText(person.role, "Child"))
        requiredCredibility = 75;
    if (detective->getCredibility() < requiredCredibility)
    {
        cout << "\nYour credibility is too low to interview this person.\n";
        cout << "Required credibility: "
            << requiredCredibility << '\n';
        return;
    }
    updateTurn();
    try
    {
        Clue clue;
        clue.clueLetter = person.letter;
        clue.cluePosition = person.position;
        clue.clueRow = Word2;
        scrabble->placeTile(
            clue.clueLetter, clue.cluePosition, Word2);
        characterRack->addTile(clue);
        person.interviewed = true;
        cout << "\nInterview completed with "
            << person.name << ".\n";
        cout << "Collected letter: " << clue.clueLetter << '\n';
        cout << "Word 2 position: " << clue.cluePosition << '\n';
    }
    catch (const GameException& error)
    {
        cout << error.getMessage() << '\n';
        applyWrongStep();
    }
    checkGameOver();
}
// Checks the player's attempts to form both secret words.
// Checks player guesses once each secret-word board is fully filled.
void GameEngine::formWord()
{
    cout << "\n========== FORM A WORD ==========\n";
    if (scrabble->isWordComplete(Word1) && !word1Correct)
    {
        cout << "\nWord 1 board is complete.\n";
        cout << "Enter the seven-letter word: ";
        string answer;
        getline(cin, answer);
        answer = upperText(trimText(answer));
        updateTurn();
        if (answer == correctWord1)
        {
            word1Correct = true;
            cout << "\nCorrect! Word 1 has been solved.\n";
        }
        else
        {
            detective->setCredibility(
                detective->getCredibility() - wrongWordPenalty);
            if (detective->getCredibility() < 0)
                detective->setCredibility(0);
            cout << "\nIncorrect word. Credibility reduced by "
                << wrongWordPenalty << ".\n";
        }
    }
    else if (word1Correct)
        cout << "\nWord 1 has already been solved.\n";
    else
        cout << "\nWord 1 is not complete yet.\n";
    if (detective->getCredibility() <= 0 ||
        detective->getTurns() >= maxTurns)
    {
        checkGameOver();
        return;
    }
    if (scrabble->isWordComplete(Word2) && !word2Correct)
    {
        cout << "\nWord 2 board is complete.\n";
        cout << "Enter the eight-letter word: ";
        string answer;
        getline(cin, answer);
        answer = upperText(trimText(answer));
        updateTurn();
        if (answer == correctWord2)
        {
            word2Correct = true;
            cout << "\nCorrect! Word 2 has been solved.\n";
        }
        else
        {
            detective->setCredibility(
                detective->getCredibility() - wrongWordPenalty);
            if (detective->getCredibility() < 0)
                detective->setCredibility(0);
            cout << "\nIncorrect word. Credibility reduced by "
                << wrongWordPenalty << ".\n";
        }
    }
    else if (word2Correct)
        cout << "\nWord 2 has already been solved.\n";
    else
        cout << "\nWord 2 is not complete yet.\n";
    if (word1Correct && word2Correct)
    {
        cout << "\033[96m\n========================================\033[0m\n";
        cout << "       BOTH WORDS SOLVED!\n";
        cout << "========================================\n";
        cout << "The culprit's role is: " << culpritRole << '\n';
        cout << "The culprit's name is: " << culpritName << '\n';
    }
    checkGameOver();
}
// Handles the player's final accusation.
// Allows a final accusation only after both secret words are solved.
void GameEngine::accuseSuspect()
{
    if (!word1Correct || !word2Correct)
    {
        cout << "\nYou must solve both secret words before accusing anyone.\n";
        return;
    }
    cout << "\n========== ACCUSE A SUSPECT ==========\n";
    for (int i = 0; i < people.getSize(); i++)
    {
        if (!sameText(people[i].role, "Business_Owner") &&
            !sameText(people[i].role, "Victim"))
        {
            cout << "[" << i + 1 << "] "
                << people[i].name << " - "
                << people[i].role << '\n';
        }
    }
    cout << "\nEnter the number of the person you accuse: ";
    int choice = readChoice(1, people.getSize());
    PersonData& accused = people[choice - 1];
    if (sameText(accused.role, "Business_Owner") ||
        sameText(accused.role, "Victim"))
    {
        cout << "\nThe business owner is the victim, not a suspect.\n";
        updateTurn();
        applyWrongStep();
        checkGameOver();
        return;
    }
    updateTurn();
    if (accused.isCulprit)
    {
        cout << "\nCORRECT ACCUSATION!\n";
        finishGame("WIN");
        state = Won;
    }
    else
    {
        cout << "\nIncorrect accusation.\n";
        applyWrongStep();
        checkGameOver();
    }
}
// Prints the contents of the about file when it is available.
void GameEngine::displayAbout() const
{
    ifstream in("about.txt");
    if (!in)
    {
        cout << "\nabout.txt was not found.\n";
        return;
    }
    string line;
    cout << "\n========== ABOUT THE GAME ==========\n";
    while (getline(in, line))
        cout << line << '\n';
    in.close();
}
// Prints the rules file or displays the built-in default rules.
void GameEngine::displayRules() const
{
    ifstream in("rules.txt");
    if (!in)
    {
        cout << "\nRules file not found. Default rules:\n";
        cout << "Maximum Turns: 25\n";
        cout << "Starting Credibility: 100\n";
        cout << "Wrong Step Penalty: -5\n";
        cout << "Wrong Word Penalty: -10\n";
        cout << "Lose at zero credibility or exhausted turns.\n";
        return;
    }
    string line;
    cout << "\n========== GAME RULES ==========\n";
    while (getline(in, line))
        cout << line << '\n';
    in.close();
}
// Displays results and saves the completed game.
void GameEngine::finishGame(const string& result)
{
    // Remaining turns are calculated from the configured turn limit.
    int turnsLeft = maxTurns - detective->getTurns();
    if (turnsLeft < 0)
        turnsLeft = 0;
    cout << "\033[96m\n========================================\033[0m\n";
    cout << "             GAME " << result << '\n';
    cout << "========================================\n";
    cout << "\033[96mDetective: \033[0m" << detective->getName() << '\n';
    cout << "Culprit: " << culpritName << '\n';
    cout << "Culprit Role: " << culpritRole << '\n';
    cout << "Credibility Left: "
        << detective->getCredibility() << '\n';
    cout << "\033[96mTurns Used: \033[0m" << detective->getTurns() << '\n';
    cout << "Turns Left: " << turnsLeft << '\n';
    leaderboard.save(
        detective->getName(),
        result,
        detective->getCredibility(),
        turnsLeft,
        culpritRole);
}
// Main menu for actions during an active game.
// Runs the action menu until the active game reaches a final state.
void GameEngine::gameMenu()
{
    while (state == Playing)
    {
        cout << "\033[95m\n\n========== THE LOCKER HEIST ==========\033[0m\n";
        cout << "\033[96mDetective: \033[0m" << detective->getName() << '\n';
        cout << "\033[93mCredibility: \033[0m" << detective->getCredibility() << '\n';
        cout << "\033[96mTurns Used: \033[0m" << detective->getTurns()
            << " / " << maxTurns << '\n';
        cout << "\033[96m\n1. Visit a Location\033[0m\n";
        cout << "\033[96m2. Interview a Person\033[0m\n";
        cout << "\033[96m3. View Scrabble Board\033[0m\n";
        cout << "\033[96m4. Form a Word\033[0m\n";
        cout << "\033[96m5. Accuse a Suspect\033[0m\n";
        cout << "\033[91m6. Quit Game\033[0m\n";
        int choice = readChoice(1, 6);
        switch (choice)
        {
        case 1:
            visitLocation();
            break;
        case 2:
            interviewPerson();
            break;
        case 3:
            scrabble->display();
            cout << "\nLocation rack: ";
            locationRack->display();
            cout << "Character rack: ";
            characterRack->display();
            break;
        case 4:
            formWord();
            break;
        case 5:
            accuseSuspect();
            break;
        case 6:
            updateTurn();
            finishGame("LOSE");
            state = Lost;
            break;
        }
        if (state == Playing)
        {
            cout << "\033[93m\nCredibility remaining: \033[0m"
                << detective->getCredibility() << '\n';
            cout << "\033[96mTurns remaining: \033[0m"
                << maxTurns - detective->getTurns() << '\n';
        }
    }
}
// Main application menu loop.
// Controls the main menu and dispatches each menu option.
void GameEngine::run()
{
    while (state != Exit)
    {
        cout << "\033[96m\n========================================\033[0m\n";
        cout << "\033[95m             THE LOCKER HEIST\033[0m\n";
        cout << "========================================\n";
        cout << "\033[92m1. New Game\033[0m\n";
        cout << "\033[93m2. Leader / Score Board\033[0m\n";
        cout << "\033[96m3. About\033[0m\n";
        cout << "\033[96m4. Rules\033[0m\n";
        cout << "\033[91m5. Exit\033[0m\n";
        int choice = readChoice(1, 5);
        switch (choice)
        {
        case NewGame:
            state = Playing;
            startNewGame();
            break;
        case LeaderBoardChoice:
            leaderboard.display();
            break;
        case About:
            displayAbout();
            break;
        case Rules:
            displayRules();
            break;
        case ExitGame:
            state = Exit;
            cout << "\033[95m\nThank you for playing The Locker Heist.\033[0m\n";
            break;
        }
    }
}




