#pragma once
#ifdef PS4
#include <orbis/Pad.h>
#include <orbis/UserService.h>
struct Controls {
    int handle = -1;
    bool options = false;
    unsigned retry = 0;
    Controls() {
        sceUserServiceInitialize(nullptr);
        scePadInit();
    }
    ~Controls() {
        if (handle >= 0)
            scePadClose(handle);
    }
    Input poll(bool &show, bool &done) {
        if (handle < 0) {
            if (retry++ % 30)
                return {};
            int32_t user;
            if (sceUserServiceGetInitialUser(&user) < 0)
                return {};
            handle = scePadOpen(user, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
            if (handle < 0)
                return {};
        }
        OrbisPadData d{};
        if (scePadReadState(handle, &d) < 0 || !d.connected) {
            scePadClose(handle);
            handle = -1;
            return {};
        }
        auto b = d.buttons;
        bool opt = b & ORBIS_PAD_BUTTON_OPTIONS;
        if (opt && !options)
            show = !show;
        options = opt;
        int dir = !!(b & ORBIS_PAD_BUTTON_RIGHT) - !!(b & ORBIS_PAD_BUTTON_LEFT);
        return {dir ? float(dir) : stickAxis((d.leftStick.x - 128) / 127.f), bool(b & ORBIS_PAD_BUTTON_CROSS),
                false};
    }
};
#else
struct Controls {
    SDL_GameController *pad = nullptr;
    Controls() { SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER); }
    ~Controls() {
        if (pad)
            SDL_GameControllerClose(pad);
    }
    Input poll(bool &show, bool &done) {
        SDL_Event e;
        bool tap = false;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT)
                done = true;
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                if (e.key.keysym.sym == SDLK_ESCAPE)
                    done = true;
                if (e.key.keysym.sym == SDLK_F3)
                    show = !show;
                if (e.key.keysym.sym == SDLK_SPACE)
                    tap = true;
            }
            if (e.type == SDL_CONTROLLERDEVICEADDED && !pad)
                pad = SDL_GameControllerOpen(e.cdevice.which);
            if (e.type == SDL_CONTROLLERDEVICEREMOVED && pad && !SDL_GameControllerGetAttached(pad)) {
                SDL_GameControllerClose(pad);
                pad = nullptr;
            }
            if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_START)
                    show = !show;
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_A)
                    tap = true;
            }
        }
        auto key = SDL_GetKeyboardState(nullptr);
        int dir = (key[SDL_SCANCODE_RIGHT] || key[SDL_SCANCODE_D]) -
                  (key[SDL_SCANCODE_LEFT] || key[SDL_SCANCODE_A]);
        float axis = dir * ((key[SDL_SCANCODE_LSHIFT] || key[SDL_SCANCODE_RSHIFT]) ? .4f : 1.f);
        bool jump = key[SDL_SCANCODE_SPACE];
        if (pad) {
            int digital = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) -
                          SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT);
            if (!dir)
                axis = digital
                           ? float(digital)
                           : stickAxis(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX) / 32767.f);
            jump |= SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A);
        }
        return {axis, jump, tap};
    }
};
#endif
