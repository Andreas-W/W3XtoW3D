// W3dWriter.h — build Generals .W3D chunk trees from parsed W3X assets.
//
// Names written into the 16-byte W3D name fields (and the referenced hierarchy
// name) are taken from the caller, so renaming is applied consistently across
// the skeleton and every animation that references it.
#pragma once

#include "ChunkTree.h"
#include "W3xModel.h"

#include <string>

namespace w3x {

// Build a W3D_CHUNK_HIERARCHY chunk for `h`, naming the hierarchy `hierName`.
w3d::W3dChunk buildHierarchyChunk(const Hierarchy& h, const std::string& hierName);

// Build a W3D_CHUNK_ANIMATION chunk for `a`, naming it `animName` and pointing
// its HierarchyName at `hierName`.
w3d::W3dChunk buildAnimationChunk(const Animation& a, const std::string& animName,
                                  const std::string& hierName);

} // namespace w3x
