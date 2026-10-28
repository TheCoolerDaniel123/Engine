#pragma once

#include <string>

#include "core/GlfwContext.h"
#include "core/Window.h"/*
#include "scene/Scene.h"
#include "input/InputHandler.h"
//*/

class Application
{
    public:
        struct Config { unsigned width, height; std::string title; bool fullscreen = false; };

        explicit Application(const Config& cfg);
        void Run();

    private:
        void ProcessInput(); //оно должно быть тут? Работа с inpuit? 
        void Update(float dt);
        void Render();

        // порядок объявления = порядок создания; уничтожаются в обратном
        GlfwContext glfw;
        Window window;
        //InputHandler input;
        //std::vector<std::unique_ptr<Scene>> scenes;
        //Scene scene;
        //Timer timer;
};
