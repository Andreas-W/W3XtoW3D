// w3x2w3d — headless CLI for the W3X->W3D converter (used for tests/batch).
//
// Usage: w3x2w3d --out <dir> [--base <name>] <file_or_dir> [more ...]
//   Each .w3x is parsed; the W3DHierarchy is the skeleton, the rest animations.
#include "Converter.h"
#include "W3xParser.h"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static void collect(const std::string& arg, std::vector<std::string>& files) {
    fs::path p(arg);
    if (fs::is_directory(p)) {
        for (auto& e : fs::directory_iterator(p))
            if (e.is_regular_file() &&
                e.path().extension() == ".w3x")
                files.push_back(e.path().string());
    } else {
        files.push_back(arg);
    }
}

int main(int argc, char** argv) {
    std::string outDir, base;
    float scale = 1.0f;
    std::vector<std::string> inputs;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--out" && i + 1 < argc) outDir = argv[++i];
        else if (a == "--base" && i + 1 < argc) base = argv[++i];
        else if (a == "--scale" && i + 1 < argc) scale = std::stof(argv[++i]);
        else inputs.push_back(a);
    }
    if (outDir.empty() || inputs.empty()) {
        std::cerr << "usage: w3x2w3d --out <dir> [--base <name>] "
                     "[--scale <factor>] <file|dir>...\n";
        return 2;
    }

    std::vector<std::string> files;
    for (auto& in : inputs)
        collect(in, files);

    w3x::Converter conv;
    conv.setOutputDir(outDir);
    conv.setOutputBaseName(base);
    conv.setScale(scale != 1.0f, scale);
    int skeletons = 0;
    for (auto& f : files) {
        w3x::ParseResult r = w3x::parseW3x(f);
        if (!r.ok) {
            std::cerr << "skip " << f << ": " << r.error << "\n";
            continue;
        }
        if (r.kind == w3x::AssetKind::Hierarchy) {
            conv.setSkeleton(r.hierarchy, r.hierarchy.id);
            ++skeletons;
        } else {
            conv.addAnimation(r.animation);
        }
    }
    if (skeletons == 0) {
        std::cerr << "error: no skeleton (*_SKL.w3x) found\n";
        return 1;
    }

    for (const auto& p : conv.plan())
        if (p.tooLong)
            std::cerr << "WARNING: '" << p.outputId
                      << "' exceeds 15 chars (invalid W3D name)\n";

    std::vector<std::string> written;
    std::string err;
    if (!conv.convert(written, err)) {
        std::cerr << "error: " << err << "\n";
        return 1;
    }
    std::cout << "wrote " << written.size() << " file(s) to " << outDir << "\n";
    return 0;
}
