// W3xModel.h — in-memory representation of a parsed W3X asset.
//
// W3X is the EALA XML asset format used by C&C3 / C&C4 / RA3. We only model the
// two asset kinds needed to retarget animations onto a Generals skeleton:
//   * W3DHierarchy  (a skeleton: a list of pivots)
//   * W3DAnimation  (per-pivot keyframe channels referencing a hierarchy)
#pragma once

#include <string>
#include <vector>

namespace w3x {

struct Pivot {
    std::string name;
    int         parent = -1;     // -1 == root
    float       translation[3] = {0, 0, 0};
    float       rotation[4] = {0, 0, 0, 1}; // x, y, z, w
    float       fixup[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}; // 4x3 row-major
};

struct Hierarchy {
    std::string        id;
    std::vector<Pivot> pivots;
};

// A scalar or quaternion keyframe channel for one pivot.
// vectorLen == 1 -> scalar (X/Y/Z translation); data is one float per frame.
// vectorLen == 4 -> quaternion (orientation); data is x,y,z,w per frame.
struct AnimChannel {
    int                pivot = 0;
    int                type = 0;       // w3d::AnimChannelType
    int                firstFrame = 0;
    int                vectorLen = 1;
    std::vector<float> data;
};

// A per-frame visibility bit channel for one pivot.
struct BitChannel {
    int               pivot = 0;
    int               type = 0;        // w3d::BitChannelType
    int               firstFrame = 0;
    int               defaultVal = 1;
    std::vector<bool> data;            // one bool per frame
};

struct Animation {
    std::string              id;
    std::string              hierarchyName; // referenced skeleton id
    int                      numFrames = 0;
    int                      frameRate = 30;
    std::vector<AnimChannel> channels;
    std::vector<BitChannel>  bitChannels;
};

} // namespace w3x
