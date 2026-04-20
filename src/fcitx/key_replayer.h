#pragma once

#include <vector>

#include <fcitx/inputcontext.h>

#include "core/types.h"

namespace layoutrewrite::fcitxaddon {

class KeyReplayer {
public:
    void replay(fcitx::InputContext *input_context,
                const std::vector<layoutrewrite::core::OutputKey> &output) const;

private:
    fcitx::Key keyFromOutput(const layoutrewrite::core::OutputKey &output) const;
};

} // namespace layoutrewrite::fcitxaddon
