#include "W3dWriter.h"
#include "W3dStructs.h"

#include <cstring>

namespace w3x {
namespace {

using w3d::uint8;
using w3d::uint16;
using w3d::uint32;

void putU16(std::vector<uint8>& v, uint16 x) {
    v.push_back(uint8(x & 0xff));
    v.push_back(uint8((x >> 8) & 0xff));
}
void putU32(std::vector<uint8>& v, uint32 x) {
    v.push_back(uint8(x & 0xff));
    v.push_back(uint8((x >> 8) & 0xff));
    v.push_back(uint8((x >> 16) & 0xff));
    v.push_back(uint8((x >> 24) & 0xff));
}
void putF32(std::vector<uint8>& v, float f) {
    uint32 u;
    std::memcpy(&u, &f, 4);
    putU32(v, u);
}
// Append `s` into a fixed 16-byte, NUL-padded name field (truncating at 15).
void putName(std::vector<uint8>& v, const std::string& s) {
    char buf[w3d::W3D_NAME_LEN] = {0};
    std::size_t n = s.size() < (w3d::W3D_NAME_LEN - 1) ? s.size()
                                                       : (w3d::W3D_NAME_LEN - 1);
    std::memcpy(buf, s.data(), n);
    v.insert(v.end(), buf, buf + w3d::W3D_NAME_LEN);
}

w3d::W3dChunk leaf(uint32 id, std::vector<uint8> data) {
    w3d::W3dChunk c;
    c.id = id;
    c.hasSubchunks = false;
    c.data = std::move(data);
    return c;
}

} // namespace

w3d::W3dChunk buildHierarchyChunk(const Hierarchy& h, const std::string& hierName) {
    w3d::W3dChunk root;
    root.id = w3d::W3D_CHUNK_HIERARCHY;
    root.hasSubchunks = true;

    // HIERARCHY_HEADER
    std::vector<uint8> hdr;
    putU32(hdr, w3d::W3D_CURRENT_HTREE_VERSION);
    putName(hdr, hierName);
    putU32(hdr, uint32(h.pivots.size()));
    putF32(hdr, 0.0f); // Center X/Y/Z (export tools leave this zero)
    putF32(hdr, 0.0f);
    putF32(hdr, 0.0f);
    root.children.push_back(leaf(w3d::W3D_CHUNK_HIERARCHY_HEADER, std::move(hdr)));

    // PIVOTS
    std::vector<uint8> piv;
    for (const auto& p : h.pivots) {
        putName(piv, p.name);
        putU32(piv, p.parent < 0 ? 0xffffffffu : uint32(p.parent));
        putF32(piv, p.translation[0]);
        putF32(piv, p.translation[1]);
        putF32(piv, p.translation[2]);
        putF32(piv, 0.0f); // EulerAngles (Generals derives orientation from quat)
        putF32(piv, 0.0f);
        putF32(piv, 0.0f);
        putF32(piv, p.rotation[0]);
        putF32(piv, p.rotation[1]);
        putF32(piv, p.rotation[2]);
        putF32(piv, p.rotation[3]);
    }
    root.children.push_back(leaf(w3d::W3D_CHUNK_PIVOTS, std::move(piv)));

    // PIVOT_FIXUPS — one 4x3 affine per pivot.
    std::vector<uint8> fix;
    for (const auto& p : h.pivots)
        for (int i = 0; i < 12; ++i)
            putF32(fix, p.fixup[i]);
    root.children.push_back(leaf(w3d::W3D_CHUNK_PIVOT_FIXUPS, std::move(fix)));

    return root;
}

w3d::W3dChunk buildAnimationChunk(const Animation& a, const std::string& animName,
                                  const std::string& hierName) {
    w3d::W3dChunk root;
    root.id = w3d::W3D_CHUNK_ANIMATION;
    root.hasSubchunks = true;

    // ANIMATION_HEADER
    std::vector<uint8> hdr;
    putU32(hdr, w3d::W3D_CURRENT_HANIM_VERSION);
    putName(hdr, animName);
    putName(hdr, hierName);
    putU32(hdr, uint32(a.numFrames));
    putU32(hdr, uint32(a.frameRate));
    root.children.push_back(leaf(w3d::W3D_CHUNK_ANIMATION_HEADER, std::move(hdr)));

    // One ANIMATION_CHANNEL per scalar/quaternion channel.
    for (const auto& ch : a.channels) {
        if (ch.vectorLen <= 0 || ch.data.empty())
            continue;
        int frames = int(ch.data.size()) / ch.vectorLen;
        std::vector<uint8> d;
        putU16(d, uint16(ch.firstFrame));
        putU16(d, uint16(ch.firstFrame + frames - 1)); // LastFrame (inclusive)
        putU16(d, uint16(ch.vectorLen));
        putU16(d, uint16(ch.type));
        putU16(d, uint16(ch.pivot));
        putU16(d, 0); // pad
        for (float f : ch.data)
            putF32(d, f);
        root.children.push_back(leaf(w3d::W3D_CHUNK_ANIMATION_CHANNEL, std::move(d)));
    }

    // One BIT_CHANNEL per visibility channel (bits packed LSB-first).
    for (const auto& bc : a.bitChannels) {
        if (bc.data.empty())
            continue;
        int frames = int(bc.data.size());
        std::vector<uint8> d;
        putU16(d, uint16(bc.firstFrame));
        putU16(d, uint16(bc.firstFrame + frames - 1));
        putU16(d, uint16(bc.type));
        putU16(d, uint16(bc.pivot));
        d.push_back(uint8(bc.defaultVal ? 1 : 0));
        std::vector<uint8> bits((frames + 7) / 8, 0);
        for (int i = 0; i < frames; ++i)
            if (bc.data[i])
                bits[i / 8] |= uint8(1 << (i % 8));
        d.insert(d.end(), bits.begin(), bits.end());
        root.children.push_back(leaf(w3d::W3D_CHUNK_BIT_CHANNEL, std::move(d)));
    }

    return root;
}

} // namespace w3x
