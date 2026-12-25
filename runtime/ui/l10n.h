// SpeedBreaker runtime. GPL-3.0-or-later (see COPYING).
//
// The Chinese interface of the zh-cn branch: on the Chinese (NTSC) release
// (region::IsZhCn()) the settings menu, its help lines and its dialogs are
// drawn in Simplified Chinese. Other releases (USA, PAL-ES, PAL-DE) and any
// text without a translation show the English as before.
//
// Every translatable string keeps its English original as the key: T() looks
// it up in l10n_zh_cn.cpp's table and returns the Chinese, or the English
// itself when there is none. Option descriptions (settings.cpp) are looked
// up by their settings::Id, as their English originals are long paragraphs
// that change between versions.
//
// Format strings keep their placeholders in the same order as the English
// (printf's %s, %d; std::format's {}), so the callers stay unchanged.
#pragma once
#include <string>
#include <string_view>

#include <user/settings.h>

namespace ui::l10n
{
    // One translation: the English original and its Chinese text.
    struct Entry
    {
        const char* en;
        const char* zh;
    };

    // l10n_zh_cn.cpp: the translation table (defined there).
    extern const Entry kStrings[];
    extern const size_t kStringCount;

    // True on the Chinese (NTSC) release: the interface is drawn in Chinese.
    bool Chinese();

    // `en`'s Chinese text when Chinese() and the table has it; else `en`.
    const char* T(const char* en);
    // The same as a std::string, for text built at run time.
    std::string S(std::string_view en);
    // An option's description (settings::Option::description), by its id.
    const char* Desc(settings::Id id, const char* en);
}
