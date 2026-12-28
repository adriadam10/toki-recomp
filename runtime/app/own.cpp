// SPDX-License-Identifier: GPL-3.0-only
#include "own.h"

#include "app.h"

namespace own {

int Columns() { return toki::kWidth + (app::g_values.wide ? 2 * toki::kSide : 0); }

SDL_Point Show(const toki::Board &board, const toki::Drawings &drawings, bool between, float part, uint32_t *out) {
    const toki::Level level = board.Level();
    if (between) {
        board.picture.ComposeBetween(drawings, app::g_values.wide ? &level : nullptr, part, out);
        return {Columns() * toki::kFine, toki::kHeight * toki::kFine};
    }
    if (app::g_values.wide) board.picture.ComposeWide(drawings, level, out);
    else board.picture.Compose(drawings, out);
    return {Columns(), toki::kHeight};
}

toki::Controls Say(const uint32_t (&held)[controls::kPlayers], const uint32_t (&before)[controls::kPlayers], uint16_t switches) {
    toki::Controls out;
    out.switches = switches;
    for (int player = 0; player < controls::kPlayers; player++) {
        out.players &= static_cast<uint16_t>(~((held[player] & 0x3F) << (8 * player)));  // (the same bits as controls.h's)
        if (held[player] & controls::Start) out.starts &= static_cast<uint16_t>(~(0x08 << player));
        if (held[player] & ~before[player] & controls::Coin) out.coins |= static_cast<uint8_t>(1 << player);
    }
    return out;
}

}  // namespace own
