#include "Converter.h"
#include "ChunkTree.h"
#include "W3dWriter.h"

namespace w3x {

std::string suffixOf(const std::string& id) {
    auto pos = id.find_last_of('_');
    return pos == std::string::npos ? std::string() : id.substr(pos + 1);
}

std::string baseOf(const std::string& id) {
    auto pos = id.find_last_of('_');
    return pos == std::string::npos ? id : id.substr(0, pos);
}

std::string makeOutputId(const std::string& newBase, const std::string& sourceId) {
    if (newBase.empty())
        return sourceId;
    std::string suffix = suffixOf(sourceId);
    return suffix.empty() ? newBase : newBase + "_" + suffix;
}

void Converter::setSkeleton(const Hierarchy& h, const std::string& sourceId) {
    skeleton_ = h;
    skeletonSrcId_ = sourceId;
    hasSkeleton_ = true;
}

void Converter::addAnimation(const Animation& a) { anims_.push_back(a); }
void Converter::clearAnimations() { anims_.clear(); }

namespace {
NamePlan makePlan(const std::string& newBase, const std::string& srcId,
                  bool isSkeleton) {
    NamePlan p;
    p.sourceId = srcId;
    p.outputId = makeOutputId(newBase, srcId);
    p.fileName = p.outputId + ".W3D";
    p.isSkeleton = isSkeleton;
    p.tooLong = int(p.outputId.size()) > kMaxNameLen;
    return p;
}
} // namespace

std::vector<NamePlan> Converter::plan() const {
    std::vector<NamePlan> out;
    if (hasSkeleton_)
        out.push_back(makePlan(newBase_, skeletonSrcId_, true));
    for (const auto& a : anims_)
        out.push_back(makePlan(newBase_, a.id, false));
    return out;
}

bool Converter::anyNameTooLong() const {
    for (const auto& p : plan())
        if (p.tooLong)
            return true;
    return false;
}

bool Converter::convert(std::vector<std::string>& written,
                        std::string& error) const {
    written.clear();
    if (!hasSkeleton_) {
        error = "no skeleton (*_SKL.w3x) loaded";
        return false;
    }

    const std::string sep = outDir_.empty() ? "" : "/";
    const std::string skelOutId = makeOutputId(newBase_, skeletonSrcId_);

    auto writeOne = [&](const std::string& outId,
                        const w3d::W3dChunk& chunk) -> bool {
        std::string path = outDir_ + sep + outId + ".W3D";
        std::vector<w3d::W3dChunk> chunks{chunk};
        std::string werr;
        if (!w3d::writeW3DFile(path, chunks, &werr)) {
            error = "failed writing " + path + ": " + werr;
            return false;
        }
        written.push_back(path);
        return true;
    };

    // Skeleton first, so animations can reference it.
    if (!writeOne(skelOutId, buildHierarchyChunk(skeleton_, skelOutId)))
        return false;

    for (const auto& a : anims_) {
        std::string animOutId = makeOutputId(newBase_, a.id);
        if (!writeOne(animOutId, buildAnimationChunk(a, animOutId, skelOutId)))
            return false;
    }
    return true;
}

} // namespace w3x
