#include "core/GameTypes.h"

namespace elymon {

namespace {
constexpr const char* kElementNames[] = {"Fire",  "Ice",     "Water", "Earth", "Lightning", "Poison", "Magma",
                                         "Glacial", "Tidal", "Quake", "Thunder", "Blight",  "Neutral"};
}

const char* ElementName(Element element) {
    const int i = static_cast<int>(element);
    if (i < 0 || i >= static_cast<int>(Element::Count)) return "Neutral";
    return kElementNames[i];
}

Element ElementFromName(const std::string& name) {
    for (int i = 0; i < static_cast<int>(Element::Count); ++i) {
        if (name == kElementNames[i]) return static_cast<Element>(i);
    }
    return Element::Neutral;
}

}  // namespace elymon
