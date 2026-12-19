#include "world.h"
#include <QGuiApplication>
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
using namespace de;
namespace {
void sdl(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
#define GL_PROC(type, name)                                                                                \
    auto name = reinterpret_cast<type>(SDL_GL_GetProcAddress(#name));                                      \
    require(name, #name " unavailable")
// Native 3.3 core presentation. The shared painter supplies the logical
// framebuffer, independent of window size, DPI and display scale.
void setup() {
    GL_PROC(PFNGLCREATESHADERPROC, glCreateShader);
    GL_PROC(PFNGLSHADERSOURCEPROC, glShaderSource);
    GL_PROC(PFNGLCOMPILESHADERPROC, glCompileShader);
    GL_PROC(PFNGLGETSHADERIVPROC, glGetShaderiv);
    GL_PROC(PFNGLCREATEPROGRAMPROC, glCreateProgram);
    GL_PROC(PFNGLATTACHSHADERPROC, glAttachShader);
    GL_PROC(PFNGLLINKPROGRAMPROC, glLinkProgram);
    GL_PROC(PFNGLGETPROGRAMIVPROC, glGetProgramiv);
    GL_PROC(PFNGLUSEPROGRAMPROC, glUseProgram);
    GL_PROC(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays);
    GL_PROC(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray);
    auto program = glCreateProgram();
    auto add = [&](GLenum type, const char* code) {
        auto shader = glCreateShader(type);
        glShaderSource(shader, 1, &code, nullptr);
        glCompileShader(shader);
        GLint valid;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &valid);
        require(valid, "GLSL compile failed");
        glAttachShader(program, shader);
    };
    add(GL_VERTEX_SHADER, R"(#version 330 core
out vec2 uv;
void main(){
 vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
 uv=vec2(p.x,1.-p.y); gl_Position=vec4(2.*p-1.,0.,1.);
})");
    add(GL_FRAGMENT_SHADER, R"(#version 330 core
in vec2 uv; uniform sampler2D image; out vec4 pixel;
void main(){pixel=texture(image,uv);})");
    glLinkProgram(program);
    GLint ok;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    require(ok, "GLSL link failed");
    glUseProgram(program);
    GLuint vao;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}
int run(QStringList args) {
    auto root = QCoreApplication::applicationDirPath();
    auto p = Project::open(root + "/Data/Game.dotproj");
    bool check = args.contains("--verify");
    bool replay = args.contains("--relay-test");
    sdl(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD));
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto window = SDL_CreateWindow(p.name.toUtf8(), p.resolution.width(), p.resolution.height(),
                                   SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    sdl(window);
    auto context = SDL_GL_CreateContext(window);
    sdl(context);
    SDL_GL_SetSwapInterval(1);
    setup();
    int width = p.scene.width, height = p.scene.height;
    QImage image(width, height, QImage::Format_RGBA8888);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    Images cache;
    World world(p);
    bool done = false, paused = false;
    double lag = 0;
    QElapsedTimer timer;
    timer.start();
    SDL_Gamepad* pad = nullptr;
    std::optional<QPointF> click;
    int frames = 0;
    double minY = height;
    bool touched = false;
    while (!done) {
        int w, h;
        SDL_GetWindowSizeInPixels(window, &w, &h);
        double scale = qMin(double(w) / width, double(h) / height);
        int x = (w - int(width * scale)) / 2, y = (h - int(height * scale)) / 2;
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT)
                done = true;
            if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST && !check && !replay) {
                paused = true;
                world.pause(true);
            }
            if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
                if (event.key.key == SDLK_ESCAPE)
                    done = true;
                if (event.key.key == SDLK_F11)
                    SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
                if (event.key.key == SDLK_P) {
                    paused = !paused;
                    world.pause(paused);
                }
            }
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && scale > 0)
                click = QPointF((event.button.x - x) / scale, (event.button.y - y) / scale);
            if (event.type == SDL_EVENT_GAMEPAD_ADDED && !pad)
                pad = SDL_OpenGamepad(event.gdevice.which);
            if (event.type == SDL_EVENT_GAMEPAD_REMOVED && pad && !SDL_GamepadConnected(pad)) {
                SDL_CloseGamepad(pad);
                pad = nullptr;
            }
        }
        QSet<QString> keys;
        auto state = SDL_GetKeyboardState(nullptr);
        for (int k = 0; k < SDL_SCANCODE_COUNT; ++k)
            if (state[k])
                keys.insert(QString::fromUtf8(SDL_GetScancodeName(SDL_Scancode(k))).toUpper());
        if (keys.contains("A"))
            keys << "LEFT";
        if (keys.contains("D"))
            keys << "RIGHT";
        if (keys.contains("S"))
            keys << "DOWN";
        if (keys.contains("W"))
            keys << "UP";
        if (pad) {
            auto axis = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX);
            if (axis < -9000 || SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT))
                keys << "LEFT";
            if (axis > 9000 || SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT))
                keys << "RIGHT";
            auto vertical = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);
            if (vertical < -9000 || SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP))
                keys << "UP";
            if (vertical > 9000 || SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN))
                keys << "DOWN";
            if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH))
                keys << "SPACE";
            if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST))
                keys << "B";
            if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_WEST))
                keys << "Z";
            if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_NORTH))
                keys << "R";
            if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START))
                keys << "Q";
        }
        lag += std::min(.1, timer.nsecsElapsed() / 1e9);
        timer.restart();
        if (check || replay)
            lag = Frame::dt;
        if (replay) {
            keys.clear();
            if (frames >= 45 && frames < 67)
                keys << "RIGHT";
            if (frames == 67)
                keys << "SPACE";
        }
        while (lag >= Frame::dt) {
            if (!paused) {
                world.step(keys, click);
                click.reset();
            }
            lag -= Frame::dt;
        }
        if (replay) {
            touched |= !world.contacts.isEmpty();
            if (frames > 67)
                for (auto& e : world.project.scene.entities)
                    if (e.tag == "Player")
                        minY = qMin(minY, e.y);
        }
        QPainter painter(&image);
        paint(painter, world.project, cache, &world);
        if (paused) {
            painter.fillRect(image.rect(), QColor(10, 14, 26, 206));
            painter.setPen(Qt::white);
            QFont font("Segoe UI");
            font.setBold(true);
            font.setPixelSize(qMax(14, height / 22));
            painter.setFont(font);
            painter.drawText(image.rect(), Qt::AlignCenter, "Paused   /   Press P to resume");
        }
        painter.end();
        glClear(GL_COLOR_BUFFER_BIT);
        glViewport(x, y, int(width * scale), int(height * scale));
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE,
                        image.constBits());
        glDrawArrays(GL_TRIANGLES, 0, 3);
        if ((check || replay) && frames == 2) {
            unsigned char pixel[4]{};
            glReadPixels(w / 2, h / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
            require(glGetError() == GL_NO_ERROR && pixel[3] > 0, "OpenGL readback failed");
        }
        sdl(SDL_GL_SwapWindow(window));
        ++frames;
        if ((check && frames >= 6) || (replay && frames >= 110))
            done = true;
        SDL_Delay(1);
    }
    if (replay)
        require(touched && world.score == 1 && minY < 220 && frames >= 110,
                "Platformer verification failed");
    if (check || replay)
        store(root + (replay ? "/replay.json" : "/verification.json"),
              {{"format", 1},
               {"frames", frames},
               {"score", world.score},
               {"contact", touched},
               {"minY", minY},
               {"GL", QString::fromLatin1(reinterpret_cast<const char*>(glGetString(GL_VERSION)))},
               {"messages", QJsonArray::fromStringList(world.messages)}});
    if (pad)
        SDL_CloseGamepad(pad);
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    return 0;
}
} // namespace
int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    int code = 1;
    try {
        code = run(app.arguments());
    } catch (std::exception& ex) {
        if (app.arguments().size() == 1)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Game startup", ex.what(), nullptr);
        else {
            QFile out(app.applicationDirPath() + "/failure.txt");
            if (out.open(QFile::WriteOnly))
                out.write(ex.what());
        }
    }
    SDL_Quit();
    return code;
}
