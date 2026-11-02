#pragma once

#include <string>

#include "core/GlfwContext.h"
#include "core/Window.h"
#include "input/InputHandler.h"
#include "core/Clock.h"/*
#include "scene/Scene.h"
//*/

class Application
{
    public:
        struct Config { unsigned width, height; std::string title; bool fullscreen = false; };

        explicit Application(const Config& cfg);
        void Run();

    private:
        void ProcessInput();
        void Update(float dt);
        void Render();

        //declaration order = reversed destruction oreder
        GlfwContext glfw; //init while constructed
        Window window;
        InputHandler input;
        Clock clock;
        //std::vector<std::unique_ptr<Scene>> scenes;
        //Scene scene;
        //Timer timer;
};
