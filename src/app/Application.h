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
#include "core/CountdownTimer.h"

#include "debug_overlay/DebugOptions.h"
#include "debug_overlay/DebugDraw.h"
#include "debug_overlay/NormalsViewer.h"
#include "debug_overlay/DepthViewer.h"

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

        //---debug---
        DebugOptions debugOptions;
  
        std::unique_ptr<DebugDraw> debugDraw;
        std::unique_ptr<DepthViewer> depthViewer;
        std::unique_ptr<NormalsViewer> normalsViewer;
        
        std::string baseTitle;
        CountdownTimer statsTimer{ 1.f, true };
        unsigned statsFrames = 0;
        //-----------

        std::unique_ptr<Scene> scene;
        Clock clock;
};
