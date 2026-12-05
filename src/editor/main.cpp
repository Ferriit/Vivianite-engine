#include "font_resolve.hpp"
#include "main.hpp"
#include "process.hpp"
#include "executable.hpp"

#include <iostream>
#include <sstream>
#include <thread>
#include <cstdlib>
#include <thread>
#include <mutex>

#define HIERARCHY_WIDTH       200
#define INSPECTOR_WIDTH       200
#define ASSET_MANAGER_HEIGHT  300
#define PLAY_BAR_HEIGHT       55
#define PLAY_BAR_BUTTON_WIDTH 35

#define MIN_CONTENT_WIDTH  600
#define MIN_CONTENT_HEIGHT 450

#define MIN_WINDOW_WIDTH  HIERARCHY_WIDTH + MIN_CONTENT_WIDTH + INSPECTOR_WIDTH
#define MIN_WINDOW_HEIGHT ASSET_MANAGER_HEIGHT + MIN_CONTENT_HEIGHT + PLAY_BAR_HEIGHT

#ifdef _WIN32
#define RUNTIME_FILE_NAME    "VivianiteRuntime.exe"
#define RUNTIME_EXEC_COMMAND ".\\" RUNTIME_FILE_NAME
#else
#define RUNTIME_FILE_NAME    "VivianiteRuntime"
#define RUNTIME_EXEC_COMMAND "./" RUNTIME_FILE_NAME
#endif

std::string console_text = "";

std::ostringstream output;
std::streambuf* old_buf = nullptr;

std::thread engine_thread;
std::mutex console_mutex;

bool start_engine_async() {
    if (engine_thread.joinable())
        return false;

    engine_thread = std::thread([]() {
        int result = Process::execute(
            Process::get_runtime_path().string(),
            {},
            [](const std::string& output) {
                std::lock_guard<std::mutex> lock(console_mutex);
                console_text += output;
            }
        );

        std::lock_guard<std::mutex> lock(console_mutex);

        console_text += "Engine exited with code: ";
        console_text += std::to_string(result);
        console_text += '\n';
    });

    return true;
}

void stop_engine() {
    if (engine_thread.joinable())
        engine_thread.join();
}

bool create_windows(mu_Context* ctx) {
    // Hierarchy
    mu_Container* h_win = mu_get_container(ctx, "Hierarchy");
    if (h_win) {
        h_win->rect = mu_rect(
            0, 0, HIERARCHY_WIDTH,
            height - ASSET_MANAGER_HEIGHT
        );
    }

    if (mu_begin_window(ctx, "Hierarchy",
        mu_rect(0, 0, HIERARCHY_WIDTH, height))) {

        mu_layout_row(ctx, 2, (int[]){ HIERARCHY_WIDTH / 2, -1 }, 0);
        mu_label(ctx, "Thing 1");

        if (mu_button_ex(ctx, "Click me!", 0, 0)) {
            std::cout << "Clicked!" << std::endl;
        }

        mu_end_window(ctx);
    }

    // Asset Manager
    mu_Container* a_win = mu_get_container(ctx, "Asset Manager");
    if (a_win) {
        a_win->rect = mu_rect(
            0, height - ASSET_MANAGER_HEIGHT,
            width - INSPECTOR_WIDTH, ASSET_MANAGER_HEIGHT
        );
    }

    if (mu_begin_window(ctx, "Asset Manager",
        mu_rect(0, height - ASSET_MANAGER_HEIGHT,
                width - INSPECTOR_WIDTH, ASSET_MANAGER_HEIGHT))) {

        mu_layout_row(ctx, 1, (int[]){ -1 }, 0);
        mu_label(ctx, "Asset thing");

        mu_end_window(ctx);
    }

    // Inspector
    mu_Container* i_win = mu_get_container(ctx, "Inspector");
    if (i_win) {
        i_win->rect = mu_rect(
            width - INSPECTOR_WIDTH, 0,
            INSPECTOR_WIDTH, height
        );
    }

    if (mu_begin_window(ctx, "Inspector",
        mu_rect(width - INSPECTOR_WIDTH, 0,
            INSPECTOR_WIDTH, height))) {

        mu_layout_row(ctx, 2, (int[]){ INSPECTOR_WIDTH / 2, -1 }, 0);
        mu_label(ctx, "Inspector test");

        mu_end_window(ctx);
    }

    // Play bar
    mu_Container* p_win = mu_get_container(ctx, "Player");
    if (p_win) {
        p_win->rect = mu_rect(
            HIERARCHY_WIDTH, 0,
            width - HIERARCHY_WIDTH - INSPECTOR_WIDTH, PLAY_BAR_HEIGHT
        );
    }

    if (mu_begin_window(ctx, "Player",
            mu_rect(HIERARCHY_WIDTH, 0,
                width - HIERARCHY_WIDTH - INSPECTOR_WIDTH, PLAY_BAR_HEIGHT))) {
        mu_layout_row(ctx, 4, (int[]){
            (width - HIERARCHY_WIDTH - INSPECTOR_WIDTH) / 2 - PLAY_BAR_BUTTON_WIDTH, 
            PLAY_BAR_BUTTON_WIDTH, PLAY_BAR_BUTTON_WIDTH, -1
        }, 0);
        mu_layout_next(ctx);
        if (mu_button_ex(ctx, ">", 0, MU_OPT_ALIGNCENTER)) {
            if (!start_engine_async()) {
                SDL_Log("Runtime is already running");
            }
        }
        if (mu_button_ex(ctx, "| |", 0, MU_OPT_ALIGNCENTER)) {
            stop_engine();
        }

        mu_end_window(ctx);
    }

    mu_Container* c_win = mu_get_container(ctx, "Console");
    if (c_win) {
        c_win->rect = mu_rect(
            HIERARCHY_WIDTH,
            PLAY_BAR_HEIGHT,
            width - HIERARCHY_WIDTH - INSPECTOR_WIDTH,
            height - PLAY_BAR_HEIGHT - ASSET_MANAGER_HEIGHT
        );
    }
    if (mu_begin_window(ctx, "Console",
            mu_rect(HIERARCHY_WIDTH, PLAY_BAR_HEIGHT,
                width - HIERARCHY_WIDTH - INSPECTOR_WIDTH, height - PLAY_BAR_HEIGHT - ASSET_MANAGER_HEIGHT))) {

        mu_layout_row(ctx, 1, (int[]) { -1 }, 0);
        mu_text(ctx, console_text.c_str());

        mu_end_window(ctx);
    }
    if (c_win) {
        c_win->scroll.y = c_win->content_size.y;
    }

    return true;
}

int main() {
    // Initialize SDL
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not initialize SDL: %s\n", SDL_GetError());
        return 1;
    }

    // OpenGL 4.6 COMPAT
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);

    // Create window
    SDL_Window* window = SDL_CreateWindow(
        "Vivianite Editor",
        INITIAL_WIDTH, INITIAL_HEIGHT,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );

    if (window == nullptr) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create SDL3 window: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_SetWindowRelativeMouseMode(window, false);
    SDL_SetWindowMinimumSize(window, MIN_WINDOW_WIDTH, MIN_WINDOW_HEIGHT);

    // Initialize OpenGL
    SDL_GLContext glctx = SDL_GL_CreateContext(window);
    if (!glctx) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create OpenGL Context: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Initialize OpenGL bindings
    GLenum glewRes = glewInit();
    if (glewRes != GLEW_OK) {
        SDL_Log("glewInit failed: %s\n", glewGetErrorString(glewRes));
        SDL_GL_DestroyContext(glctx);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Initialize FreeType
    FT_Library ft = nullptr;
    FT_Error ft_error = FT_Init_FreeType(&ft);
    if (ft_error) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not initialize FreeType: %d\n", ft_error);
        SDL_GL_DestroyContext(glctx);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    char *font_path = get_default_font_path();

    if (!font_path) {
        SDL_Log("Could not find system font");
        SDL_GL_DestroyContext(glctx);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    ft_error = FT_New_Face(
        ft,
        font_path,
        0,
        &face
    );

    free(font_path);

    if (ft_error) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not load editor font: %d\n", ft_error);
        FT_Done_FreeType(ft);
        SDL_GL_DestroyContext(glctx);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    ft_error = FT_Set_Pixel_Sizes(face, 0, FONT_SIZE);
    if (ft_error) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not set editor font size: %d\n", ft_error);
        FT_Done_Face(face);
        FT_Done_FreeType(ft);
        SDL_GL_DestroyContext(glctx);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Initialize MicroUI
    mu_init(&ctx);

    set_colors();

    ctx.text_width = text_width;
    ctx.text_height = text_height;

    // Set OpenGL to "pixel-mode"
    SDL_GetWindowSizeInPixels(window, &width, &height);

    glViewport(0, 0, width, height);
    
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, height, 0, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    while (glGetError() != GL_NO_ERROR);
    std::cout << glGetString(GL_VERSION) << std::endl;

    bool running = true;
    SDL_Event event;

    SDL_StartTextInput(window);

    while (running) {
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT: {
                    running = false;
                } break;
                case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                    int mu_btn = 0;
                    if (event.button.button == SDL_BUTTON_LEFT)   mu_btn = MU_MOUSE_LEFT;
                    if (event.button.button == SDL_BUTTON_RIGHT)  mu_btn = MU_MOUSE_RIGHT;
                    if (event.button.button == SDL_BUTTON_MIDDLE) mu_btn = MU_MOUSE_MIDDLE;

                    if (mu_btn) {
                        mu_input_mousedown(&ctx, event.button.x, event.button.y, mu_btn);
                    }
                } break;
                case SDL_EVENT_MOUSE_BUTTON_UP: {
                    int mu_btn = 0;
                    if (event.button.button == SDL_BUTTON_LEFT)   mu_btn = MU_MOUSE_LEFT;
                    if (event.button.button == SDL_BUTTON_RIGHT)  mu_btn = MU_MOUSE_RIGHT;
                    if (event.button.button == SDL_BUTTON_MIDDLE) mu_btn = MU_MOUSE_MIDDLE;

                    if (mu_btn) {
                        mu_input_mouseup(&ctx, event.button.x, event.button.y, mu_btn);
                    }
                } break;
                case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                case SDL_EVENT_WINDOW_RESIZED:
                case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED: {
                    update_viewport(window);
                } break;
                case SDL_EVENT_TEXT_INPUT: {
                    printf("%s\n", event.text.text);
                } break;
            }
        }

        input_microui();
        
        mu_begin(&ctx);
        if (!create_windows(&ctx)) {
            running = false;
        }

        mu_end(&ctx);
        glClear(GL_COLOR_BUFFER_BIT);

        glEnable(GL_SCISSOR_TEST);
        render(&ctx);

        SDL_GL_SwapWindow(window);
    }
    SDL_StopTextInput(window);

    stop_engine();
    FT_Done_Face(face);
    FT_Done_FreeType(ft);
    SDL_GL_DestroyContext(glctx);
    SDL_DestroyWindow(window);

    SDL_Quit();
    return 0;
}
