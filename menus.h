#pragma once
#include "room.h"
#include "controls.h"
#include "sound.h"

struct Preferences {
    int gain[3] = {100, 100, 100};
    bool captions = true;
    void apply(Sound &sound) const { sound.volumes(gain[0], gain[1], gain[2]); }
    bool store(Journal &j, bool write) {
        if (!j.available)
            return false;
        Journal::Record r;
        r.format = 0x55493130;
        r.revision = 1;
        r.flags = gain[0] | (gain[1] << 8) | (gain[2] << 16) | (int(captions) << 24);
        r.check = r.sum();
        if (!j.transfer(r, 2, write) || r.format != 0x55493130 || r.check != r.sum() || r.flags >> 24 > 1)
            return false;
        for (int i = 0; i < 3; i++)
            if (((r.flags >> (8 * i)) & 255) > 100)
                return false;
        for (int i = 0; i < 3; i++)
            gain[i] = (r.flags >> (8 * i)) & 255;
        captions = r.flags >> 24;
        return true;
    }
};

struct Menus {
    enum Page { Home, Pause, SettingsPage, Guide, Credits, Confirm, Map, Diary };
    enum Action { Stay, Resume, New, Replay, Quit, Display };
    Page page, root;
    int row = 0, previous = 0;
    bool resumeAllowed, pad = false, failed = false, direct = false, edited = false;
#ifdef _WIN32
    static constexpr int homeRows = 5, guideRow = 5;
#else
    static constexpr int homeRows = 4, guideRow = 4;
#endif
    Menus(bool title, bool saved, bool map = false)
        : page(title ? Home
               : map ? Map
                     : Pause),
          root(title ? Home : Pause), resumeAllowed(saved), direct(map) {
        row = title && !saved ? 1 : 0;
    }
    int count() const {
        switch (page) {
        case Home:
            return homeRows;
        case Pause:
            return 6;
        case SettingsPage:
            return guideRow + 2;
        case Confirm:
            return 2;
        case Diary:
            return 4;
        default:
            return 1;
        }
    }
    void open(Page next, int choice = 0) {
        previous = row;
        page = next;
        row = choice;
        failed = false;
    }
    Action input(Tale::Command cmd, int dx, bool pause, bool map, Preferences &prefs, Journal &journal,
                 Sound &sound) {
        if (cmd.cancel)
            return Stay;
        if (page == Pause && (map || cmd.log)) {
            open(map ? Map : Diary);
            return Stay;
        }
        if (cmd.back || pause || (page == Map && map) || (page == Diary && cmd.log)) {
            if (page == Pause || direct)
                return Resume;
            if (page == Home)
                return Stay;
            if (page == Guide)
                open(SettingsPage, guideRow);
            else if (page == SettingsPage) {
                if (edited && !prefs.store(journal, true) && !failed) {
                    failed = true;
                    return Stay;
                }
                edited = false;
                open(root, root == Home ? 2 : 3);
            } else
                open(root, previous);
            return Stay;
        }
        int dy = int(cmd.down) - int(cmd.up);
        if (dy) {
            do {
                row = (row + count() + dy) % count();
            } while (page == Home && !row && !resumeAllowed);
            return Stay;
        }
        if (page == SettingsPage && row < 3 && dx) {
            edited = true;
            failed = false;
            prefs.gain[row] = std::max(0, std::min(100, prefs.gain[row] + dx * 5));
            prefs.apply(sound);
            return Stay;
        }
        if (!cmd.confirm && !(page == SettingsPage && row >= 3 && row < guideRow && dx))
            return Stay;
        switch (page) {
        case Home:
            if (row == 0)
                return resumeAllowed ? Resume : Stay;
            if (row == 1) {
                if (!resumeAllowed)
                    return New;
                open(Confirm);
            } else if (row == 2)
                open(SettingsPage);
            else if (row == 3)
                open(Credits);
            else
                return Quit;
            break;
        case Confirm:
            if (!row)
                open(Home, 1);
            else if (journal.restart())
                return New;
            else
                failed = true;
            break;
        case Pause:
            if (!row)
                return Resume;
            if (row == 1)
                open(Map);
            if (row == 2)
                open(Diary);
            if (row == 3)
                open(SettingsPage);
            if (row == 4)
                return Replay;
            if (row == 5) {
                root = Home;
                resumeAllowed = true;
                open(Home);
            }
            break;
        case SettingsPage:
            if (row == 3) {
                prefs.captions = !prefs.captions;
                edited = true;
                failed = false;
            } else if (row == guideRow)
                open(Guide);
            else if (row == guideRow + 1) {
                Tale::Command back{};
                back.back = true;
                return input(back, 0, false, false, prefs, journal, sound);
            } else if (row == 4)
                return Display;
            break;
        case Guide:
            open(SettingsPage, guideRow);
            break;
        case Credits:
            open(Home, 3);
            break;
        default:
            break;
        }
        return Stay;
    }

    static void atlas(Interface::Canvas u, const Journey &j, const Motion &m) {
        using namespace Interface;
        using namespace Ruins;
        u.panel(140, 100, 1640, 880);
        u.header(201, "Ruínas do Silêncio");
        u.icon(Chart, 554, 155);
        int x0 = 1000001, x1 = -1000001, y0 = x0, y1 = x1;
        for (int i = 0; i < Count; i++)
            if (j.visits & (1 << i)) {
                auto &l = level(i);
                x0 = std::min(x0, l.mapX);
                x1 = std::max(x1, l.mapX + l.w);
                y0 = std::min(y0, l.mapY);
                y1 = std::max(y1, l.mapY + l.h);
            }
        if (x1 <= x0 || y1 <= y0)
            return;
        float scale = std::min(1080.f / (x1 - x0), 552.f / (y1 - y0));
        int ox = 760 - int((x1 - x0) * scale / 2), oy = 554 - int((y1 - y0) * scale / 2);
        auto pos = [&](int i) {
            auto &l = level(i);
            return SDL_Rect{ox + int((l.mapX - x0) * scale), oy + int((l.mapY - y0) * scale),
                            int(l.w * scale), int(l.h * scale)};
        };
        static const char *names[] = {"Nascente", "Átrio do Sino", "Ponte", "Abismo",  "Arquivo",
                                      "Canal",    "Jardim",        "Coro",  "Vigília", "Santuário"};
        Ink ink{u.dst, 0, 0, 1};
        for (int i = 0; i < Count; i++)
            if (j.visits & (1 << i)) {
                auto a = pos(i);
                unsigned tone = i == m.site ? aqua : gold;
                u.rect(a.x + 3, a.y + 3, a.w - 6, a.h - 6, tone);
                u.rect(a.x + 5, a.y + 5, a.w - 10, a.h - 10, i == m.site ? 0x1d4752 : 0x263142);
                auto &l = level(i);
                // The silhouette uses the same solid and one-way spans as gameplay.
                // Hide internal details for a room with an undiscovered hidden exit.
                bool privatePath = false;
                for (int k = 0; k < l.n; k++)
                    if (l.points[k].hidden && !(j.flags & Discovered))
                        privatePath = true;
                int span = a.w - 10, rise = a.h - 10;
                if (span < 1 || rise < 1)
                    continue;
                if (!privatePath)
                    for (int k = 0; k < l.count; k++) {
                        const auto &b = l.blocks[k];
                        int x = std::max(0, b.x), y = std::max(0, b.y);
                        int right = std::min(l.w, b.x + b.w), floor = std::min(l.h, b.y + b.h);
                        if (x >= right || y >= floor)
                            continue;
                        int x1 = x * span / l.w, y1 = y * rise / l.h;
                        u.rect(a.x + 5 + x1, a.y + 5 + y1, std::max(1, right * span / l.w - x1),
                               std::max(1, floor * rise / l.h - y1), b.ledge ? 0x94ada8 : 0x111a28);
                    }
                u.text(Label, a.x + 20, a.y + 32, std::string(1, char('A' + i)), tone, 2);
                u.text(Label, 1350, 316 + i * 54, std::string(1, char('A' + i)) + "   " + names[i], tone);
                if (i == j.checkpoint) {
                    auto seat = l.find(Seat);
                    if (seat)
                        u.icon(Pointer, a.x + 5 + seat->x * span / l.w - 18,
                               a.y + 5 + seat->y * rise / l.h - 13);
                }
                if (i == m.site) {
                    int x = a.x + 5 + int(span * m.x / l.w), y = a.y + 5 + int(rise * (m.y - 110) / l.h);
                    ink.diamond(x, y, 9, 13, 0x101321);
                    ink.diamond(x, y, 6, 9, 0xe5fffb);
                }
            }
        for (int i = 0; i < Count; i++)
            if (j.visits & (1 << i)) {
                auto &l = level(i);
                auto a = pos(i);
                for (int k = 0; k < l.n; k++) {
                    auto &p = l.points[k];
                    if (p.kind != Exit || p.target < 0 || !(j.visits & (1 << p.target)) || !p.open(j.flags) ||
                        (p.hidden && !(j.flags & Discovered)))
                        continue;

                    auto to = level(p.target).find(Exit, p.id);
                    if (to && to->hidden && !(j.flags & Discovered))
                        continue;
                    int x = a.x + int(p.x * scale), y = a.y + int(p.y * scale);
                    // Mark the facing edge of each room, never draw a route through unknown rooms.
                    if (p.side == Left || p.side == Right) {
                        x = p.side == Left ? a.x : a.x + a.w;
                        u.rect(x - 11, y - 4, 22, 8, bright);
                    } else if (p.side == Bottom || p.side == Top) {
                        y = p.side == Top ? a.y : a.y + a.h;
                        u.rect(x - 4, y - 11, 8, 22, bright);
                    }
                }
            }
        u.center(Small, 910, promptMap(), muted);
    }
    static const char *promptMap() {
        return "Turquesa   ·   Sala atual           Estrela   ·   Descanso           Traços   ·   Passagens "
               "abertas";
    }
    void draw(unsigned *dst, const Journey &j, const Motion &m, const NpcArt &npc, const Preferences &prefs,
              bool full) const {
        using namespace Interface;
        Canvas u{dst};
        const char *back = pad ? "Círculo   ·   Voltar" : "Esc   ·   Voltar";
        const char *help = pad ? "Direcional   ·   Selecionar       Cruz   ·   Confirmar"
                               : "Setas   ·   Selecionar       Enter   ·   Confirmar";
        if (page == Home) {
            u.text(Title, 152, 275, "Travessia");
            u.icon(Divider, 148, 294);
            const char *items[] = {"Continuar", "Novo jogo", "Opções", "Créditos", "Sair"};
            for (int k = 0; k < homeRows; k++) {
                int y = 418 + k * 82;
                if (row == k)
                    u.icon(Focus, 157, y - 49);
                u.text(Menu, 205, y, items[k],
                       k == row                   ? bright
                       : k == 0 && !resumeAllowed ? 0x777e87
                                                  : ivory);
            }
            u.text(Small, 158, 1004, help, muted);
            return;
        }
        u.rect(0, 0, width, height, 0x07101d, 198);
        if (page == Map) {
            atlas(u, j, m);
            u.text(Small, 227, 213, back, muted);
            return;
        }
        if (page == Diary) {
            npc.diary(dst, j.journal.current.story(), row);
            return;
        }
        if (page == Pause) {
            u.panel(582, 142, 756, 800);
            u.header(251, "Pausa");
            const char *items[] = {"Continuar", "Mapa",           "Diário",
                                   "Opções",    "Rever abertura", "Voltar ao título"};
            for (int k = 0; k < 6; k++) {
                int y = 348 + 77 * k;
                if (row == k)
                    u.icon(Focus, 715, y - 49);
                u.center(Body, y, items[k], k == row ? bright : muted);
            }
            u.center(Small, 876, help, muted);
        } else if (page == SettingsPage) {
            u.panel(420, 130, 1080, 820);
            u.header(230, "Opções");
            u.icon(Key, 782, 180);
            const char *items[] = {"Volume geral", "Música", "Efeitos sonoros", "Legendas",
#ifdef _WIN32
                                   "Tela cheia",
#endif
                                   "Controles",    "Voltar"};
            for (int k = 0; k < count(); k++) {
                int y = 335 + k * 79;
                unsigned color = k == row ? bright : ivory;
                if (k == row) {
                    u.rect(484, y - 46, 952, 70, 0x243443);
                    u.icon(Pointer, 494, y - 23);
                }
                u.text(Body, 550, y, items[k], color);
                if (k < 3) {
                    int end = 996 + prefs.gain[k] * 235 / 100;
                    u.rect(996, y - 14, 235, 9, 0x3b424c);
                    u.rect(996, y - 14, end - 996, 9, gold);
                    Ink{dst, 0, 0, 1}.diamond(end, y - 10, 10, 12, bright);
                    char pct[12];
                    snprintf(pct, sizeof pct, "%d%%", prefs.gain[k]);
                    u.text(Small, 1370, y, pct, color, 1);
                } else if (k < guideRow)
                    u.text(Small, 1370, y,
                           k == 3 ? (prefs.captions ? "Ativadas" : "Desativadas")
                                  : (full ? "Ativada" : "Desativada"),
                           color, 1);
            }
            u.center(Small, 897,
                     failed    ? "Falha ao salvar ajustes. Volte para sair sem gravar."
                     : row < 3 ? (pad ? "Esquerda e direita   ·   Ajustar       Círculo   ·   Voltar"
                                      : "Esquerda e direita   ·   Ajustar       Esc   ·   Voltar")
                               : help,
                     muted);
        } else if (page == Confirm) {
            u.panel(390, 258, 1140, 564);
            u.header(365, "Novo jogo");
            u.center(Body, 470, "Iniciar outra jornada e substituir o progresso atual?");
            u.center(Small, 525,
                     failed ? "Falha ao salvar. A jornada foi mantida."
                            : "O último salvamento válido será copiado antes do reinício.",
                     muted);
            u.icon(Focus, 715, 588 + row * 83);
            u.center(Body, 637, "Cancelar", !row ? bright : muted);
            u.center(Body, 720, "Iniciar novo jogo", row ? bright : muted);
        } else if (page == Guide) {
            u.panel(360, 104, 1200, 872);
            u.header(202, "Controles");
            const char *actions[] = {"Mover",     "Saltar", "Dash",  "Atacar",    "Curar",
                                     "Interagir", "Diário", "Pausa", "Confirmar", "Voltar"};
            const char *kb[] = {"A / D", "Espaço", "K", "J", "Q", "E", "Tab", "P / Esc", "Enter", "Esc"};
            const char *ds[] = {"Direcional / analógico",
                                "Cruz",
                                "R1",
                                "Quadrado",
                                "L2",
                                "Cima",
                                "R2",
                                "Touchpad",
                                "Cruz",
                                "Círculo"};
            for (int k = 0; k < 10; k++) {
                int y = 307 + k * 55;
                u.text(Label, 448, y, actions[k], ivory);
#ifndef PS4
                u.text(Small, 807, y, kb[k], muted);
#endif
                u.text(Small, 1460, y, ds[k], bright, 1);
            }
            u.center(Small, 916, back, muted);
        } else {
            u.panel(470, 130, 980, 830);
            u.header(255, "Créditos");
            u.icon(Emblem, 928, 340);
            u.center(Heading, 522, "Travessia");
            u.center(Body, 610, "Cormorant Garamond e Lora", ivory);
            u.center(Small, 663, "SIL Open Font License 1.1", muted);
            u.center(Small, 755, "SDL2   ·   FFmpeg   ·   stb_image   ·   LDtk", muted);
            u.center(Small, 876, back, muted);
        }
    }
};
