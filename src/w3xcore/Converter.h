// Converter.h — orchestrates W3X -> W3D conversion for one skeleton and the
// animations that target it, applying a consistent rename across all outputs.
//
// Naming: each source id is split at its last '_' into <base>_<suffix>. When a
// new base name is supplied, only the base is replaced; the suffix (SKL, JMP1,
// ATKA, ...) is preserved. Every animation's embedded HierarchyName is rewritten
// to the (renamed) skeleton id so the output set stays internally valid.
//
// Constraint: a W3D name field holds 15 chars + NUL, so an output id longer than
// 15 characters cannot be represented; such files are flagged (tooLong).
#pragma once

#include "W3xModel.h"

#include <string>
#include <vector>

namespace w3x {

constexpr int kMaxNameLen = 15;

// Split helpers operating on the "<base>_<suffix>" id convention.
std::string suffixOf(const std::string& id); // text after last '_', else ""
std::string baseOf(const std::string& id);   // text before last '_', else whole id

// Build an output id from an optional new base name and the source id.
// An empty newBase keeps the source id unchanged.
std::string makeOutputId(const std::string& newBase, const std::string& sourceId);

struct NamePlan {
    std::string sourceId;
    std::string outputId;  // == output filename stem
    std::string fileName;  // outputId + ".W3D"
    bool        isSkeleton = false;
    bool        tooLong = false; // outputId longer than kMaxNameLen
};

class Converter {
public:
    void setSkeleton(const Hierarchy& h, const std::string& sourceId);
    void addAnimation(const Animation& a); // source id taken from a.id
    void clearAnimations();

    void setOutputBaseName(const std::string& base) { newBase_ = base; }
    void setOutputDir(const std::string& dir) { outDir_ = dir; }

    // Uniformly scale all bone (pivot) translations and animation translation
    // channels by `factor`. Rotations are unaffected. No-op when disabled.
    void setScale(bool enabled, float factor) {
        scaleEnabled_ = enabled;
        scaleFactor_ = factor;
    }

    bool hasSkeleton() const { return hasSkeleton_; }
    std::size_t animationCount() const { return anims_.size(); }

    // Planned output names (skeleton first, then animations in load order).
    std::vector<NamePlan> plan() const;
    bool anyNameTooLong() const;

    // Write every output file. Returns false on the first failure; on success
    // `written` lists the full paths produced.
    bool convert(std::vector<std::string>& written, std::string& error) const;

private:
    bool                   hasSkeleton_ = false;
    Hierarchy              skeleton_;
    std::string            skeletonSrcId_;
    std::vector<Animation> anims_;
    std::string            newBase_;
    std::string            outDir_;
    bool                   scaleEnabled_ = false;
    float                  scaleFactor_ = 1.0f;
};

} // namespace w3x
