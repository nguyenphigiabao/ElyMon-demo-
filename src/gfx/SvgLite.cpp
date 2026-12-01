#include "gfx/SvgLite.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>

#include "rlgl.h"

namespace elymon::svg {

namespace {

constexpr float kPi = 3.14159265358979f;

// ---------------------------------------------------------------------------
// Minimal XML scanning
// ---------------------------------------------------------------------------
using Attrs = std::map<std::string, std::string>;

struct Tag {
    std::string name;
    Attrs attrs;
    bool closing = false;      // </name>
    bool selfClosing = false;  // <name ... />
};

bool NextTag(const std::string& s, std::size_t& pos, Tag& tag) {
    while (true) {
        const std::size_t lt = s.find('<', pos);
        if (lt == std::string::npos) return false;
        if (s.compare(lt, 4, "<!--") == 0) {
            const std::size_t end = s.find("-->", lt);
            pos = end == std::string::npos ? s.size() : end + 3;
            continue;
        }
        if (s.compare(lt, 2, "<?") == 0 || s.compare(lt, 2, "<!") == 0) {
            const std::size_t end = s.find('>', lt);
            pos = end == std::string::npos ? s.size() : end + 1;
            continue;
        }
        std::size_t i = lt + 1;
        tag = Tag{};
        if (i < s.size() && s[i] == '/') {
            tag.closing = true;
            ++i;
        }
        while (i < s.size() && !std::isspace(static_cast<unsigned char>(s[i])) && s[i] != '>' && s[i] != '/') {
            tag.name += s[i++];
        }
        while (i < s.size()) {
            while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
            if (i >= s.size()) break;
            if (s[i] == '>') {
                ++i;
                break;
            }
            if (s[i] == '/' && i + 1 < s.size() && s[i + 1] == '>') {
                tag.selfClosing = true;
                i += 2;
                break;
            }
            std::string key;
            while (i < s.size() && s[i] != '=' && !std::isspace(static_cast<unsigned char>(s[i])) && s[i] != '>') {
                key += s[i++];
            }
            while (i < s.size() && (std::isspace(static_cast<unsigned char>(s[i])) || s[i] == '=')) ++i;
            if (i < s.size() && (s[i] == '"' || s[i] == '\'')) {
                const char q = s[i++];
                const std::size_t end = s.find(q, i);
                tag.attrs[key] = s.substr(i, end - i);
                i = end == std::string::npos ? s.size() : end + 1;
            }
        }
        pos = i;
        return true;
    }
}

// Splits `style="a:b;c:d"` into presentation attributes (style wins).
void ExpandStyle(Attrs& attrs) {
    const auto it = attrs.find("style");
    if (it == attrs.end()) return;
    std::stringstream ss(it->second);
    std::string item;
    while (std::getline(ss, item, ';')) {
        const std::size_t colon = item.find(':');
        if (colon == std::string::npos) continue;
        auto trim = [](std::string v) {
            const auto a = v.find_first_not_of(" \t\r\n");
            const auto b = v.find_last_not_of(" \t\r\n");
            return a == std::string::npos ? std::string{} : v.substr(a, b - a + 1);
        };
        attrs[trim(item.substr(0, colon))] = trim(item.substr(colon + 1));
    }
}

std::vector<float> Numbers(const std::string& text) {
    std::vector<float> out;
    const char* p = text.c_str();
    char* end = nullptr;
    while (*p != '\0') {
        if (std::isdigit(static_cast<unsigned char>(*p)) || *p == '-' || *p == '+' || *p == '.') {
            const float v = std::strtof(p, &end);
            if (end == p) {
                ++p;
                continue;
            }
            out.push_back(v);
            p = end;
        } else {
            ++p;
        }
    }
    return out;
}

float Attr(const Attrs& a, const char* key, float fallback = 0.0f) {
    const auto it = a.find(key);
    if (it == a.end()) return fallback;
    const auto v = Numbers(it->second);
    return v.empty() ? fallback : v[0];
}

bool ParseColor(const std::string& v, Color& out) {
    if (v.empty() || v == "none" || v == "transparent") return false;
    if (v == "white") {
        out = WHITE;
        return true;
    }
    if (v == "black") {
        out = BLACK;
        return true;
    }
    if (v[0] != '#') return false;
    std::string hex = v.substr(1);
    if (hex.size() == 3) hex = {hex[0], hex[0], hex[1], hex[1], hex[2], hex[2]};
    if (hex.size() != 6) return false;
    const unsigned long n = std::strtoul(hex.c_str(), nullptr, 16);
    out = Color{static_cast<unsigned char>((n >> 16) & 0xFF), static_cast<unsigned char>((n >> 8) & 0xFF),
                static_cast<unsigned char>(n & 0xFF), 255};
    return true;
}

// ---------------------------------------------------------------------------
// Transforms
// ---------------------------------------------------------------------------
struct Mat {
    float a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
    Vector2 Apply(Vector2 p) const { return {a * p.x + c * p.y + e, b * p.x + d * p.y + f}; }
    Mat operator*(const Mat& m) const {  // this then m (m applied first)
        return {a * m.a + c * m.b, b * m.a + d * m.b, a * m.c + c * m.d, b * m.c + d * m.d, a * m.e + c * m.f + e,
                b * m.e + d * m.f + f};
    }
    float Scale() const { return std::sqrt(std::fabs(a * d - b * c)); }
};

Mat ParseTransform(const std::string& text) {
    Mat result;
    std::size_t pos = 0;
    while (pos < text.size()) {
        const std::size_t open = text.find('(', pos);
        if (open == std::string::npos) break;
        const std::size_t close = text.find(')', open);
        std::string name = text.substr(pos, open - pos);
        name.erase(std::remove_if(name.begin(), name.end(), [](char ch) { return std::isspace(static_cast<unsigned char>(ch)) || ch == ','; }),
                   name.end());
        const auto v = Numbers(text.substr(open + 1, close - open - 1));
        Mat m;
        if (name == "translate" && !v.empty()) {
            m.e = v[0];
            m.f = v.size() > 1 ? v[1] : 0.0f;
        } else if (name == "scale" && !v.empty()) {
            m.a = v[0];
            m.d = v.size() > 1 ? v[1] : v[0];
        } else if (name == "rotate" && !v.empty()) {
            const float r = v[0] * kPi / 180.0f;
            Mat rot{std::cos(r), std::sin(r), -std::sin(r), std::cos(r), 0, 0};
            if (v.size() >= 3) {
                Mat t1{1, 0, 0, 1, v[1], v[2]};
                Mat t2{1, 0, 0, 1, -v[1], -v[2]};
                m = t1 * rot * t2;
            } else {
                m = rot;
            }
        } else if (name == "matrix" && v.size() >= 6) {
            m = {v[0], v[1], v[2], v[3], v[4], v[5]};
        }
        result = result * m;
        pos = close == std::string::npos ? text.size() : close + 1;
    }
    return result;
}

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------
int Segments(Vector2 a, Vector2 b, Vector2 c, Vector2 d) {
    const float len = std::hypot(b.x - a.x, b.y - a.y) + std::hypot(c.x - b.x, c.y - b.y) + std::hypot(d.x - c.x, d.y - c.y);
    return std::clamp(static_cast<int>(std::ceil(std::sqrt(len) * 1.4f)), 4, 28);
}

void Cubic(std::vector<Vector2>& out, Vector2 p0, Vector2 p1, Vector2 p2, Vector2 p3) {
    const int n = Segments(p0, p1, p2, p3);
    for (int i = 1; i <= n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(n);
        const float u = 1.0f - t;
        const float w0 = u * u * u, w1 = 3 * u * u * t, w2 = 3 * u * t * t, w3 = t * t * t;
        out.push_back({w0 * p0.x + w1 * p1.x + w2 * p2.x + w3 * p3.x, w0 * p0.y + w1 * p1.y + w2 * p2.y + w3 * p3.y});
    }
}

void Quad(std::vector<Vector2>& out, Vector2 p0, Vector2 p1, Vector2 p2) {
    const Vector2 c1{p0.x + (p1.x - p0.x) * 2.0f / 3.0f, p0.y + (p1.y - p0.y) * 2.0f / 3.0f};
    const Vector2 c2{p2.x + (p1.x - p2.x) * 2.0f / 3.0f, p2.y + (p1.y - p2.y) * 2.0f / 3.0f};
    Cubic(out, p0, c1, c2, p2);
}

void ParsePath(const std::string& d, std::vector<std::vector<Vector2>>& subpaths, std::vector<bool>& closed) {
    std::size_t i = 0;
    char cmd = 0;
    Vector2 cur{0, 0}, start{0, 0}, lastCtrl{0, 0};
    char lastCmd = 0;
    std::vector<Vector2>* sp = nullptr;
    auto readNum = [&](float& v) -> bool {
        while (i < d.size() && (std::isspace(static_cast<unsigned char>(d[i])) || d[i] == ',')) ++i;
        if (i >= d.size()) return false;
        const char ch = d[i];
        if (!(std::isdigit(static_cast<unsigned char>(ch)) || ch == '-' || ch == '+' || ch == '.')) return false;
        char* end = nullptr;
        v = std::strtof(d.c_str() + i, &end);
        i = static_cast<std::size_t>(end - d.c_str());
        return true;
    };
    auto newSub = [&](Vector2 p) {
        subpaths.emplace_back();
        closed.push_back(false);
        sp = &subpaths.back();
        sp->push_back(p);
    };
    while (i < d.size()) {
        while (i < d.size() && (std::isspace(static_cast<unsigned char>(d[i])) || d[i] == ',')) ++i;
        if (i >= d.size()) break;
        if (std::isalpha(static_cast<unsigned char>(d[i]))) cmd = d[i++];
        const bool rel = std::islower(static_cast<unsigned char>(cmd)) != 0;
        const char up = static_cast<char>(std::toupper(static_cast<unsigned char>(cmd)));
        auto P = [&](float x, float y) { return rel ? Vector2{cur.x + x, cur.y + y} : Vector2{x, y}; };
        float v[6];
        switch (up) {
            case 'M':
                if (!readNum(v[0]) || !readNum(v[1])) return;
                cur = P(v[0], v[1]);
                start = cur;
                newSub(cur);
                cmd = rel ? 'l' : 'L';  // further pairs are line-tos
                break;
            case 'L':
                if (!readNum(v[0]) || !readNum(v[1])) return;
                cur = P(v[0], v[1]);
                if (sp == nullptr) newSub(cur); else sp->push_back(cur);
                break;
            case 'H':
                if (!readNum(v[0])) return;
                cur = {rel ? cur.x + v[0] : v[0], cur.y};
                if (sp) sp->push_back(cur);
                break;
            case 'V':
                if (!readNum(v[0])) return;
                cur = {cur.x, rel ? cur.y + v[0] : v[0]};
                if (sp) sp->push_back(cur);
                break;
            case 'C': {
                for (int k = 0; k < 6; ++k) if (!readNum(v[k])) return;
                const Vector2 c1 = P(v[0], v[1]), c2 = P(v[2], v[3]), p = P(v[4], v[5]);
                if (sp) Cubic(*sp, cur, c1, c2, p);
                lastCtrl = c2;
                cur = p;
                break;
            }
            case 'S': {
                for (int k = 0; k < 4; ++k) if (!readNum(v[k])) return;
                const bool chain = lastCmd == 'C' || lastCmd == 'S';
                const Vector2 c1 = chain ? Vector2{2 * cur.x - lastCtrl.x, 2 * cur.y - lastCtrl.y} : cur;
                const Vector2 c2 = P(v[0], v[1]), p = P(v[2], v[3]);
                if (sp) Cubic(*sp, cur, c1, c2, p);
                lastCtrl = c2;
                cur = p;
                break;
            }
            case 'Q': {
                for (int k = 0; k < 4; ++k) if (!readNum(v[k])) return;
                const Vector2 c = P(v[0], v[1]), p = P(v[2], v[3]);
                if (sp) Quad(*sp, cur, c, p);
                lastCtrl = c;
                cur = p;
                break;
            }
            case 'T': {
                for (int k = 0; k < 2; ++k) if (!readNum(v[k])) return;
                const bool chain = lastCmd == 'Q' || lastCmd == 'T';
                const Vector2 c = chain ? Vector2{2 * cur.x - lastCtrl.x, 2 * cur.y - lastCtrl.y} : cur;
                const Vector2 p = P(v[0], v[1]);
                if (sp) Quad(*sp, cur, c, p);
                lastCtrl = c;
                cur = p;
                break;
            }
            case 'Z':
                if (sp) closed.back() = true;
                cur = start;
                sp = nullptr;
                break;
            default:
                ++i;  // unsupported command (arcs): skip
                break;
        }
        lastCmd = up;
    }
}

struct Style {
    Mat m;
    Color fill{0, 0, 0, 255};
    bool hasFill = true;
    Color stroke{0, 0, 0, 0};
    bool hasStroke = false;
    float strokeWidth = 1.0f;
    float opacity = 1.0f;
    bool clipped = false;
    int layer = 0;            // valid when inLayer
    bool inLayer = false;     // inside a <g data-layer>
    bool opensLayer = false;  // this <g> started the layer
};

void ApplyPresentation(const Attrs& a, Style& st) {
    if (auto it = a.find("fill"); it != a.end()) st.hasFill = ParseColor(it->second, st.fill);
    if (auto it = a.find("stroke"); it != a.end()) st.hasStroke = ParseColor(it->second, st.stroke);
    if (a.count("stroke-width")) st.strokeWidth = Attr(a, "stroke-width", 1.0f);
    if (a.count("opacity")) st.opacity *= Attr(a, "opacity", 1.0f);
    if (a.count("fill-opacity") && st.hasFill) st.fill.a = static_cast<unsigned char>(255.0f * Attr(a, "fill-opacity", 1.0f));
    if (a.count("stroke-opacity") && st.hasStroke) {
        st.stroke.a = static_cast<unsigned char>(255.0f * Attr(a, "stroke-opacity", 1.0f));
    }
}

void EmitShape(const std::string& name, const Attrs& a, const Style& st, int looseLayer, Document& doc) {
    Shape shape;
    shape.layer = st.inLayer ? st.layer : looseLayer;
    if (name == "path") {
        const auto it = a.find("d");
        if (it == a.end()) return;
        ParsePath(it->second, shape.subpaths, shape.closed);
    } else if (name == "circle" || name == "ellipse") {
        const float cx = Attr(a, "cx"), cy = Attr(a, "cy");
        const float rx = name == "circle" ? Attr(a, "r") : Attr(a, "rx");
        const float ry = name == "circle" ? rx : Attr(a, "ry");
        const int n = std::clamp(static_cast<int>(std::sqrt(std::max(rx, ry)) * 6.0f), 16, 72);
        std::vector<Vector2> pts;
        for (int i = 0; i < n; ++i) {
            const float t = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(n);
            pts.push_back({cx + std::cos(t) * rx, cy + std::sin(t) * ry});
        }
        shape.subpaths.push_back(pts);
        shape.closed.push_back(true);
    } else if (name == "polygon" || name == "polyline") {
        const auto it = a.find("points");
        if (it == a.end()) return;
        const auto v = Numbers(it->second);
        std::vector<Vector2> pts;
        for (std::size_t i = 0; i + 1 < v.size(); i += 2) pts.push_back({v[i], v[i + 1]});
        shape.subpaths.push_back(pts);
        shape.closed.push_back(name == "polygon");
    } else {
        return;
    }
    for (auto& sp : shape.subpaths) {
        for (auto& p : sp) p = st.m.Apply(p);
    }
    auto withOpacity = [&](Color c) {
        c.a = static_cast<unsigned char>(std::clamp(static_cast<float>(c.a) * st.opacity, 0.0f, 255.0f));
        return c;
    };
    if (st.hasFill) shape.fill = withOpacity(st.fill);
    if (st.hasStroke && st.strokeWidth > 0.0f) {
        shape.stroke = withOpacity(st.stroke);
        shape.strokeWidth = st.strokeWidth * st.m.Scale();
    }
    shape.clipped = st.clipped;
    doc.shapes.push_back(std::move(shape));
}

float Cross(Vector2 o, Vector2 a, Vector2 b) { return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x); }

}  // namespace

// ---------------------------------------------------------------------------
// Parsing
// ---------------------------------------------------------------------------
Document Parse(const std::string& text) {
    Document doc;
    std::map<std::string, std::pair<std::string, Attrs>> defs;
    std::vector<Style> stack{Style{}};
    std::vector<std::string> openTags;
    int defsDepth = 0;
    int nextLayer = 1;   // next id handed to a <g data-layer> or to the shapes after one
    int looseLayer = 0;  // layer of shapes outside any data-layer group
    std::size_t pos = 0;
    Tag tag;
    bool sawSvg = false;
    while (NextTag(text, pos, tag)) {
        if (tag.closing) {
            if (tag.name == "defs") defsDepth = std::max(0, defsDepth - 1);
            if (tag.name == "g" && stack.size() > 1 && defsDepth == 0) {
                if (stack.back().opensLayer) looseLayer = nextLayer++;
                stack.pop_back();
            }
            continue;
        }
        ExpandStyle(tag.attrs);
        if (tag.name == "svg") {
            sawSvg = true;
            const auto vb = Numbers(tag.attrs["viewBox"]);
            if (vb.size() == 4) doc.viewBox = {vb[0], vb[1], vb[2], vb[3]};
            doc.pivot = {doc.viewBox.x + doc.viewBox.width * 0.5f, doc.viewBox.y + doc.viewBox.height * 0.5f};
            const auto pv = Numbers(tag.attrs["data-pivot"]);
            if (pv.size() == 2) doc.pivot = {pv[0], pv[1]};
            if (tag.attrs.count("data-units")) doc.unitsPerWorld = Attr(tag.attrs, "data-units", 4.0f);
            continue;
        }
        if (tag.name == "defs") {
            if (!tag.selfClosing) ++defsDepth;
            continue;
        }
        if (defsDepth > 0) {
            const auto it = tag.attrs.find("id");
            if (it != tag.attrs.end()) defs[it->second] = {tag.name, tag.attrs};
            continue;
        }
        if (tag.name == "g") {
            Style st = stack.back();
            if (tag.attrs.count("transform")) st.m = st.m * ParseTransform(tag.attrs["transform"]);
            ApplyPresentation(tag.attrs, st);
            if (tag.attrs.count("clip-path")) st.clipped = true;
            st.opensLayer = false;
            if (tag.attrs.count("data-layer") && !st.inLayer) {
                st.inLayer = true;
                st.opensLayer = true;
                st.layer = nextLayer++;
            }
            if (!tag.selfClosing) stack.push_back(st);
            continue;
        }
        std::string name = tag.name;
        Attrs attrs = tag.attrs;
        Style st = stack.back();
        if (name == "use") {
            std::string ref = attrs.count("href") ? attrs["href"] : attrs["xlink:href"];
            if (!ref.empty() && ref[0] == '#') ref = ref.substr(1);
            const auto it = defs.find(ref);
            if (it == defs.end()) continue;
            name = it->second.first;
            if (attrs.count("transform")) st.m = st.m * ParseTransform(attrs["transform"]);
            st.m = st.m * Mat{1, 0, 0, 1, Attr(attrs, "x"), Attr(attrs, "y")};
            ApplyPresentation(attrs, st);
            Attrs merged = it->second.second;
            ExpandStyle(merged);
            if (merged.count("transform")) st.m = st.m * ParseTransform(merged["transform"]);
            ApplyPresentation(merged, st);
            attrs = merged;
        } else {
            if (attrs.count("transform")) st.m = st.m * ParseTransform(attrs["transform"]);
            ApplyPresentation(attrs, st);
        }
        if (attrs.count("clip-path")) st.clipped = true;
        EmitShape(name, attrs, st, looseLayer, doc);
    }
    // Renumber the layers that actually hold shapes as 0..n-1 (document order is preserved).
    std::vector<int> used;
    for (const Shape& s : doc.shapes) {
        if (std::find(used.begin(), used.end(), s.layer) == used.end()) used.push_back(s.layer);
    }
    std::sort(used.begin(), used.end());
    for (Shape& s : doc.shapes) {
        s.layer = static_cast<int>(std::lower_bound(used.begin(), used.end(), s.layer) - used.begin());
    }
    doc.layerCount = std::max(1, static_cast<int>(used.size()));
    doc.ok = sawSvg;
    if (!sawSvg) doc.error = "no <svg> root element";
    return doc;
}

Document Load(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        Document doc;
        doc.error = "cannot open " + path;
        return doc;
    }
    std::stringstream ss;
    ss << file.rdbuf();
    Document doc = Parse(ss.str());
    if (!doc.ok) doc.error = path + ": " + doc.error;
    return doc;
}

// ---------------------------------------------------------------------------
// Rasterisation
// ---------------------------------------------------------------------------
std::vector<Vector2> Triangulate(const std::vector<Vector2>& input) {
    std::vector<Vector2> pts;
    pts.reserve(input.size());
    for (const Vector2& p : input) {
        if (pts.empty() || std::hypot(p.x - pts.back().x, p.y - pts.back().y) > 1e-3f) pts.push_back(p);
    }
    while (pts.size() > 2 && std::hypot(pts.front().x - pts.back().x, pts.front().y - pts.back().y) <= 1e-3f) pts.pop_back();
    std::vector<Vector2> tris;
    if (pts.size() < 3) return tris;
    float area = 0.0f;
    for (std::size_t i = 0; i < pts.size(); ++i) {
        const Vector2& a = pts[i];
        const Vector2& b = pts[(i + 1) % pts.size()];
        area += a.x * b.y - b.x * a.y;
    }
    const float sign = area >= 0.0f ? 1.0f : -1.0f;
    std::vector<int> idx(pts.size());
    for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = static_cast<int>(i);
    std::size_t guard = 0;
    while (idx.size() > 3 && guard < pts.size() * pts.size()) {
        bool clipped = false;
        const std::size_t n = idx.size();
        for (std::size_t i = 0; i < n; ++i) {
            const Vector2 a = pts[static_cast<std::size_t>(idx[(i + n - 1) % n])];
            const Vector2 b = pts[static_cast<std::size_t>(idx[i])];
            const Vector2 c = pts[static_cast<std::size_t>(idx[(i + 1) % n])];
            const float cr = Cross(a, b, c) * sign;
            if (cr <= 1e-7f) continue;  // reflex or degenerate
            bool inside = false;
            for (std::size_t k = 0; k < n && !inside; ++k) {
                if (k == i || k == (i + n - 1) % n || k == (i + 1) % n) continue;
                const Vector2 p = pts[static_cast<std::size_t>(idx[k])];
                const float d1 = Cross(a, b, p) * sign, d2 = Cross(b, c, p) * sign, d3 = Cross(c, a, p) * sign;
                inside = d1 >= 0.0f && d2 >= 0.0f && d3 >= 0.0f;
            }
            if (inside) continue;
            tris.push_back(a);
            tris.push_back(b);
            tris.push_back(c);
            idx.erase(idx.begin() + static_cast<std::ptrdiff_t>(i));
            clipped = true;
            break;
        }
        if (!clipped) {
            // Remove a degenerate vertex rather than looping forever.
            idx.erase(idx.begin());
        }
        ++guard;
    }
    if (idx.size() == 3) {
        tris.push_back(pts[static_cast<std::size_t>(idx[0])]);
        tris.push_back(pts[static_cast<std::size_t>(idx[1])]);
        tris.push_back(pts[static_cast<std::size_t>(idx[2])]);
    }
    return tris;
}

void Rasterize(const Document& doc, Vector2 origin, float ppu, int layer) {
    auto map = [&](Vector2 p) { return Vector2{origin.x + (p.x - doc.viewBox.x) * ppu, origin.y + (p.y - doc.viewBox.y) * ppu}; };
    auto tri = [](Vector2 a, Vector2 b, Vector2 c, Color col) {
        const float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        if (std::fabs(cross) < 1e-6f) return;
        if (cross > 0.0f) std::swap(b, c);  // raylib culls clockwise triangles
        DrawTriangle(a, b, c, col);
    };
    bool atop = false;
    auto setMode = [&](bool clipped) {
        if (clipped == atop) return;
        if (clipped) {
            // Source-atop: colour only where the part already exists, destination alpha unchanged.
            rlSetBlendFactorsSeparate(RL_DST_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ZERO, RL_ONE, RL_FUNC_ADD, RL_FUNC_ADD);
            BeginBlendMode(BLEND_CUSTOM_SEPARATE);
        } else {
            EndBlendMode();
        }
        atop = clipped;
    };
    auto prepare = [&](Color c, bool clipped) {
        if (!clipped) return c;
        const float a = static_cast<float>(c.a) / 255.0f;  // premultiply for the atop factors
        return Color{static_cast<unsigned char>(c.r * a), static_cast<unsigned char>(c.g * a),
                     static_cast<unsigned char>(c.b * a), c.a};
    };
    for (const Shape& s : doc.shapes) {
        if (layer >= 0 && s.layer != layer) continue;
        setMode(s.clipped);
        if (s.fill.a > 0) {
            const Color fill = prepare(s.fill, s.clipped);
            for (const auto& sp : s.subpaths) {
                std::vector<Vector2> mapped;
                mapped.reserve(sp.size());
                for (const Vector2& p : sp) mapped.push_back(map(p));
                const auto t = Triangulate(mapped);
                for (std::size_t i = 0; i + 2 < t.size(); i += 3) tri(t[i], t[i + 1], t[i + 2], fill);
            }
        }
        if (s.stroke.a > 0 && s.strokeWidth > 0.0f) {
            const Color stroke = prepare(s.stroke, s.clipped);
            const float w = s.strokeWidth * ppu;
            for (std::size_t k = 0; k < s.subpaths.size(); ++k) {
                const auto& sp = s.subpaths[k];
                const std::size_t n = sp.size();
                const std::size_t segs = s.closed[k] ? n : (n > 0 ? n - 1 : 0);
                for (std::size_t i = 0; i < segs; ++i) {
                    DrawLineEx(map(sp[i]), map(sp[(i + 1) % n]), w, stroke);
                }
                for (std::size_t i = 0; i < n; ++i) DrawCircleV(map(sp[i]), w * 0.5f, stroke);  // round joins and caps
            }
        }
    }
    setMode(false);
}

Image RasterizeToImage(const Document& doc, int width, int height) {
    width = std::max(1, width);
    height = std::max(1, height);
    Image result = GenImageColor(width, height, BLANK);
    if (doc.viewBox.width <= 0.0f || doc.viewBox.height <= 0.0f) return result;
    const float ppu = std::min(static_cast<float>(width) / doc.viewBox.width, static_cast<float>(height) / doc.viewBox.height);
    const Vector2 origin{(static_cast<float>(width) - doc.viewBox.width * ppu) * 0.5f,
                         (static_cast<float>(height) - doc.viewBox.height * ppu) * 0.5f};
    RenderTexture2D target = LoadRenderTexture(width, height);
    if (target.id == 0) return result;
    for (int layer = 0; layer < doc.layerCount; ++layer) {
        BeginTextureMode(target);
        ClearBackground(BLANK);
        Rasterize(doc, origin, ppu, doc.layerCount > 1 ? layer : -1);
        EndTextureMode();
        Image img = LoadImageFromTexture(target.texture);
        ImageFlipVertical(&img);  // render textures are stored upside down
        if (layer == 0) {
            UnloadImage(result);
            result = img;
        } else {
            ImageDrawImage(&result, img, 0, 0, WHITE);  // alpha "over" composite
            UnloadImage(img);
        }
        if (doc.layerCount <= 1) break;
    }
    UnloadRenderTexture(target);
    return result;
}

}  // namespace elymon::svg
