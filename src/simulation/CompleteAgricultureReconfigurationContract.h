#pragma once

#include <cstdint>

namespace openemperor::simulation {
// Explicit successor only. The existing eight-row retirement journal and all
// stock, transport and lifetime authorities retain their existing owners.
inline constexpr const char* complete_agriculture_reconfiguration_contract=
    "authored-complete-agriculture-reconfiguration-v1";
inline constexpr std::uint32_t complete_agriculture_reconfiguration_revision=1;
} // namespace openemperor::simulation
