// THE LOCKER HEIST
// The main function starts the GameEngine singleton.
// Custom game exceptions are caught here as required.
#include "heist.h"

int main()
{
    try
    {
        GameEngine::getInstance().run();
    }
    catch (const GameException& error)
    {
        cout << '\n' << error.getMessage() << '\n';
    }

    return 0;
}
