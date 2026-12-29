#pragma once
#include "region.h"
#include "abilities.h"
#ifdef _WIN32
#include <SDL2/SDL_rwops.h>
#endif
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#ifdef PS4
#include <orbis/SaveData.h>
#include <orbis/Sysmodule.h>
#include <orbis/UserService.h>
#endif

// Alternate two complete records. A short write cannot destroy the last valid rest.
struct Journal {
    struct Record {
        uint32_t format = 0x16400000, revision = 0, rest = Ruins::Spring, flags = 0, check = 0;
        uint32_t sum() const { return format ^ (revision * 16777619u) ^ (rest * 8191u) ^ (flags * 719u); }
        // v14 keeps the two 20-byte slots. Never expose the upper bits to gameplay.
        unsigned story() const { return flags >> 13; }
        int region() const { return flags & (Ruins::Limit - 1); }
        // v15 uses ten low bits of the format word for the explored rooms.
        bool progression() const {return (format & ~0x1fffffu)==0x16400000u;}
        bool mapped() const {return progression() || (format & ~1023u)==0x15555000u;}
        unsigned rooms() const {return mapped()?format&1023u:1u<<rest;}
        Abilities::Mask powers() const {return progression() ? (format >> 10) & 255u : revision ? Abilities::legacy : 0u;}
        unsigned inactive() const {return progression() ? (format >> 18) & 7u : 0u;}
        bool valid() const {
            return (mapped() || format == 0x11555254 || format == 0x12555254 || format == 0x13555254 || format == 0x14555254) &&
                   rest < Ruins::Count && Ruins::canRest(rest) &&
                   flags < (mapped() || format == 0x14555254 ? (1u << 30) : format == 0x11555254   ? 64u
                            : format == 0x12555254 ? 128u
                                                   : uint32_t(Ruins::Limit)) &&
                   revision && check == sum();
        }
    };
    Record current;
    unsigned visited=0;
    char folder[1024]{};
    bool available = false;
    // Use the platform's per-user container. Tests can supply a temporary directory.
    bool open(const char *base) {
        if (!base || !*base || strlen(base) >= sizeof(folder) - 32)
            return false;
        current=Record{};
        strcpy(folder, base);
        available = true;
        for (int i = 0; i < 2; i++) {
            Record r;
            if (transfer(r, i, false) && r.valid() && r.revision > current.revision)
                current = r;
        }
        if (current.format == 0x11555254 && (current.flags & (Ruins::Gate | Ruins::Passage)))
            current.flags |= Ruins::Gate | Ruins::Passage;
        current.check=current.sum();
        visited=current.rooms();
        return true;
    }
    bool restart(){
        if(!available || (current.revision && !transfer(current,3,true)))return false;
        unsigned prior=visited;
        visited=1;
        if(commit(Ruins::Spring,0,0,0,0))return true;
        visited=prior;
        return false;
    }
    bool commit(int rest, int flags) { return commit(rest, flags, current.story()); }
    bool commit(int rest, int flags, unsigned story) {
        return commit(rest,flags,story,current.powers(),current.inactive());
    }
    bool commit(int rest, int flags, unsigned story, Abilities::Mask powers, unsigned inactive) {
        static_assert(Ruins::Limit == 8192 && sizeof(Record)==20, "Migrate the save before extending flags");
        if (unsigned(flags)>=Ruins::Limit || story >= (1u<<17) || (powers & ~Abilities::saved) || inactive > 7) return false;
        Record r;
        r.format=0x16400000u|(visited&1023u)|(powers<<10)|(inactive<<18);
        r.rest = rest;
        r.flags = unsigned(flags) | (story << 13);
        r.revision = current.revision + 1;
        r.check = r.sum();
        if (!available || !r.valid() || !transfer(r, r.revision & 1, true))
            return false;
        current = r;
        return true;
    }
    bool transfer(Record &r, int slot, bool write) {
        const char *base = folder;
#ifdef PS4
        static bool ready = []() {
            sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SAVE_DATA);
            return sceSaveDataInitialize3(0) >= 0;
        }();
        OrbisSaveDataMount2 mount{};
        OrbisSaveDataDirName name = {"RUINASGB"};
        OrbisSaveDataMountResult result{};
        if (!ready || sceUserServiceGetInitialUser(&mount.userId) < 0)
            return false;
        mount.dirName = &name;
        mount.blocks = ORBIS_SAVE_DATA_BLOCKS_MIN2;
        mount.mountMode = ORBIS_SAVE_DATA_MOUNT_MODE_RDWR | ORBIS_SAVE_DATA_MOUNT_MODE_CREATE2;
        if (sceSaveDataMount2(&mount, &result) < 0)
            return false;
        base = result.mountPathName;
#endif
        char path[1080];
        if(slot==2)snprintf(path,sizeof path,"%s/interface.cfg",base);
        else if(slot==3)snprintf(path,sizeof path,"%s/antes-do-reinicio.sav",base);
        else snprintf(path, sizeof path, "%s/ruinas-%d.sav", base, slot);
        bool ok = false;
#ifdef _WIN32
        // SDL uses a wide path internally, including non-ASCII Windows profile names.
        SDL_RWops *file = SDL_RWFromFile(path, write ? "wb" : "rb");
        if (file) {
            ok = write ? SDL_RWwrite(file, &r, sizeof r, 1) == 1 : SDL_RWread(file, &r, sizeof r, 1) == 1;
            if (SDL_RWclose(file))
                ok = false;
        }
#else
        FILE *file = fopen(path, write ? "wb" : "rb");
        if (file) {
            ok = write ? fwrite(&r, sizeof r, 1, file) == 1 : fread(&r, sizeof r, 1, file) == 1;
            if (fclose(file))
                ok = false;
        }
#endif
#ifdef PS4
        OrbisSaveDataMountPoint point{};
        memcpy(point.data, result.mountPathName, sizeof point.data);
        if (sceSaveDataUmount(&point) < 0)
            ok = false;
#endif
        return ok;
    }
};
