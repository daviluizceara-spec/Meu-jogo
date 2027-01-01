#pragma once
#include "region.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <utility>
#ifdef _WIN32
#include <SDL2/SDL_rwops.h>
#include <SDL2/SDL_stdinc.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef near
#undef far
#else
#include <unistd.h>
#endif
#ifdef PS4
#include <orbis/SaveData.h>
#include <orbis/UserService.h>
#include <orbis/Sysmodule.h>
#endif

namespace SaveKeys {
// These lists translate the original quest and combat rules to names on disk.
// Room visits and data-driven world events are separate, growable collections.
constexpr const char *region[] = {
    "ruinas.escada", "ruinas.raizes", "ruinas.pena", "ruinas.vitoria",
    "ruinas.porta-oculta", "ruinas.coro", "ruinas.presilha", "ruinas.balsa",
    "ruinas.carrilhao", "ruinas.vento", "ruinas.vidro", "ruinas.eco", "ruinas.pluma"
};
constexpr const char *story[] = {
    "peregrino.registro", "arquivista.atrio", "arquivista.ponte", "arquivista.coro",
    "jardineira.nascente", "jardineira.canal", "jardineira.jardim",
    "barqueiro.ponte", "barqueiro.canal", "peregrino.aceita", "peregrino.concluida",
    "arquivista.aceita", "arquivista.concluida", "jardineira.aceita",
    "jardineira.concluida", "barqueiro.aceita", "barqueiro.concluida"
};
constexpr const char *power[] = {"dash", "cortes", "parede", "pogo", "reserva", nullptr, nullptr, nullptr,
                                nullptr, nullptr, nullptr, nullptr, "corda"};
constexpr const char *inactive[] = {"vento", "vidro", "eco"};
template<size_t N> unsigned project(const Ruins::WorldEvents &keys, const char *const (&ids)[N]) {
    unsigned bits = 0;
    for (size_t i = 0; i < N; ++i)
        if (ids[i] && keys.count(ids[i])) bits |= 1u << i;
    return bits;
}
template<size_t N> void update(Ruins::WorldEvents &keys, const char *const (&ids)[N], unsigned bits) {
    for (size_t i = 0; i < N; ++i)
        if (ids[i]) {
            if (bits & (1u << i)) keys.insert(ids[i]); else keys.erase(ids[i]);
        }
}
}

// The settings record is unchanged. Campaign data lives in separate files.
struct PreferenceRecord {
    uint32_t format = 0, revision = 0, rest = 0, flags = 0, check = 0;
    uint32_t sum() const { return format ^ (revision * 16777619u) ^ (rest * 8191u) ^ (flags * 719u); }
};
static_assert(sizeof(PreferenceRecord) == 20, "Settings format");

struct Journal {
    struct Record {
        uint32_t revision = 0;
        unsigned marks = 0;
        int rest = -1;
        std::set<int> visited;
        Ruins::WorldEvents progress, quests, learned, unequipped, events;
        unsigned flags = 0, narrative = 0, techniques = 0, inventory = 0;
        int region() const { return flags; }
        unsigned story() const { return narrative; }
        Abilities::Mask powers() const { return techniques; }
        unsigned inactive() const { return inventory; }
        bool valid() const { return revision && Ruins::canRest(rest); }
        void project() {
            flags = SaveKeys::project(progress, SaveKeys::region);
            narrative = SaveKeys::project(quests, SaveKeys::story);
            techniques = SaveKeys::project(learned, SaveKeys::power);
            inventory = SaveKeys::project(unequipped, SaveKeys::inactive);
        }
    };
    Record current;
    std::set<int> visited;
    Ruins::WorldEvents events;
    char folder[1024]{};
    bool available = false;
    unsigned marks = 0;
    static constexpr unsigned marksCap = 99999;
    static constexpr size_t maxBytes = 1024 * 1024;

    bool open(const char *base) {
        *this = Journal{};
        current.rest = Ruins::world().start;
        if (!base || !*base || strlen(base) >= sizeof(folder) - 32) return false;
        strcpy(folder, base);
        available = true;
        for (int slot = 0; slot < 2; ++slot) {
            Record found;
            std::string bytes;
            if (transfer(slotName(slot), bytes, false) && decode(bytes, found) &&
                found.revision > current.revision)
                current = std::move(found);
        }
        visited = current.visited;
        events = current.events;
        marks = current.marks;
        return true;
    }
    bool restart() {
        if (!available) return false;
        if (current.valid()) {
            auto bytes = encode(current);
            if (!transfer("antes-do-reinicio.mundo", bytes, true)) return false;
        }
        Record fresh;
        fresh.rest = Ruins::world().start;
        fresh.visited.insert(fresh.rest);
        fresh.revision = current.revision + 1;
        return publish(std::move(fresh));
    }
    bool commit(int rest, int flags) { return commit(rest, flags, current.story()); }
    bool commit(int rest, int flags, unsigned story) {
        return commit(rest, flags, story, current.powers(), current.inactive());
    }
    bool commit(int rest, int flags, unsigned story, Abilities::Mask powers, unsigned inactive) {
        if (!available || !Ruins::canRest(rest) || unsigned(flags) >= Ruins::Limit ||
            story >= (1u << 17) || (powers & ~Abilities::saved) || inactive > 7) return false;
        Record next = current;
        next.rest = rest;
        ++next.revision;
        next.visited = visited;
        next.visited.insert(rest);
        next.events = events;
        next.marks = marks;
        SaveKeys::update(next.progress, SaveKeys::region, flags);
        SaveKeys::update(next.quests, SaveKeys::story, story);
        SaveKeys::update(next.learned, SaveKeys::power, powers);
        SaveKeys::update(next.unequipped, SaveKeys::inactive, inactive);
        return publish(std::move(next));
    }
    bool publish(Record next) {
        if (!next.valid() || next.revision<=current.revision) return false;
        auto bytes = encode(next);
        Record checked;
        if (!decode(bytes, checked) || !transfer(slotName(next.revision & 1), bytes, true)) return false;
        next.project();
        current = std::move(next);
        visited = current.visited;
        events = current.events;
        marks = current.marks;
        return true;
    }
    bool preferences(PreferenceRecord &r, bool write) {
        std::string data;
        if (write) data.assign(reinterpret_cast<const char*>(&r), sizeof r);
        if (!transfer("interface.cfg", data, write) || data.size() != sizeof r) return false;
        if (!write) memcpy(&r, data.data(), sizeof r);
        return true;
    }

private:
    static const char *slotName(int index) { return index ? "mundo-1.sav" : "mundo-0.sav"; }
    static uint32_t checksum(const std::string &data, size_t from) {
        uint32_t value = 2166136261u;
        for (size_t i = from; i < data.size(); ++i)
            value = (value ^ static_cast<unsigned char>(data[i])) * 16777619u;
        return value;
    }
    static std::string encode(const Record &r) {
        std::string data = "TRAVESSIA-WORLD 1\n";
        data += "revision " + std::to_string(r.revision) + '\n';
        if (r.marks) data += "marks " + std::to_string(r.marks) + '\n';
        data += "rest " + Ruins::level(r.rest).key + '\n';
        auto field = [&](const char *type, const Ruins::WorldEvents &keys) {
            for (const auto &key : keys) data += std::string(type) + ' ' + key + '\n';
        };
        Ruins::WorldEvents keys;
        for (int id : r.visited) {
            if (!Ruins::world().contains(id)) return {};
            keys.insert(Ruins::level(id).key);
        }
        field("room", keys);
        field("progress", r.progress);
        field("quest", r.quests);
        field("ability", r.learned);
        field("unequipped", r.unequipped);
        field("event", r.events);
        auto check = checksum(data, 0);
        for (int i = 3; i >= 0; --i) data.insert(data.begin(), char(check >> (i * 8)));
        return data;
    }
    static bool decode(const std::string &data, Record &r) {
        constexpr char header[] = "TRAVESSIA-WORLD 1\n";
        if (data.size() > maxBytes || data.size() < 4 + sizeof header ||
            data.compare(4, sizeof header - 1, header)) return false;
        uint32_t check = 0;
        for (int i = 0; i < 4; ++i)
            check |= uint32_t(static_cast<unsigned char>(data[i])) << (i*8);
        if (check != checksum(data, 4)) return false;
        auto &world = Ruins::world();
        for (size_t pos = 4 + sizeof header - 1; pos < data.size();) {
            auto end = data.find('\n', pos);
            auto space = data.find(' ', pos);
            if (end == std::string::npos || space >= end || space - pos > 10 || end - space > 97) return false;
            auto type = data.substr(pos, space - pos);
            auto key = data.substr(space + 1, end - space - 1);
            pos = end + 1;
            if (!Ruins::validKey(key)) return false;
            if (type == "revision") {
                if (r.revision || key.size() > 10) return false;
                uint64_t value = 0;
                for (char ch : key) {
                    if (ch < '0' || ch > '9') return false;
                    value = 10 * value + ch - '0';
                }
                if (!value || value > UINT32_MAX) return false;
                r.revision = uint32_t(value);
            } else if (type == "marks") {
                if (r.marks || key.size() > 5 || key.front() == '0') return false;
                for (char digit : key) {
                    if (digit < '0' || digit > '9') return false;
                    r.marks = r.marks * 10 + digit - '0';
                }
                if (r.marks > marksCap) return false;
            } else if (type == "rest" || type == "room") {
                int id = world.find(key);
                if (id < 0) return false;
                if (type == "rest") {
                    if (r.rest >= 0 || !Ruins::canRest(id)) return false;
                    r.rest = id;
                } else if (!r.visited.insert(id).second) return false;
            } else {
                auto *set = type == "progress" ? &r.progress : type == "quest" ? &r.quests :
                            type == "ability" ? &r.learned : type == "unequipped" ? &r.unequipped :
                            type == "event" ? &r.events : nullptr;
                if (!set || !set->insert(key).second) return false;
            }
        }
        if (!r.valid() || !r.visited.count(r.rest)) return false;
        r.project();
        return true;
    }
    static bool replaceFile(const char *source,const char *target) {
#ifdef _WIN32
        auto from=reinterpret_cast<wchar_t *>(SDL_iconv_string("UTF-16LE","UTF-8",source,strlen(source)+1));
        auto to=reinterpret_cast<wchar_t *>(SDL_iconv_string("UTF-16LE","UTF-8",target,strlen(target)+1));
        const bool ok=from && to && MoveFileExW(from,to,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
        if(!ok && from)DeleteFileW(from);
        SDL_free(from);
        SDL_free(to);
        return ok;
#else
        if(rename(source,target)==0)return true;
        remove(source);
        return false;
#endif
    }

    bool transfer(const char *name, std::string &bytes, bool write) {
        const char *base = folder;
#ifdef PS4
        static bool ready = []() {
            sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SAVE_DATA);
            return sceSaveDataInitialize3(0) >= 0;
        }();
        OrbisSaveDataMount2 mount{};
        OrbisSaveDataDirName container = {"RUINASGB"};
        OrbisSaveDataMountResult result{};
        if (!ready || sceUserServiceGetInitialUser(&mount.userId) < 0) return false;
        mount.dirName = &container;
        mount.blocks = ORBIS_SAVE_DATA_BLOCKS_MIN2;
        mount.mountMode = ORBIS_SAVE_DATA_MOUNT_MODE_RDWR | ORBIS_SAVE_DATA_MOUNT_MODE_CREATE2;
        if (sceSaveDataMount2(&mount, &result) < 0) return false;
        base = result.mountPathName;
#endif
        char path[1080];
        snprintf(path, sizeof path, "%s/%s", base, name);
        char pending[1090];
        snprintf(pending,sizeof pending,"%s.tmp",path);
        const char *file=write?pending:path;
        bool ok = false;
        const char *mode = write ? "wb" : "rb";
#ifdef _WIN32
        // SDL resolves wide profile paths on Windows.
        if (auto f = SDL_RWFromFile(file, mode)) {
            if (write) ok = SDL_RWwrite(f, bytes.data(), 1, bytes.size()) == bytes.size();
            else {
                auto size = SDL_RWsize(f);
                if (size > 0 && size <= Sint64(maxBytes)) {
                    bytes.resize(size);
                    ok = SDL_RWread(f, &bytes[0], 1, bytes.size()) == bytes.size();
                }
            }
            if (SDL_RWclose(f)) ok = false;
        }
#else
        if (auto f = fopen(file, mode)) {
            if (write) ok = fwrite(bytes.data(),1,bytes.size(),f)==bytes.size() &&
                           fflush(f)==0 && fsync(fileno(f))==0;
            else if (!fseek(f, 0, SEEK_END)) {
                long size = ftell(f);
                if (size > 0 && size <= long(maxBytes) && !fseek(f, 0, SEEK_SET)) {
                    bytes.resize(size);
                    ok = fread(&bytes[0], 1, bytes.size(), f) == bytes.size();
                }
            }
            if (fclose(f)) ok = false;
        }
#endif
        if(write && ok) ok=replaceFile(pending,path);
#ifdef PS4
        OrbisSaveDataMountPoint point{};
        memcpy(point.data, result.mountPathName, sizeof point.data);
        if (sceSaveDataUmount(&point) < 0) ok = false;
#endif
        return ok;
    }
};
