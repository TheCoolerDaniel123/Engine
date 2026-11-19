#pragma once

#include <string>
#include <memory>
#include <filesystem>

#include "core/GlfwContext.h"
#include "core/Window.h"
#include "input/InputHandler.h"
#include "core/Clock.h"
#include "graphics/shader/ShaderLibrary.h"
#include "graphics/texture/TextureLibrary.h"
#include "graphics/lighting/ShadowLimits.h"
#include "scene/Scene.h"

class Application
{
    public:
        struct Config
        {
            unsigned width, height;
            std::string title;
            bool fullscreen = false;
            std::filesystem::path assetsPath = "assets";
        };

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
        ShaderLibrary shaders;
        TextureLibrary textures;
        ShadowLimits shadowLimits;
        std::unique_ptr<Scene> scene;
        Clock clock;
};
