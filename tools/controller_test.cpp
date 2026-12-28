// Linux SDL2 (2.0.14+) integration test. No physical controller needed.
#include <cassert>
static int presented = 0;
#define main movement_main
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
static SDL_Joystick *active;
static Uint64 firstFrame, lastFrame, warmed;
static int countPresent(SDL_Window *window) {
    int status = SDL_UpdateWindowSurface(window);
    ++presented;
    lastFrame = SDL_GetPerformanceCounter();
    if (presented == 1)
        firstFrame = lastFrame;
    if (presented == 31)
        warmed = lastFrame;
    SDL_JoystickSetVirtualAxis(active, 0, presented < 130 ? 32767 : -32767);
    bool confirm = presented==1;
#ifdef TRAV_SERIAL_BOOT
    confirm = false; // The idle test confirms only after polling the title for ten seconds.
#endif
    SDL_JoystickSetVirtualButton(active, SDL_CONTROLLER_BUTTON_A, confirm || (presented >= 55 && presented < 96));
    SDL_JoystickSetVirtualButton(active, SDL_CONTROLLER_BUTTON_X, presented % 35 == 1);
    SDL_JoystickSetVirtualButton(active, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
                                 presented == 29 || presented == 77);
    SDL_JoystickSetVirtualButton(active, SDL_CONTROLLER_BUTTON_B, presented == 121);
    if (presented == 331) {
        SDL_Event event{};
        event.type = SDL_QUIT;
        SDL_PushEvent(&event);
    }
    return status;
}
#ifdef TRAV_SERIAL_BOOT
static bool idlePassed;
static void testDelay(Uint32 ms) {
    SDL_Delay(ms);
    if (firstFrame && !idlePassed && SDL_GetPerformanceCounter()-firstFrame >= 10*SDL_GetPerformanceFrequency()) {
        assert(!SDL_WasInit(SDL_INIT_AUDIO));
        idlePassed = true;
        SDL_JoystickSetVirtualButton(active, SDL_CONTROLLER_BUTTON_A, 1);
        puts("10 s title idle, no audio device, confirming selection");
    }
}
#define SDL_Delay testDelay
#endif
#define SDL_UpdateWindowSurface countPresent
#include "../main.cpp"
#undef SDL_UpdateWindowSurface
#undef main
int main() {
    SDL_SetMainReady();
    assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER));
    bool show = false, done = false;
    {
        Controls controls;
        int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 16, 1);
        assert(index >= 0);
        auto pad = SDL_JoystickOpen(index);
        assert(pad);
        controls.poll(show, done);
        assert(controls.pad);
        Settings lab;
        SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT, 32767);
        assert(controls.poll(show, done, &lab).heal);
        assert(controls.poll(show, done, &lab).heal);
        SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768);
        assert(!controls.poll(show, done, &lab).heal);
        SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, 1);
        assert(controls.poll(show, done, &lab).dash);
        assert(!controls.poll(show, done, &lab).dash);
        SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, 0);
        SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_B, 1);
        assert(controls.poll(show, done, &lab).hurt);
        SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_B, 0);
        SDL_JoystickSetVirtualAxis(pad, 1, -27000);
        SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_X, 1);
        controls.poll(show, done, &lab);
        assert(controls.request == Cut::Up);
        controls.poll(show, done, &lab);
        assert(controls.request == Cut::None);
        SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_X, 0);
        SDL_JoystickSetVirtualAxis(pad, 1, 0);
        SDL_JoystickSetVirtualAxis(pad, 0, 16384);
        SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_A, 1);
        auto in = controls.poll(show, done);
        assert(in.axis > .40f && in.axis < .45f && in.jump);
        SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_A, 0);
        SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT, 1);
        SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_START, 1);
        in = controls.poll(show, done);
        assert(!in.jump && in.axis == -1 && show);
        SDL_JoystickClose(pad);
        SDL_JoystickDetachVirtual(index);
        controls.poll(show, done);
        assert(!controls.pad);
        puts("SDL virtual pad: heal trigger, dash, damage, stick, up strike, hold, jump, release, D-pad, FPS "
             "toggle, "
             "disconnect OK");
    }
    {
        Game game;
        int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 16, 1);
        active = SDL_JoystickOpen(index);
        assert(active);
        // Continue a private fixture instead of waiting on the title or the opening.
        char sandbox[]="/tmp/ui-pad-fixture-XXXXXX";
        assert(mkdtemp(sandbox) && !SDL_setenv("XDG_DATA_HOME",sandbox,1));
        auto dir=SDL_GetPrefPath("Travessia","Greybox");
        assert(dir && strstr(dir,sandbox));
        Journal journal;
        assert(Ruins::world().load(nullptr));
        assert(journal.open(dir));
        if(!SDL_getenv("TRAV_TEST_NEW"))assert(journal.commit(Ruins::Spring,0,0));
        SDL_free(dir);
        assert(game.play());
#ifdef TRAV_SERIAL_BOOT
        assert(idlePassed && game.room.gallery.active>=0 && game.sound.device);
        puts("Region and audio ready");
#endif
        double seconds = double(lastFrame - firstFrame) / SDL_GetPerformanceFrequency();
        printf("%d updates incl. quit; %.3f s between first and last updates; %.2f FPS (SDL %s)\n", presented,
               seconds, (presented - 1) / seconds, SDL_GetCurrentVideoDriver());
        assert(presented > 330 && warmed > firstFrame);
        printf("Gameplay after 30 warm-up frames: %.2f FPS (SDL %s)\n",
               double(presented - 31) * SDL_GetPerformanceFrequency() / (lastFrame - warmed),
               SDL_GetCurrentVideoDriver());
        SDL_JoystickClose(active);
        SDL_JoystickDetachVirtual(index);
    }
    SDL_Quit();
}
