// SpeedBreaker runtime. GPL-3.0-or-later (see COPYING). See l10n.h.
#include <stdafx.h>
#include "l10n.h"

#include <region/region.h>

#include <unordered_map>

namespace ui::l10n
{
    namespace
    {
        // Built once on the first lookup; the keys are literals, so the
        // string_views need no copies.
        const std::unordered_map<std::string_view, const char*>& Table()
        {
            static const auto table = [] {
                std::unordered_map<std::string_view, const char*> t;
                t.reserve(kStringCount * 2);
                for (size_t i = 0; i < kStringCount; i++)
                    t.emplace(kStrings[i].en, kStrings[i].zh);
                return t;
            }();
            return table;
        }
    }

    bool Chinese()
    {
        return region::IsZhCn();
    }

    const char* T(const char* en)
    {
        if (!en || !Chinese())
            return en;
        const auto& table = Table();
        const auto it = table.find(en);
        return it == table.end() ? en : it->second;
    }

    std::string S(std::string_view en)
    {
        if (Chinese())
        {
            const auto& table = Table();
            const auto it = table.find(en);
            if (it != table.end())
                return it->second;
        }
        return std::string(en);
    }

    const char* Desc(settings::Id, const char* en)
    {
        return T(en);
    }
}
