#include <iostream>
#include "app/Application.h"

int main()
{
    try
    {
        Application app(Application::Config{1280, 720, "Engine"});
        app.Run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal: " << e.what() << '\n';
        return 1;
    }
}
