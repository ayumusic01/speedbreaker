// SpeedBreaker runtime. GPL-3.0-or-later (see COPYING).
//
// Which release of the game runs: the USA disc's default.xex, the European
// (PAL, Spanish) one, the European (PAL, German) one or the Chinese (NTSC)
// one, chosen at startup by the installed default.xex's SHA-256
// (install/manifest.h) before any guest code runs.
//
// The other releases are the USA build's source built for their market: the
// same functions with a few changed, laid out in pieces shifted by up to
// 0x590 bytes, .data and .bss moved in pieces (the Chinese one, whose boot
// passes language 9 and whose movies are NTSC English; the Spanish and German
// ones use "_pal" movies and their own speech). Each release's own recompiled
// code (ppc-pal-es/, ppc-pal-de/ or ppc-zh-cn/, generated from the player's
// disc with config/<region>/, put in namespace pal_es, pal_de or zh_cn by
// scripts/region_ppc.py) links beside the USA's (ppc/) when the build has it
// (SB_PAL_ES=1, SB_PAL_DE=1, SB_ZH_CN=1). The runtime is written against the
// USA addresses:
//   - a hook is SB_HOOK(sub_X) { ... SB_ORIGINAL(sub_X)(ctx, base); ... }:
//     each other release's calls to its own copy of the function reach the
//     same hook (a forwarder overrides that copy), and SB_ORIGINAL calls the
//     running region's recompiled body;
//   - a guest address the runtime names (a global, a return address, a
//     constant) goes through region::Addr(usa), the running region's
//     (pal_es_addresses.inc, pal_de_addresses.inc, zh_cn_addresses.inc:
//     survey/region_map.py maps every one the sources name and checks the
//     bytes there match; tests/region_addresses_check.py keeps each table
//     complete).
// With the USA release running, Addr is the address itself and SB_ORIGINAL the
// USA body: the USA game behaves exactly as before.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

struct PPCFuncMapping;

namespace region
{
    enum class Release : uint8_t
    {
        Usa,
        PalEs,
        PalDe,
        ZhCn,
    };

    namespace detail
    {
        inline Release g_release = Release::Usa;
        // The running release's address for `usa` (its table).
        uint32_t PalAddr(uint32_t usa);
    }

    inline Release Current()
    {
        return detail::g_release;
    }

    inline bool IsPalEs()
    {
        return detail::g_release == Release::PalEs;
    }

    inline bool IsPalDe()
    {
        return detail::g_release == Release::PalDe;
    }

    inline bool IsZhCn()
    {
        return detail::g_release == Release::ZhCn;
    }

    // Any non-USA executable: it boots in its disc's own language (game/
    // language.h's BootLanguageFor) and needs its own address table.
    inline bool IsNonUsa()
    {
        return detail::g_release != Release::Usa;
    }

    // Only the European (PAL) executables: they ask for "_pal" movies
    // themselves and carry their own language's movies and speech (the
    // Chinese disc is NTSC, with English movies and speech).
    inline bool IsPal()
    {
        return IsPalEs() || IsPalDe();
    }

    // Whether this build has the release's recompiled code.
    bool Available(Release release);

    // "usa", "pal-es", "pal-de", "zh-cn" (install/manifest.h's region ids);
    // "USA", "Europe (PAL, Spanish)", "Europe (PAL, German)", "Chinese (NTSC)".
    std::string_view Id(Release release);
    std::string_view Name(Release release);
    // The release with that manifest region id, if any.
    bool FromId(std::string_view id, Release& release);

    // Before any guest code runs (main.cpp, after reading default.xex), and
    // only for an Available release: switches the indirect-call table
    // (kernel/memory.cpp) to the release's functions.
    void Select(Release release);

    // The running release's guest address for a USA one the runtime names.
    // Every address the sources name is in each region's table; one that
    // isn't (a computed address passed by mistake) is logged once and
    // returned as is.
    inline uint32_t Addr(uint32_t usa)
    {
        return IsNonUsa() ? detail::PalAddr(usa) : usa;
    }

    // The running release's recompiled functions (guest -> host), and its
    // code's extent (the indirect-call table covers it).
    const PPCFuncMapping* FuncMappings();
    uint64_t CodeBase();
    uint64_t CodeSize();

    // The region tables themselves (tests). The German and Chinese ones are
    // empty in a build without their code (no SB_PAL_DE / SB_ZH_CN).
    struct AddressPair
    {
        uint32_t usa, pal;
    };
    const AddressPair* PalEsTable(size_t& count);
    const AddressPair* PalDeTable(size_t& count);
    const AddressPair* ZhCnTable(size_t& count);
}

#define SB_CAT2(a, b) a##b
#define SB_CAT(a, b) SB_CAT2(a, b)

// Per PAL release: SB_<R>_sub_<USA> -> sub_<PAL> for every function the
// runtime names (pal_<r>_names.h, written by survey/region_map.py), the
// forwarder that makes that release's own copy of a hooked function (weak)
// call the hook, and its part of SB_ORIGINAL's choice.
#if SB_PAL_ES
#include "pal_es_names.h"
#define SB_PAL_ES_SUB(name) SB_CAT(SB_PAL_ES_, name)
#define SB_PAL_ES_IMP(name) SB_CAT(__imp__, SB_PAL_ES_SUB(name))
#define SB_PAL_ES_FORWARD(name) \
    namespace pal_es \
    { \
        PPC_FUNC(SB_PAL_ES_IMP(name)); \
        PPC_FUNC(SB_PAL_ES_SUB(name)) { ::name(ctx, base); } \
    }
#define SB_PAL_ES_ORIGINAL(name) ::region::IsPalEs() ? pal_es::SB_PAL_ES_IMP(name) :
#else
#define SB_PAL_ES_FORWARD(name)
#define SB_PAL_ES_ORIGINAL(name)
#endif

#if SB_PAL_DE
#include "pal_de_names.h"
#define SB_PAL_DE_SUB(name) SB_CAT(SB_PAL_DE_, name)
#define SB_PAL_DE_IMP(name) SB_CAT(__imp__, SB_PAL_DE_SUB(name))
#define SB_PAL_DE_FORWARD(name) \
    namespace pal_de \
    { \
        PPC_FUNC(SB_PAL_DE_IMP(name)); \
        PPC_FUNC(SB_PAL_DE_SUB(name)) { ::name(ctx, base); } \
    }
#define SB_PAL_DE_ORIGINAL(name) ::region::IsPalDe() ? pal_de::SB_PAL_DE_IMP(name) :
#else
#define SB_PAL_DE_FORWARD(name)
#define SB_PAL_DE_ORIGINAL(name)
#endif

#if SB_ZH_CN
#include "zh_cn_names.h"
#define SB_ZH_CN_SUB(name) SB_CAT(SB_ZH_CN_, name)
#define SB_ZH_CN_IMP(name) SB_CAT(__imp__, SB_ZH_CN_SUB(name))
#define SB_ZH_CN_FORWARD(name) \
    namespace zh_cn \
    { \
        PPC_FUNC(SB_ZH_CN_IMP(name)); \
        PPC_FUNC(SB_ZH_CN_SUB(name)) { ::name(ctx, base); } \
    }
#define SB_ZH_CN_ORIGINAL(name) ::region::IsZhCn() ? zh_cn::SB_ZH_CN_IMP(name) :
#else
#define SB_ZH_CN_FORWARD(name)
#define SB_ZH_CN_ORIGINAL(name)
#endif

#if SB_PAL_ES || SB_PAL_DE || SB_ZH_CN
// A hook of the recompiled function `name` (sub_<USA address>), followed by
// its body: declares the original in every release, and makes each
// release's own copy of the function (weak) call this hook.
#define SB_HOOK(name) \
    extern "C" PPC_FUNC(__imp__##name); \
    PPC_FUNC(name); \
    SB_PAL_ES_FORWARD(name) \
    SB_PAL_DE_FORWARD(name) \
    SB_ZH_CN_FORWARD(name) \
    PPC_FUNC(name)

// The running release's recompiled body of the hooked function `name`.
#define SB_ORIGINAL(name) (SB_PAL_ES_ORIGINAL(name) SB_PAL_DE_ORIGINAL(name) SB_ZH_CN_ORIGINAL(name) __imp__##name)
#else
#define SB_HOOK(name) \
    extern "C" PPC_FUNC(__imp__##name); \
    PPC_FUNC(name)
#define SB_ORIGINAL(name) __imp__##name
#endif
