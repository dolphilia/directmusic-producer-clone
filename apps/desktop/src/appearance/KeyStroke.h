#pragma once

namespace desktop {

struct KeyStroke {
    char16_t character = 0;
    bool shift = false, control = false, option = false, command = false;

    bool unmodified() const { return !(shift || control || option || command); }
    bool operator==(const KeyStroke&) const = default;
};

}
