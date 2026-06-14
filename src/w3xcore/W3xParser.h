// W3xParser.h — parse a .w3x (EALA XML asset) file into the W3xModel structs.
#pragma once

#include "W3xModel.h"

#include <string>

namespace w3x {

// What kind of asset a .w3x file primarily declares.
enum class AssetKind { Unknown, Hierarchy, Animation };

struct ParseResult {
    AssetKind   kind = AssetKind::Unknown;
    Hierarchy   hierarchy; // valid when kind == Hierarchy
    Animation   animation; // valid when kind == Animation
    bool        ok = false;
    std::string error;
};

// Parse the file at `path`. Detects whether it declares a W3DHierarchy or a
// W3DAnimation and fills the matching field of the result.
ParseResult parseW3x(const std::string& path);

} // namespace w3x
