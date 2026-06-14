#include "W3xParser.h"
#include "W3dStructs.h"

#include <QFile>
#include <QXmlStreamReader>

namespace w3x {
namespace {

// Map a W3X ChannelScalar/ChannelQuaternion "Type" to a w3d AnimChannelType.
// Returns -1 if the type is a visibility bit channel, -2 if unrecognised.
int mapChannelType(const QStringView t) {
    if (t == u"XTranslation") return w3d::ANIM_CHANNEL_X;
    if (t == u"YTranslation") return w3d::ANIM_CHANNEL_Y;
    if (t == u"ZTranslation") return w3d::ANIM_CHANNEL_Z;
    if (t == u"XRotation")    return w3d::ANIM_CHANNEL_XR;
    if (t == u"YRotation")    return w3d::ANIM_CHANNEL_YR;
    if (t == u"ZRotation")    return w3d::ANIM_CHANNEL_ZR;
    if (t == u"Orientation")  return w3d::ANIM_CHANNEL_Q;
    if (t == u"Visibility")   return -1;
    return -2;
}

float attrF(const QXmlStreamReader& r, const char* name, float def = 0.0f) {
    auto v = r.attributes().value(QLatin1String(name));
    return v.isEmpty() ? def : v.toFloat();
}
int attrI(const QXmlStreamReader& r, const char* name, int def = 0) {
    auto v = r.attributes().value(QLatin1String(name));
    return v.isEmpty() ? def : v.toInt();
}
std::string attrS(const QXmlStreamReader& r, const char* name) {
    return r.attributes().value(QLatin1String(name)).toString().toStdString();
}

void parsePivot(QXmlStreamReader& r, Hierarchy& h) {
    Pivot p;
    p.name = attrS(r, "Name");
    p.parent = attrI(r, "Parent", -1);
    while (!(r.isEndElement() && r.name() == u"Pivot")) {
        if (r.readNext() == QXmlStreamReader::Invalid) break;
        if (!r.isStartElement()) continue;
        const auto n = r.name();
        if (n == u"Translation") {
            p.translation[0] = attrF(r, "X");
            p.translation[1] = attrF(r, "Y");
            p.translation[2] = attrF(r, "Z");
        } else if (n == u"Rotation") {
            p.rotation[0] = attrF(r, "X");
            p.rotation[1] = attrF(r, "Y");
            p.rotation[2] = attrF(r, "Z");
            p.rotation[3] = attrF(r, "W", 1.0f);
        } else if (n == u"FixupMatrix") {
            // W3X stores a 4x4 column-major matrix (attr M<row><col>). The W3D
            // PIVOT_FIXUPS chunk keeps only the first 3 columns -> 4x3 row-major.
            static const char* kAttr[12] = {
                "M00", "M01", "M02", "M10", "M11", "M12",
                "M20", "M21", "M22", "M30", "M31", "M32"};
            for (int i = 0; i < 12; ++i)
                p.fixup[i] = attrF(r, kAttr[i]);
        }
    }
    h.pivots.push_back(std::move(p));
}

void parseHierarchy(QXmlStreamReader& r, Hierarchy& h) {
    h.id = attrS(r, "id");
    while (!(r.isEndElement() && r.name() == u"W3DHierarchy")) {
        if (r.readNext() == QXmlStreamReader::Invalid) break;
        if (r.isStartElement() && r.name() == u"Pivot")
            parsePivot(r, h);
    }
}

void parseScalarChannel(QXmlStreamReader& r, Animation& a, int type) {
    AnimChannel c;
    c.pivot = attrI(r, "Pivot");
    c.firstFrame = attrI(r, "FirstFrame");
    c.type = type;
    c.vectorLen = 1;
    while (!(r.isEndElement() && r.name() == u"ChannelScalar")) {
        if (r.readNext() == QXmlStreamReader::Invalid) break;
        if (r.isStartElement() && r.name() == u"Frame")
            c.data.push_back(r.readElementText().toFloat());
    }
    a.channels.push_back(std::move(c));
}

void parseQuatChannel(QXmlStreamReader& r, Animation& a) {
    AnimChannel c;
    c.pivot = attrI(r, "Pivot");
    c.firstFrame = attrI(r, "FirstFrame");
    c.type = w3d::ANIM_CHANNEL_Q;
    c.vectorLen = 4;
    while (!(r.isEndElement() && r.name() == u"ChannelQuaternion")) {
        if (r.readNext() == QXmlStreamReader::Invalid) break;
        if (r.isStartElement() && r.name() == u"Frame") {
            c.data.push_back(attrF(r, "X"));
            c.data.push_back(attrF(r, "Y"));
            c.data.push_back(attrF(r, "Z"));
            c.data.push_back(attrF(r, "W", 1.0f));
        }
    }
    a.channels.push_back(std::move(c));
}

void parseBitChannel(QXmlStreamReader& r, Animation& a) {
    BitChannel c;
    c.pivot = attrI(r, "Pivot");
    c.firstFrame = attrI(r, "FirstFrame");
    c.type = w3d::BIT_CHANNEL_VIS;
    c.defaultVal = attrI(r, "DefaultValue", 1);
    while (!(r.isEndElement() && r.name() == u"ChannelScalar")) {
        if (r.readNext() == QXmlStreamReader::Invalid) break;
        if (r.isStartElement() && r.name() == u"Frame")
            c.data.push_back(r.readElementText().toFloat() != 0.0f);
    }
    a.bitChannels.push_back(std::move(c));
}

void parseAnimation(QXmlStreamReader& r, Animation& a) {
    a.id = attrS(r, "id");
    a.hierarchyName = attrS(r, "Hierarchy");
    a.numFrames = attrI(r, "NumFrames");
    a.frameRate = attrI(r, "FrameRate", 30);
    while (!(r.isEndElement() && r.name() == u"W3DAnimation")) {
        if (r.readNext() == QXmlStreamReader::Invalid) break;
        if (!r.isStartElement()) continue;
        const auto n = r.name();
        if (n == u"ChannelScalar") {
            int t = mapChannelType(r.attributes().value(QLatin1String("Type")));
            if (t == -1)      parseBitChannel(r, a);
            else if (t >= 0)  parseScalarChannel(r, a, t);
        } else if (n == u"ChannelQuaternion") {
            parseQuatChannel(r, a);
        }
    }
}

} // namespace

ParseResult parseW3x(const std::string& path) {
    ParseResult res;
    QFile f(QString::fromStdString(path));
    if (!f.open(QIODevice::ReadOnly)) {
        res.error = "cannot open file: " + path;
        return res;
    }
    QXmlStreamReader r(&f);
    while (!r.atEnd()) {
        if (r.readNext() != QXmlStreamReader::StartElement)
            continue;
        if (r.name() == u"W3DHierarchy") {
            res.kind = AssetKind::Hierarchy;
            parseHierarchy(r, res.hierarchy);
        } else if (r.name() == u"W3DAnimation") {
            res.kind = AssetKind::Animation;
            parseAnimation(r, res.animation);
        }
    }
    if (r.hasError()) {
        res.error = r.errorString().toStdString();
        return res;
    }
    if (res.kind == AssetKind::Unknown) {
        res.error = "no W3DHierarchy or W3DAnimation found";
        return res;
    }
    res.ok = true;
    return res;
}

} // namespace w3x
