// SPDX-License-Identifier: GPL-3.0-only
#include "picture.h"

#include <stdexcept>
#include <utility>

namespace toki {

Drawings::Drawings(std::vector<uint8_t> file)
    : m_file(std::move(file)) {
    if (m_file.size() != kSize) {
        throw std::runtime_error("the game's drawings are not the size they should be");
    }
}

} // namespace toki
