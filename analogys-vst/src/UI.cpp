#include "DistrhoUI.hpp"
#include "Params.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
START_NAMESPACE_DISTRHO

static const float W = 760, H = 420, PI = 3.14159265f;
struct Knob { int id; float x, y, r; const char* name; const char* sub; Color col; };
static const Knob kKnobs[] = {
    { kChaleur, 115, 200, 52, "CHALEUR", "bande magnétique", Color(255, 138, 61) },
    { kPunch,   265, 200, 52, "PUNCH",   "compression",      Color(255, 84, 112) },
    { kEspace,  415, 200, 52, "ESPACE",  "réverbe",          Color(92, 157, 255) },
    { kVolume,  565, 200, 52, "VOLUME",  "limiteur",         Color(74, 214, 160) },
    { kMix,     265, 352, 24, "MIX",     "",                 Color(200, 204, 214) },
    { kSortie,  415, 352, 24, "SORTIE",  "",                 Color(200, 204, 214) },
};
static const int kKnobCount = 6;

class AnalogysUI : public UI {
public:
    AnalogysUI() : UI((uint)W, (uint)H) {
        loadSharedResources();
        for (int i = 0; i < 6; ++i) val[i] = kPresets[0].v[i];
        const double s = getScaleFactor();
        setGeometryConstraints((uint)(W * 0.7 * s), (uint)(H * 0.7 * s), true);
        if (s > 1.0) setSize((uint)(W * s), (uint)(H * s));
    }
protected:
    void parameterChanged(uint32_t i, float v) override {
        if (i < kParamCount && val[i] != v) { val[i] = v; repaint(); }
    }
    static float lo(int i) { return i == kSortie ? -24.f : 0.f; }
    static float hi(int i) { return i == kSortie ? 12.f : 100.f; }
    float unit() const { return std::min(getWidth() / W, getHeight() / H); }
    float ox() const { return (getWidth() - W * unit()) / 2; }
    float oy() const { return (getHeight() - H * unit()) / 2; }

    int presetIndex() const {
        for (int p = 0; p < kPresetCount; ++p) {
            bool ok = true;
            for (int i = 0; i < 6; ++i) ok = ok && std::fabs(kPresets[p].v[i] - val[i]) < 0.05f;
            if (ok) return p;
        }
        return -1;
    }
    void change(int i, float v) {
        v = std::max(lo(i), std::min(hi(i), v));
        if (v == val[i]) return;
        val[i] = v; setParameterValue(i, v); repaint();
    }
    void once(int i, float v) { editParameter(i, true); change(i, v); editParameter(i, false); }
    void loadPreset(int d) {
        const int p = presetIndex();
        lastPreset = p >= 0 ? (p + d + kPresetCount) % kPresetCount : lastPreset;
        for (int i = 0; i < 6; ++i) once(i, kPresets[lastPreset].v[i]);
    }
    int hit(float x, float y) const {
        for (int k = 0; k < kKnobCount; ++k)
            if (std::hypot(x - kKnobs[k].x, y - kKnobs[k].y) <= kKnobs[k].r + 10) return k;
        return -1;
    }
    static bool in(float x, float y, float a, float b, float w, float h) { return x >= a && x <= a + w && y >= b && y <= b + h; }

    bool onMouse(const MouseEvent& e) override {
        if (e.button != 1) return false;
        const float x = ((float)e.pos.getX() - ox()) / unit(), y = ((float)e.pos.getY() - oy()) / unit();
        if (!e.press) {
            if (drag < 0) return false;
            editParameter(kKnobs[drag].id, false); drag = -1; repaint(); return true;
        }
        if (in(x, y, 284, 24, 36, 34)) { loadPreset(-1); return true; }
        if (in(x, y, 320, 24, 176, 34)) { loadPreset(1); return true; }
        if (in(x, y, 496, 24, 36, 34)) { loadPreset(1); return true; }
        if (in(x, y, 640, 24, 96, 34)) {
            val[kBypass] = val[kBypass] > 0.5f ? 0.f : 1.f;
            editParameter(kBypass, true); setParameterValue(kBypass, val[kBypass]); editParameter(kBypass, false);
            repaint(); return true;
        }
        const int k = hit(x, y);
        if (k < 0) return false;
        const int id = kKnobs[k].id;
        if (lastKnob == k && e.time - lastTime < 350) { lastKnob = -1; once(id, kPresets[0].v[id]); return true; }
        lastKnob = k; lastTime = e.time;
        drag = k; dragY = y; dragV = val[id];
        editParameter(id, true); repaint();
        return true;
    }
    bool onMotion(const MotionEvent& e) override {
        const float x = ((float)e.pos.getX() - ox()) / unit(), y = ((float)e.pos.getY() - oy()) / unit();
        if (drag >= 0) {
            const int id = kKnobs[drag].id;
            const float speed = (e.mod & kModifierShift) ? 1200.f : 200.f; // Maj = reglage fin
            dragV += (dragY - y) * (hi(id) - lo(id)) / speed;
            dragV = std::max(lo(id), std::min(hi(id), dragV));
            dragY = y;
            change(id, dragV);
            return true;
        }
        const int h = hit(x, y);
        if (h != hover) { hover = h; repaint(); }
        return false;
    }
    bool onScroll(const ScrollEvent& e) override {
        const float x = ((float)e.pos.getX() - ox()) / unit(), y = ((float)e.pos.getY() - oy()) / unit();
        const int k = hit(x, y);
        if (k < 0) return false;
        const int id = kKnobs[k].id;
        once(id, val[id] + (float)e.delta.getY() * (id == kSortie ? 0.5f : (e.mod & kModifierShift) ? 0.2f : 2.f));
        return true;
    }

    void label(float x, float y, float size, Color c, const char* t, int align = ALIGN_CENTER | ALIGN_MIDDLE) {
        fontFaceId(0); fontFace(NANOVG_DEJAVU_SANS_TTF); fontSize(size); textAlign(align); fillColor(c); text(x, y, t, nullptr);
    }
    void box(float x, float y, float w, float h, float r, Color c) { beginPath(); roundedRect(x, y, w, h, r); fillColor(c); fill(); }

    void knob(int k, bool off) {
        const Knob& n = kKnobs[k];
        const float t = (val[n.id] - lo(n.id)) / (hi(n.id) - lo(n.id));
        const float a0 = PI * 0.75f, a1 = a0 + PI * 1.5f * t, w = n.r > 40 ? 7.f : 4.f;
        const float z = n.id == kSortie ? a0 + PI * 1.5f * (24.f / 36.f) : a0;
        Color c = n.col; if (off) c = Color(105, 110, 122);
        lineCap(ROUND);
        beginPath(); arc(n.x, n.y, n.r, a0, a0 + PI * 1.5f, CW); strokeColor(Color(47, 51, 61)); strokeWidth(w); stroke();
        if (std::fabs(a1 - z) > 0.01f) {
            beginPath(); arc(n.x, n.y, n.r, std::min(z, a1), std::max(z, a1), CW); strokeColor(c); strokeWidth(w); stroke();
        }
        const float r = n.r - w - 3;
        beginPath(); circle(n.x, n.y, r);
        const int b = drag == k || hover == k ? 12 : 0;
        fillPaint(linearGradient(n.x, n.y - r, n.x, n.y + r, Color(68 + b, 73 + b, 86 + b), Color(38 + b, 41 + b, 50 + b))); fill();
        beginPath(); moveTo(n.x + std::cos(a1) * r * 0.55f, n.y + std::sin(a1) * r * 0.55f);
        lineTo(n.x + std::cos(a1) * r * 0.88f, n.y + std::sin(a1) * r * 0.88f);
        strokeColor(Color(240, 242, 247)); strokeWidth(n.r > 40 ? 4.f : 2.5f); stroke();
        char s[24];
        if (n.id == kSortie) std::snprintf(s, sizeof s, "%+.1f dB", val[n.id]);
        else std::snprintf(s, sizeof s, "%.0f %%", val[n.id]);
        const Color white(240, 242, 247), grey(160, 166, 180);
        if (n.r > 40) {
            label(n.x, n.y - 82, 17, white, n.name);
            label(n.x, n.y + 66, 17, off ? grey : c, s);
            label(n.x, n.y + 88, 12, grey, n.sub);
        } else {
            label(n.x + 38, n.y - 9, 13, grey, n.name, ALIGN_LEFT | ALIGN_MIDDLE);
            label(n.x + 38, n.y + 10, 14, white, s, ALIGN_LEFT | ALIGN_MIDDLE);
        }
    }
    void meter(float x, int p, const char* name) {
        const float top = 100, h = 206;
        for (int ch = 0; ch < 2; ++ch) {
            const float xx = x + ch * 11;
            box(xx, top, 8, h, 2, Color(17, 19, 24));
            const float db = 20 * std::log10(std::max(val[p + ch], 1e-6f));
            const float t = std::max(0.f, std::min(1.f, (db + 48) / 51)); // -48 a +3 dB
            if (t > 0) box(xx, top + h * (1 - t), 8, h * t, 2, db > 0 ? Color(255, 84, 112) : Color(74, 214, 160));
        }
        label(x + 9.5f, top + h + 16, 11, Color(160, 166, 180), name);
    }
    void onNanoDisplay() override {
        beginPath(); rect(0, 0, getWidth(), getHeight()); fillColor(Color(24, 26, 32)); fill();
        translate(ox(), oy()); scale(unit(), unit());
        const Color white(240, 242, 247), grey(160, 166, 180);
        box(0, 0, W, 82, 0, Color(32, 35, 43));
        label(24, 34, 26, white, "Analogys", ALIGN_LEFT | ALIGN_MIDDLE);
        label(25, 59, 12, grey, "Echo Matras", ALIGN_LEFT | ALIGN_MIDDLE);
        box(284, 24, 248, 34, 6, Color(47, 51, 61));
        for (int d = -1; d <= 1; d += 2) {
            const float cx = 408 + d * 106.f;
            beginPath(); moveTo(cx - d * 4, 34); lineTo(cx + d * 4, 41); lineTo(cx - d * 4, 48);
            strokeColor(white); strokeWidth(2); stroke();
        }
        const int p = presetIndex();
        label(408, 41, 15, white, p >= 0 ? kPresets[p].name : "Personnalisé");
        const bool off = val[kBypass] > 0.5f;
        box(640, 24, 96, 34, 6, off ? Color(47, 51, 61) : Color(74, 214, 160));
        label(688, 41, 14, off ? white : Color(16, 32, 26), off ? "Inactif" : "Actif");
        for (int k = 0; k < kKnobCount; ++k) knob(k, off);
        meter(655, kMeterInL, "IN");
        meter(705, kMeterOutL, "OUT");
        label(24, 352, 11, grey, "Algorithmes Airwindows", ALIGN_LEFT | ALIGN_MIDDLE);
    }
private:
    float val[kParamCount] = {};
    int drag = -1, hover = -1, lastKnob = -1, lastPreset = 0;
    float dragY = 0, dragV = 0;
    uint lastTime = 0;
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnalogysUI)
};
UI* createUI() { return new AnalogysUI(); }
END_NAMESPACE_DISTRHO
