// THE LOCKER HEIST
// The main function serves as the entry point of the program.
// It starts the game through the GameEngine singleton and handles
// any custom exceptions that may occur during execution.

#include "heist.h"

int main()
{
    // Starts the game using the single shared GameEngine instance.
    // The run() function controls the overall game flow.
    try
    {
        GameEngine::getInstance().run();
    }

    // Catches game-related errors thrown during execution
    // and displays their messages to the user.
    catch (const GameException& error)
    {
        cout << '\n' << error.getMessage() << '\n';
    }

    // Returns 0 to indicate successful program termination.
    return 0;
}
