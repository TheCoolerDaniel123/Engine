#include <iostream>
#include "app/Application.h"

int main()
{
    try
    {
        Application app({.width = 1280, .height = 720, .title = "Engine"});
        app.Run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal: " << e.what() << '\n';
        return 1;
    }
}
