#pragma once
#include "combat.h"
#include "story.h"
struct LabButtons {
    Cut request = Cut::None;
    bool reset = false, swap = false, use = false, ropePending = false, ropeGameplay = false;
    bool menu = false, captions = false;
    unsigned prev = 0;
    Tale::Command talk;
    bool redraw=false,enter=false,mapKey=false,padMode=false;
    int horizontal=0;
    bool modal=false, jumpDown=false, escape=false, lost=false, tab=false, animation=false, combatPractice=false;

    enum {
        Attack = 1,
        Debug = 2,
        Panel = 4,
        Left = 8,
        Right = 16,
        Up = 32,
        Down = 64,
        Dash = 128,
        Hurt = 256,
        Reset = 512,
        Swap = 1024,
        Heal = 2048,
        Use = 4096, Diary = 8192, RopeCast = 16384
    };
    Input route(Input in, unsigned buttons, Settings *lab, bool quick = false) {
        in.down=(buttons & Down)!=0;
        in.up=(buttons & Up)!=0;
        reset = swap = use = false;
        request = Cut::None;
        unsigned pressed = buttons & ~prev;
        prev = buttons;
        horizontal=int(bool(pressed&Right))-int(bool(pressed&Left));
        animation=(pressed&Panel)!=0;
        combatPractice=(pressed&Debug)!=0;
        talk={bool(enter || (pressed&Use) || (in.jump && !jumpDown) || in.tap),
              bool(escape || (pressed&Hurt) || in.hurt),bool(pressed&Up),bool(pressed&Down),
              bool(tab || (pressed&Diary) || (modal && (pressed&Panel))),lost};
        jumpDown=in.jump;
        if(modal){ropePending=false;return {};}
        reset = pressed & Reset;
        swap = pressed & Swap;
        if (!lab)
            return in;
        if (pressed & Panel)
            lab->open = !lab->open;
        if (pressed & Debug)
            lab->boxes = !lab->boxes;
        ropePending|=bool(pressed & RopeCast);
        in.rope=ropePending;
        in.dash |= bool(pressed & Dash);
        in.hurt |= bool(pressed & Hurt);
        in.attackHeld = (buttons & Attack) != 0;
        in.heal |= bool(buttons & Heal);
        if (lab->open) {
            if ((pressed & Attack) || quick)
                request = Cut::Across;
            if (pressed & Up)
                lab->cursor = (lab->cursor + Settings::rows - 1) % Settings::rows;
            if (pressed & Down)
                lab->cursor = (lab->cursor + 1) % Settings::rows;
            if (pressed & Left)
                lab->change(-1);
            if (pressed & Right)
                lab->change(1);
            in.axis = 0;
            in.rope=ropePending=false;
            return in;
        }
        in.evade = in.hurt;
        in.hurt = false;
        use = (pressed & Use) || ((pressed & Up) && !(buttons & Attack) && !quick);
        if (pressed & Attack || quick)
            request = buttons & Up ? Cut::Up : buttons & Down ? Cut::Down : Cut::Across;
        return in;
    }
};
#ifdef PS4
#include <orbis/Pad.h>
#include <orbis/UserService.h>
struct Controls : LabButtons {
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
    Input poll(bool &show, bool &done, Settings *lab = nullptr) {
        redraw=false;
        animation=false;
        reset = swap = use = false;
        request = Cut::None;
        menu = captions = false;
        lost=false;padMode=true;horizontal=0;
        SDL_Event event;
        while(SDL_PollEvent(&event)){
            if(event.type==SDL_APP_WILLENTERBACKGROUND ||
               (event.type==SDL_WINDOWEVENT && event.window.event==SDL_WINDOWEVENT_FOCUS_LOST)) lost=true;
            if(event.type==SDL_QUIT) done=true;
        }
        talk={}; talk.cancel=true;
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
        menu = b & ORBIS_PAD_BUTTON_TOUCH_PAD;
        captions = b & ORBIS_PAD_BUTTON_TRIANGLE;
        bool opt = b & ORBIS_PAD_BUTTON_OPTIONS;
        if (opt && !options)
            show = !show;
        options = opt;
        int dir = !!(b & ORBIS_PAD_BUTTON_RIGHT) - !!(b & ORBIS_PAD_BUTTON_LEFT);
        unsigned buttons = (b & ORBIS_PAD_BUTTON_R2 ? Diary : 0) | (b & ORBIS_PAD_BUTTON_L3 ? Reset : 0) | (b & ORBIS_PAD_BUTTON_R3 ? Swap : 0) |
                           (b & ORBIS_PAD_BUTTON_R1 ? Dash : 0) | (b & ORBIS_PAD_BUTTON_CIRCLE ? Hurt : 0) |
                           (b & ORBIS_PAD_BUTTON_L2 ? Heal : 0) | (b & ORBIS_PAD_BUTTON_SQUARE ? Attack : 0) |
                           (b & ORBIS_PAD_BUTTON_L1 ? (ropeGameplay && !(b & ORBIS_PAD_BUTTON_TRIANGLE) ? RopeCast : Debug) : 0) |
                           (b & ORBIS_PAD_BUTTON_TRIANGLE ? Panel : 0) |
                           (dir < 0   ? Left
                            : dir > 0 ? Right
                                      : 0) |
                           ((b & ORBIS_PAD_BUTTON_UP) || d.leftStick.y < 64 ? Up : 0) |
                           ((b & ORBIS_PAD_BUTTON_DOWN) || d.leftStick.y > 192 ? Down : 0);
        if(modal && !dir)buttons|=d.leftStick.x>192?Right:d.leftStick.x<64?Left:0;
        return route({dir ? float(dir) : stickAxis((d.leftStick.x - 128) / 127.f),
                      bool(b & ORBIS_PAD_BUTTON_CROSS), false},
                     buttons, lab);
    }
};
#else
struct MenuPointer {
    int x = 0, y = 0, wheel = 0;
    SDL_Point down{}, up{};
    bool moved = false, press = false, release = false, back = false;
    bool event() const { return moved || press || release || back || wheel; }
};
struct Controls : LabButtons {
    MenuPointer pointer;
    SDL_GameController *pad = nullptr;
    bool toggleDisplay = false, toggleDecor = false, toggleGrade = false;
    Controls() { SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER); }
    ~Controls() {
        if (pad)
            SDL_GameControllerClose(pad);
    }
    Input poll(bool &show, bool &done, Settings *lab = nullptr) {
        reset = swap = use = false;
        request = Cut::None;
        redraw=false;
        enter=mapKey=escape=lost=tab=false;
        pointer = {};
        SDL_Event e;
        bool tap = false, useTap = false;
        bool quick = false, dashTap = false, hurtTap = false;
        while (SDL_PollEvent(&e)) {
            if (modal && e.type == SDL_MOUSEMOTION) {
                pointer.x = e.motion.x;
                pointer.y = e.motion.y;
                pointer.moved = true;
                padMode = false;
            }
            if (modal && (e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEBUTTONUP)) {
                pointer.x = e.button.x;
                pointer.y = e.button.y;
                if (e.button.button == SDL_BUTTON_LEFT) {
                    if (e.type == SDL_MOUSEBUTTONDOWN) {
                        pointer.press = true;
                        pointer.down = {e.button.x,e.button.y};
                    } else {
                        pointer.release = true;
                        pointer.up = {e.button.x,e.button.y};
                    }
                }
                if (e.button.button == SDL_BUTTON_RIGHT && e.type == SDL_MOUSEBUTTONUP)
                    pointer.back = true;
                padMode = false;
            }
            if (modal && e.type == SDL_MOUSEWHEEL) {
                if (!pointer.event()) SDL_GetMouseState(&pointer.x, &pointer.y);
                pointer.wheel += e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.y : e.wheel.y;
                padMode = false;
            }
            if(e.type==SDL_WINDOWEVENT)redraw=true;
            if ((e.type==SDL_WINDOWEVENT && e.window.event==SDL_WINDOWEVENT_FOCUS_LOST) ||
                e.type==SDL_APP_WILLENTERBACKGROUND || e.type==SDL_CONTROLLERDEVICEREMOVED) lost=true;
            if (e.type == SDL_QUIT)
                done = true;
            if(e.type==SDL_CONTROLLERBUTTONDOWN || (e.type==SDL_CONTROLLERAXISMOTION && abs(e.caxis.value)>16000))padMode=true;
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                padMode=false;
                auto sym=e.key.keysym.sym;
                toggleGrade|=sym==SDLK_F7;
                toggleDecor|=sym==SDLK_F8;
                enter|=(sym==SDLK_RETURN || sym==SDLK_KP_ENTER) && !(e.key.keysym.mod&KMOD_ALT);
                mapKey|=sym==SDLK_m;
#ifdef _WIN32
                const auto keycode = e.key.keysym.sym;
                if (keycode == SDLK_F11 || ((e.key.keysym.mod & KMOD_ALT) &&
                    (keycode == SDLK_RETURN || keycode == SDLK_KP_ENTER)))
                    toggleDisplay = true;
#endif
                useTap |= e.key.keysym.sym == SDLK_e;
                dashTap |= e.key.keysym.sym == SDLK_k;
                hurtTap |= e.key.keysym.sym == SDLK_h;
                if (e.key.keysym.sym==SDLK_TAB) tab=true;
                if (e.key.keysym.sym==SDLK_ESCAPE) {
                    escape=true;
                }
                if (e.key.keysym.sym == SDLK_F3)
                    show = !show;
                if (e.key.keysym.sym == SDLK_j)
                    quick = true;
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
                dashTap |= e.cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER;
                hurtTap |= e.cbutton.button == SDL_CONTROLLER_BUTTON_B;
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_START)
                    show = !show;
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_X)
                    quick = true;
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
        auto pressed = [&](SDL_GameControllerButton k) { return pad && SDL_GameControllerGetButton(pad, k); };
        menu = (!modal && escape) || key[SDL_SCANCODE_P] || pressed(SDL_CONTROLLER_BUTTON_BACK);
#if SDL_VERSION_ATLEAST(2,0,14)
        menu |= pressed(SDL_CONTROLLER_BUTTON_TOUCHPAD);
#endif
        captions = key[SDL_SCANCODE_L] || pressed(SDL_CONTROLLER_BUTTON_Y);
        int vertical = pad ? SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY) : 0;
        unsigned buttons =
            (pad && SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 15000 ? Diary : 0) |
            (useTap || key[SDL_SCANCODE_E] ? Use : 0) |
            (key[SDL_SCANCODE_Q] ||
                     (pad && SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 15000)
                 ? Heal
                 : 0) |
            (key[SDL_SCANCODE_R] || pressed(SDL_CONTROLLER_BUTTON_LEFTSTICK) ? Reset : 0) |
            (key[SDL_SCANCODE_F4] || pressed(SDL_CONTROLLER_BUTTON_RIGHTSTICK) ? Swap : 0) |
            (key[SDL_SCANCODE_K] || pressed(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) ? Dash : 0) |
            (key[SDL_SCANCODE_H] || pressed(SDL_CONTROLLER_BUTTON_B) ? Hurt : 0) |
            (key[SDL_SCANCODE_J] || pressed(SDL_CONTROLLER_BUTTON_X) ? Attack : 0) |
            (key[SDL_SCANCODE_F1] || pressed(SDL_CONTROLLER_BUTTON_Y) ? Panel : 0) |
            (key[SDL_SCANCODE_F2] || (!ropeGameplay && pressed(SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) ? Debug : 0) |
            (key[SDL_SCANCODE_F] || (ropeGameplay && pressed(SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) ? RopeCast : 0) |
            ((key[SDL_SCANCODE_UP] || key[SDL_SCANCODE_W] || pressed(SDL_CONTROLLER_BUTTON_DPAD_UP) ||
              vertical < -16000)
                 ? Up
                 : 0) |
            ((key[SDL_SCANCODE_DOWN] || key[SDL_SCANCODE_S] || pressed(SDL_CONTROLLER_BUTTON_DPAD_DOWN) ||
              vertical > 16000)
                 ? Down
                 : 0) |
            (axis < 0   ? Left
             : axis > 0 ? Right
                        : 0);
        return route({axis, jump, tap, dashTap, hurtTap}, buttons, lab, quick);
    }
};
#endif
