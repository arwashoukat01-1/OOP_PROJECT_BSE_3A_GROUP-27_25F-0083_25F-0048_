// THE LOCKER HEIST - implementation file.
// This file defines the functions declared in heist.h.
// It utilizes file handling, inheritance, polymorphism, templates and dynamic memory.

#include "heist.h"

// Helper function: separates a text-file line using the | delimiter.
static int splitLine(const string& line, string parts[], int maximum)
{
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

// Helper function: converts a numeric string into an integer.
static int toNumber(const string& value, int fallback)
{
    if (value.length() == 0)
        return fallback;

    int result = 0;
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

// Helper function: removes spaces from the beginning and end of text.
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

// Helper function: changes a word to uppercase for comparison.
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

// Helper function: maps a culprit role to its column in the data files.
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

// Helper function: compares role names without case sensitivity.
static bool sameText(const string& first, const string& second)
{
    return upperText(trimText(first)) == upperText(trimText(second));
}

// ================= TILE AND EXCEPTION =================

// Initializes a tile as empty.
Tile::Tile()
{
    tileLetter = ' ';
    filled = false;
}

// Compares two tiles by their letters.
bool Tile::operator==(const Tile& other) const
{
    return tileLetter == other.tileLetter;
}

// Stores a location's default values.
Location::Location()
{
    locName = "";
    letterClueLoc = ' ';
    boardPosLoc = 0;
    locRow = Word1;
    locSearchFlag = false;
}

// Stores the error message raised by the game.
GameException::GameException(string msg)
{
    message = "HEIST ERROR: " + msg;
}

// Returns the stored error message.
string GameException::getMessage() const
{
    return message;
}

// ================= CHARACTER HIERARCHY =================

// Initializes the common information of a character.
Character::Character(string name, string role, string nation)
{
    characterName = name;
    characterRole = role;
    nationality = nation;
    isCulprit = false;
}

// Provides a virtual destructor for safe inheritance.
Character::~Character()
{
}

// Returns the character's name.
string Character::getName() const
{
    return characterName;
}

// Returns the character's role.
string Character::getRole() const
{
    return characterRole;
}

// Returns the character's nationality.
string Character::getNationality() const
{
    return nationality;
}

// Returns whether the character is the culprit.
bool Character::getIsCulprit() const
{
    return isCulprit;
}

// Updates the culprit status.
void Character::setIsCulprit(bool value)
{
    isCulprit = value;
}

// Initializes the business owner.
Victim::Victim(string name, string nation)
    : Character(name, "Business_Owner", nation)
{
}

// Displays the business owner's information.
void Victim::display() const
{
    cout << characterName << " - Business Owner - "
        << nationality << '\n';
}

// Initializes the detective with starting credibility.
Detective::Detective(string name, int startingCredibility)
    : Character(name, "Detective", "Private Investigator")
{
    credibility = startingCredibility;
    turns = 0;
}

// Displays the detective's current status.
void Detective::display() const
{
    cout << "\nDetective: " << characterName
        << "\nCredibility: " << credibility
        << "\nTurns Used: " << turns << '\n';
}

// Returns current credibility.
int Detective::getCredibility() const
{
    return credibility;
}

// Returns the number of turns used.
int Detective::getTurns() const
{
    return turns;
}

// Updates credibility.
void Detective::setCredibility(int value)
{
    credibility = value;
}

// Updates the turn counter.
void Detective::setTurns(int value)
{
    turns = value;
}

// Initializes a suspect.
Suspect::Suspect(string name, string role, string nation)
    : Character(name, role, nation)
{
}

// Displays suspect information.
void Suspect::display() const
{
    cout << characterName << " - " << characterRole
        << " - " << nationality << '\n';
}

// Initializes a business relation using virtual inheritance.
BusinessRelations::BusinessRelations(
    string name, string role, string nation)
    : Suspect(name, role, nation)
{
}

// Initializes a close relation using virtual inheritance.
CloseRelations::CloseRelations(
    string name, string role, string nation)
    : Suspect(name, role, nation)
{
}

// Initializes a household staff member.
HouseHelp::HouseHelp(string name, string role, string nation)
    : Suspect(name, role, nation)
{
}

// Initializes a business partner.
Partner::Partner(string name, string role, string nation)
    : Suspect(name, role, nation),
    BusinessRelations(name, role, nation)
{
}

// Initializes the PA and the shared virtual Suspect base.
PA::PA(string name, string nation)
    : Suspect(name, "PA", nation),
    BusinessRelations(name, "PA", nation),
    CloseRelations(name, "PA", nation)
{
}

// ================= TILE RACK =================

// Creates a rack with the requested capacity.
TileRack::TileRack(int size)
    : clues(), capacity(size)
{
}

// Adds a clue to the rack.
void TileRack::addTile(const Clue& clue)
{
    if (clues.getSize() >= capacity)
        throw GameException("The clue rack is full.");

    clues.add(clue);
}

// Displays all collected clue letters and their positions.
void TileRack::display() const
{
    if (clues.isEmpty())
    {
        cout << "(No letters collected)\n";
        return;
    }

    for (int i = 0; i < clues.getSize(); i++)
    {
        cout << clues[i].clueLetter
            << " @ position "
            << clues[i].cluePosition << "   ";
    }

    cout << '\n';
}

// Returns the number of clues in the rack.
int TileRack::getSize() const
{
    return clues.getSize();
}

// Combines two racks into a new rack.
TileRack TileRack::operator+(const TileRack& other) const
{
    TileRack combined(clues.getSize() + other.clues.getSize() + 1);

    for (int i = 0; i < clues.getSize(); i++)
        combined.addTile(clues[i]);

    for (int i = 0; i < other.clues.getSize(); i++)
        combined.addTile(other.clues[i]);

    return combined;
}

// Supports displaying a rack through the insertion operator.
ostream& operator<<(ostream& out, const TileRack& rack)
{
    for (int i = 0; i < rack.clues.getSize(); i++)
    {
        out << rack.clues[i].clueLetter
            << "@" << rack.clues[i].cluePosition << " ";
    }

    return out;
}

// ================= SCRABBLE BOARD =================

// Creates seven Word 1 slots and eight Word 2 slots.
Scrabble::Scrabble()
    : word1(7), word2(8)
{
    for (int i = 0; i < 7; i++)
        word1.add(Tile());

    for (int i = 0; i < 8; i++)
        word2.add(Tile());
}

// Places a letter at the requested board position.
void Scrabble::placeTile(char letter, int position, WordRow row)
{
    DynamicArray<Tile>& selected = (row == Word1) ? word1 : word2;

    if (position < 1 || position > selected.getSize())
        throw GameException("Invalid Scrabble board position.");

    int index = position - 1;

    if (selected[index].filled)
        throw GameException("The Scrabble position is already occupied.");

    selected[index].tileLetter = letter;
    selected[index].filled = true;
}

// Displays both rows of the Scrabble board.
void Scrabble::display() const
{
    cout << "\n========== SCRABBLE BOARD ==========\n";

    cout << "WORD 1: ";
    for (int i = 0; i < word1.getSize(); i++)
    {
        if (word1[i].filled)
            cout << "[" << word1[i].tileLetter << "] ";
        else
            cout << "[ ] ";
    }

    cout << "\nWORD 2: ";
    for (int i = 0; i < word2.getSize(); i++)
    {
        if (word2[i].filled)
            cout << "[" << word2[i].tileLetter << "] ";
        else
            cout << "[ ] ";
    }

    cout << "\n====================================\n";
}

// Checks whether every slot in a row is occupied.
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

// Returns the letters currently placed in a row.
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

// ================= COTTAGE =================

// Initializes the cottage location collection.
Cottage::Cottage()
    : locations()
{
}

// Adds a location to the cottage.
void Cottage::addLocation(const Location& location)
{
    locations.add(location);
}

// Displays every location and its search status.
void Cottage::displayLocations() const
{
    for (int i = 0; i < locations.getSize(); i++)
    {
        cout << "[" << i + 1 << "] "
            << locations[i].locName;

        if (locations[i].locSearchFlag)
            cout << " - Searched";
        else
            cout << " - Not Searched";

        cout << '\n';
    }
}

// Returns a copy of a selected location.
Location Cottage::getLocation(int index) const
{
    if (index < 0 || index >= locations.getSize())
        throw GameException("Invalid location selection.");

    return locations[index];
}

// Marks a location as searched.
void Cottage::markSearched(int index)
{
    if (index < 0 || index >= locations.getSize())
        throw GameException("Invalid location selection.");

    locations[index].locSearchFlag = true;
}

// Returns the number of cottage locations.
int Cottage::getLocationCount() const
{
    return locations.getSize();
}

// ================= LEADERBOARD =================

// Displays previously saved game results.
void LeaderBoard::display() const
{
    ifstream in("leader/scoreBoard.txt");

    if (!in)
    {
        cout << "\nNo previous score records were found.\n";
        return;
    }

    string line;
    cout << "\n========== LEADER / SCORE BOARD ==========\n";

    while (getline(in, line))
        cout << line << '\n';

    in.close();
}

// Appends the latest game result to the scoreboard.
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

    out << name << " | "
        << result << " | "
        << credibility << " | "
        << turnsLeft << " | "
        << culprit << " | "
        << GameEngine::getInstance().getDate()
        << '\n';

    out.close();
}

// ================= GAME ENGINE =================

GameEngine* GameEngine::instance = 0;

// Creates the single GameEngine instance.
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

// Releases objects owned by the GameEngine.
GameEngine::~GameEngine()
{
    clearGame();
}

// Returns the single GameEngine instance.
GameEngine& GameEngine::getInstance()
{
    if (instance == 0)
        instance = new GameEngine();

    return *instance;
}

// Deletes the dynamically allocated game objects.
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

// Reads the game rules or keeps the manual defaults.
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

// Loads all role profiles and their two secret words.
void GameEngine::loadProfiles()
{
    ifstream in("clue.txt");

    if (!in)
        throw GameException("clue.txt was not found.");

    profiles = DynamicArray<Profile>();

    string line;
    getline(in, line); // Skip the heading.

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

// Loads the people and selects one of the seven suspects randomly.
void GameEngine::loadCharacters()
{
    ifstream in("characters.txt");

    if (!in)
        throw GameException("characters.txt was not found.");

    people = DynamicArray<PersonData>();

    string line;
    getline(in, line); // Skip the heading.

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

    // The victim is not included in the random culprit selection.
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

    int selected = rand() % suspectCount;
    int culpritIndex = suspectIndexes[selected];

    people[culpritIndex].isCulprit = true;
    culpritRole = people[culpritIndex].role;
    culpritName = people[culpritIndex].name;

    int column = roleColumn(culpritRole);

    if (column < 0)
        throw GameException("Unknown culprit role in characters.txt.");

    // Read the selected culprit's letter column for every person.
    // The seven role columns begin at index 4 in the file.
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

    // Find the word profile matching the selected culprit's role.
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

// Loads the seven cottage locations and their clue letters.
void GameEngine::loadLocations()
{
    ifstream in("locations.txt");

    if (!in)
        throw GameException("locations.txt was not found.");

    cottage = new Cottage();

    string line;
    getline(in, line); // Skip the heading.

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

// Reads a menu choice without using additional libraries.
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

// Reads a non-empty line from the player.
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
// Increases the turn counter after an action.
void GameEngine::updateTurn()
{
    if (detective != 0)
        detective->setTurns(detective->getTurns() + 1);
}

// Applies the penalty for an incorrect action.
void GameEngine::applyWrongStep()
{
    if (detective == 0)
        return;

    detective->setCredibility(
        detective->getCredibility() - wrongStepPenalty);

    if (detective->getCredibility() < 0)
        detective->setCredibility(0);
}

// Checks whether the detective has exhausted the game resources.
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

// Starts a fresh game and initializes its objects.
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

    cout << "\n========================================\n";
    cout << "          THE LOCKER HEIST\n";
    cout << "========================================\n";
    cout << "A valuable locker has been robbed.\n";
    cout << "Investigate the cottage, interview people,\n";
    cout << "form the two secret words and identify the culprit.\n";
    cout << "\nYour investigation has begun, "
        << detectiveName << ".\n";

    cout << "\nThe suspected role is hidden until both words are solved.\n";

    state = Playing;
    gameMenu();
}

// Visits one of the seven cottage locations.
void GameEngine::visitLocation()
{
    if (cottage == 0)
        return;

    cout << "\n========== COTTAGE LOCATIONS ==========\n";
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

// Interviews a character and collects their clue.
void GameEngine::interviewPerson()
{
    cout << "\n========== PEOPLE IN THE COTTAGE ==========\n";

    for (int i = 0; i < people.getSize(); i++)
    {
        cout << "[" << i + 1 << "] "
            << people[i].name << " - "
            << people[i].role;

        if (people[i].interviewed)
            cout << " - Interviewed";
        else
            cout << " - Not Interviewed";

        cout << '\n';
    }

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

    // Credibility requirements are access restrictions, not penalties.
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

// Allows the detective to enter and verify the two secret words.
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
        cout << "\n========================================\n";
        cout << "       BOTH WORDS SOLVED!\n";
        cout << "========================================\n";
        cout << "The culprit's role is: " << culpritRole << '\n';
        cout << "The culprit's name is: " << culpritName << '\n';
    }

    checkGameOver();
}

// Lets the detective accuse a suspect after solving both words.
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

// Displays information loaded from about.txt.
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

// Displays rules from rules.txt.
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

// Displays the final game result and saves it.
void GameEngine::finishGame(const string& result)
{
    int turnsLeft = maxTurns - detective->getTurns();

    if (turnsLeft < 0)
        turnsLeft = 0;

    cout << "\n========================================\n";
    cout << "             GAME " << result << '\n';
    cout << "========================================\n";

    cout << "Detective: " << detective->getName() << '\n';
    cout << "Culprit: " << culpritName << '\n';
    cout << "Culprit Role: " << culpritRole << '\n';
    cout << "Credibility Left: "
        << detective->getCredibility() << '\n';
    cout << "Turns Used: " << detective->getTurns() << '\n';
    cout << "Turns Left: " << turnsLeft << '\n';

    leaderboard.save(
        detective->getName(),
        result,
        detective->getCredibility(),
        turnsLeft,
        culpritRole);
}

// Displays the in-game menu and processes the detective's actions.
void GameEngine::gameMenu()
{
    while (state == Playing)
    {
        cout << "\n\n========== THE LOCKER HEIST ==========\n";
        cout << "Detective: " << detective->getName() << '\n';
        cout << "Credibility: " << detective->getCredibility() << '\n';
        cout << "Turns Used: " << detective->getTurns()
            << " / " << maxTurns << '\n';

        cout << "\n1. Visit a Location\n";
        cout << "2. Interview a Person\n";
        cout << "3. View Scrabble Board\n";
        cout << "4. Form a Word\n";
        cout << "5. Accuse a Suspect\n";
        cout << "6. Quit Game\n";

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
            // Viewing the board does not consume a turn.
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
            cout << "\nCredibility remaining: "
                << detective->getCredibility() << '\n';

            cout << "Turns remaining: "
                << maxTurns - detective->getTurns() << '\n';
        }
    }
}

// Runs the main menu of the game.
void GameEngine::run()
{
    while (state != Exit)
    {
        cout << "\n========================================\n";
        cout << "             THE LOCKER HEIST\n";
        cout << "========================================\n";
        cout << "1. New Game\n";
        cout << "2. Leader / Score Board\n";
        cout << "3. About\n";
        cout << "4. Rules\n";
        cout << "5. Exit\n";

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
            cout << "\nThank you for playing The Locker Heist.\n";
            break;
        }
    }
}
