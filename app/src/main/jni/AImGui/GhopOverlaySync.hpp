#pragma once

#include "ImGui/imgui.h"
#include <algorithm>
#include <atomic>
#include <cfloat>
#include <cmath>
#include <ctime>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct GhopLootEntrySnap
{
    const char *name = nullptr;
    int         count = 1;
    ImU32       col = 0;
};

struct GhopIslandSnapshot
{
    bool valid = false;
    bool isAim = false;
    bool isJump = false;
    bool isCrouch = false;
    bool isWalk = false;
    int  curAmmo = 0;
    int  maxAmmo = 0;
    int  enemies = 0;
    int  bots = 0;
};

struct GhopGameInfoSnapshot
{
    bool        inMatch = false;
    int         alivePlayerNum = 0;
    int         aliveTeamNum = 0;
    int         onlinePlayer = 0;
    int         playerPerTeam = 0;
    int         elapsedTime = 0;
    std::string matchStatus;
};

struct GhopDrawCmd
{
    enum Type : uint8_t
    {
        CMD_LINE = 0,
        CMD_RECT,
        CMD_RECT_FILLED,
        CMD_QUAD_FILLED,
        CMD_CIRCLE,
        CMD_CIRCLE_FILLED,
        CMD_TRIANGLE,
        CMD_TRIANGLE_FILLED,
        CMD_POLY_FILLED,
        CMD_RADIAL_GLOW,
        CMD_ARC,
        CMD_TEXT,
        CMD_BORDER_TEXT,
        CMD_BADGE_PILL,
        CMD_ESP_PILL_TAG,
        CMD_LOOT_CARD,
        CMD_GEAR_BADGE,
        CMD_WEAPON_ICON_TAG
    };

    Type        type = CMD_LINE;
    ImVec2      p1{};
    ImVec2      p2{};
    ImVec2      p3{};
    ImVec2      p4{};
    ImU32       col = 0;
    ImU32       col2 = 0;
    float       f1 = 0.0f; // thickness / radius / fontSize / rounding
    float       f2 = 0.0f; // rounding / aMin / rect thickness
    float       f3 = 0.0f; // aMax
    int         i1 = 0;    // flags / segs / fontId / distM
    bool        b1 = false;// center / pulseAnchor / border
    bool        b2 = false;// textBorder
    std::string text;
    std::string icon;
    std::vector<ImVec2> polyPts;
    std::vector<GhopLootEntrySnap> lootEntries;
    int         lootHidden = 0;
};

class GhopDrawList
{
public:
    std::vector<GhopDrawCmd> cmds;

    void Clear() { cmds.clear(); }

    void AddLine(const ImVec2 &a, const ImVec2 &b, ImU32 col, float thickness = 1.0f)
    {
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_LINE;
        c.p1 = a; c.p2 = b; c.col = col; c.f1 = thickness;
        cmds.push_back(std::move(c));
    }

    void AddRect(const ImVec2 &a, const ImVec2 &b, ImU32 col, float rounding = 0.0f, int flags = 0, float thickness = 1.0f)
    {
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_RECT;
        c.p1 = a; c.p2 = b; c.col = col; c.f1 = rounding; c.i1 = flags; c.f2 = thickness;
        cmds.push_back(std::move(c));
    }

    void AddRectFilled(const ImVec2 &a, const ImVec2 &b, ImU32 col, float rounding = 0.0f, int flags = 0)
    {
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_RECT_FILLED;
        c.p1 = a; c.p2 = b; c.col = col; c.f1 = rounding; c.i1 = flags;
        cmds.push_back(std::move(c));
    }

    void AddQuadFilled(const ImVec2 &a, const ImVec2 &b, const ImVec2 &d1, const ImVec2 &d2, ImU32 col)
    {
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_QUAD_FILLED;
        c.p1 = a; c.p2 = b; c.p3 = d1; c.p4 = d2; c.col = col;
        cmds.push_back(std::move(c));
    }

    void AddCircle(const ImVec2 &center, float radius, ImU32 col, int num_segments = 0, float thickness = 1.0f)
    {
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_CIRCLE;
        c.p1 = center; c.f1 = radius; c.col = col; c.i1 = num_segments; c.f2 = thickness;
        cmds.push_back(std::move(c));
    }

    void AddCircleFilled(const ImVec2 &center, float radius, ImU32 col, int num_segments = 0)
    {
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_CIRCLE_FILLED;
        c.p1 = center; c.f1 = radius; c.col = col; c.i1 = num_segments;
        cmds.push_back(std::move(c));
    }

    void AddTriangle(const ImVec2 &a, const ImVec2 &b, const ImVec2 &c2, ImU32 col, float thickness = 1.0f)
    {
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_TRIANGLE;
        c.p1 = a; c.p2 = b; c.p3 = c2; c.col = col; c.f1 = thickness;
        cmds.push_back(std::move(c));
    }

    void AddTriangleFilled(const ImVec2 &a, const ImVec2 &b, const ImVec2 &c2, ImU32 col)
    {
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_TRIANGLE_FILLED;
        c.p1 = a; c.p2 = b; c.p3 = c2; c.col = col;
        cmds.push_back(std::move(c));
    }

    void AddPolyFilled(const ImVec2 *pts, int count, ImU32 col)
    {
        if (!pts || count < 3) return;
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_POLY_FILLED;
        c.col = col;
        c.polyPts.assign(pts, pts + count);
        cmds.push_back(std::move(c));
    }

    void AddRadialGlow(const ImVec2 &center, float radius, ImU32 colCenter, ImU32 colEdge, int num_segments = 24)
    {
        if (radius <= 0.1f) return;
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_RADIAL_GLOW;
        c.p1 = center;
        c.f1 = radius;
        c.col = colCenter;
        c.col2 = colEdge;
        c.i1 = (num_segments >= 8) ? num_segments : 24;
        cmds.push_back(std::move(c));
    }

    void AddText(const ImVec2 &pos, ImU32 col, const char *text)
    {
        if (!text || !text[0]) return;
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_TEXT;
        c.p1 = pos; c.col = col; c.f1 = 0.0f; c.i1 = 0; c.text = text;
        cmds.push_back(std::move(c));
    }

    void AddText(int fontId, float fontSize, const ImVec2 &pos, ImU32 col, const char *text)
    {
        if (!text || !text[0]) return;
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_TEXT;
        c.p1 = pos; c.col = col; c.f1 = fontSize; c.i1 = fontId; c.text = text;
        cmds.push_back(std::move(c));
    }

    void PathClear()
    {
        m_hasArc = false;
    }

    void PathArcTo(const ImVec2 &center, float radius, float aMin, float aMax, int num_segments = 16)
    {
        m_arcCenter = center;
        m_arcRadius = radius;
        m_arcMin    = aMin;
        m_arcMax    = aMax;
        m_arcSegs   = num_segments;
        m_hasArc    = true;
    }

    void PathStroke(ImU32 col, int flags = 0, float thickness = 1.0f)
    {
        if (!m_hasArc) return;
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_ARC;
        c.p1 = m_arcCenter;
        c.f1 = m_arcRadius;
        c.f2 = m_arcMin;
        c.f3 = m_arcMax;
        c.p2.x = thickness;
        c.i1 = m_arcSegs;
        c.col = col;
        c.b1 = (flags != 0);
        cmds.push_back(std::move(c));
        m_hasArc = false;
    }

    void AddBorderString(int fontId, float fontSize, const std::string &text, float x, float y, ImU32 col, bool center, bool textBorder)
    {
        if (text.empty()) return;
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_BORDER_TEXT;
        c.p1 = ImVec2(x, y);
        c.f1 = fontSize;
        c.i1 = fontId;
        c.col = col;
        c.b1 = center;
        c.b2 = textBorder;
        c.text = text;
        cmds.push_back(std::move(c));
    }

    float AddBadgePill(float centerX, float topY, float fontSize, ImU32 stripeCol, ImU32 textCol, const std::string &text)
    {
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_BADGE_PILL;
        c.p1 = ImVec2(centerX, topY);
        c.f1 = fontSize;
        c.col = stripeCol;
        c.col2 = textCol;
        c.text = text;
        cmds.push_back(std::move(c));
        return topY + fontSize + 8.0f;
    }

    void AddEspPillTag(float x, float y, const char *icon, const std::string &title, int distM, ImU32 accentCol, float rawSize, bool pulseAnchor)
    {
        if (title.empty()) return;
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_ESP_PILL_TAG;
        c.p1 = ImVec2(x, y);
        c.icon = icon ? icon : "";
        c.text = title;
        c.i1 = distM;
        c.col = accentCol;
        c.f1 = rawSize;
        c.b1 = pulseAnchor;
        cmds.push_back(std::move(c));
    }

    void AddDeadboxLootCard(float cx, float topY, const GhopLootEntrySnap *entries, int shown, int hiddenCount)
    {
        if (!entries || shown <= 0) return;
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_LOOT_CARD;
        c.p1 = ImVec2(cx, topY);
        c.lootHidden = hiddenCount;
        c.lootEntries.assign(entries, entries + shown);
        cmds.push_back(std::move(c));
    }

    float AddGearBadge(float centerX, float topY, int helmLv, int armorLv)
    {
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_GEAR_BADGE;
        c.p1 = ImVec2(centerX, topY);
        c.i1 = helmLv;
        c.lootHidden = armorLv;
        cmds.push_back(std::move(c));
        return topY + 17.0f;
    }

    void AddWeaponIconTag(float x, float y, int weaponId, const std::string &title, ImU32 accentCol, float rawSize, bool isActiveHand, bool showText)
    {
        if (title.empty() && !showText && weaponId < 0) return;
        GhopDrawCmd c;
        c.type = GhopDrawCmd::CMD_WEAPON_ICON_TAG;
        c.p1 = ImVec2(x, y);
        c.i1 = weaponId;
        c.text = title;
        c.col = accentCol;
        c.f1 = rawSize;
        c.b1 = isActiveHand;
        c.b2 = showText;
        cmds.push_back(std::move(c));
    }

    void Replay(ImDrawList *dl, ImFont *mainFont, ImFont *espFont, float sx, float sy) const
    {
        if (!dl) return;
        float sMin = std::min(sx, sy);
        if (sMin <= 0.0f) sMin = 1.0f;
        ImFont *fntDefault = mainFont ? mainFont : ImGui::GetFont();
        ImFont *fntEsp     = espFont ? espFont : fntDefault;

        auto sc = [&](const ImVec2 &v) -> ImVec2 {
            return ImVec2(v.x * sx, v.y * sy);
        };

        for (const auto &c : cmds)
        {
            switch (c.type)
            {
                case GhopDrawCmd::CMD_LINE:
                    dl->AddLine(sc(c.p1), sc(c.p2), c.col, std::max(0.5f, c.f1 * sMin));
                    break;
                case GhopDrawCmd::CMD_RECT:
                    dl->AddRect(sc(c.p1), sc(c.p2), c.col, c.f1 * sMin, c.i1, std::max(0.5f, c.f2 * sMin));
                    break;
                case GhopDrawCmd::CMD_RECT_FILLED:
                    dl->AddRectFilled(sc(c.p1), sc(c.p2), c.col, c.f1 * sMin, c.i1);
                    break;
                case GhopDrawCmd::CMD_QUAD_FILLED:
                    dl->AddQuadFilled(sc(c.p1), sc(c.p2), sc(c.p3), sc(c.p4), c.col);
                    break;
                case GhopDrawCmd::CMD_CIRCLE:
                    dl->AddCircle(sc(c.p1), c.f1 * sMin, c.col, c.i1, std::max(0.5f, c.f2 * sMin));
                    break;
                case GhopDrawCmd::CMD_CIRCLE_FILLED:
                    dl->AddCircleFilled(sc(c.p1), c.f1 * sMin, c.col, c.i1);
                    break;
                case GhopDrawCmd::CMD_TRIANGLE:
                    dl->AddTriangle(sc(c.p1), sc(c.p2), sc(c.p3), c.col, std::max(0.5f, c.f1 * sMin));
                    break;
                case GhopDrawCmd::CMD_TRIANGLE_FILLED:
                    dl->AddTriangleFilled(sc(c.p1), sc(c.p2), sc(c.p3), c.col);
                    break;
                case GhopDrawCmd::CMD_POLY_FILLED:
                {
                    if (c.polyPts.size() >= 3)
                    {
                        ImVec2 tmp[32];
                        int n = (int)std::min<size_t>(c.polyPts.size(), 32);
                        for (int k = 0; k < n; ++k)
                            tmp[k] = sc(c.polyPts[k]);
                        dl->AddConvexPolyFilled(tmp, n, c.col);
                    }
                    break;
                }
                case GhopDrawCmd::CMD_RADIAL_GLOW:
                {
                    int segs = (c.i1 >= 8 && c.i1 <= 48) ? c.i1 : 24;
                    float rad = c.f1 * sMin;
                    if (rad > 0.2f)
                    {
                        ImVec2 center = sc(c.p1);
                        ImVec2 uv = ImGui::GetFontTexUvWhitePixel();
                        dl->PrimReserve(segs * 3, segs + 1);
                        ImDrawIdx baseIdx = (ImDrawIdx)dl->_VtxCurrentIdx;
                        dl->PrimWriteVtx(center, uv, c.col);
                        const float step = 6.28318530718f / (float)segs;
                        for (int k = 0; k < segs; ++k)
                        {
                            float a = (float)k * step;
                            dl->PrimWriteVtx(ImVec2(center.x + cosf(a) * rad, center.y + sinf(a) * rad), uv, c.col2);
                        }
                        for (int k = 0; k < segs; ++k)
                        {
                            int next = (k + 1 < segs) ? (k + 1) : 0;
                            dl->PrimWriteIdx(baseIdx);
                            dl->PrimWriteIdx((ImDrawIdx)(baseIdx + 1 + k));
                            dl->PrimWriteIdx((ImDrawIdx)(baseIdx + 1 + next));
                        }
                    }
                    break;
                }
                case GhopDrawCmd::CMD_ARC:
                    dl->PathClear();
                    dl->PathArcTo(sc(c.p1), c.f1 * sMin, c.f2, c.f3, c.i1 > 0 ? c.i1 : 16);
                    dl->PathStroke(c.col, c.b1 ? 1 : 0, std::max(0.5f, c.p2.x * sMin));
                    break;
                case GhopDrawCmd::CMD_TEXT:
                {
                    ImVec2 pos = sc(c.p1);
                    if (c.f1 > 0.0f)
                    {
                        ImFont *f = (c.i1 == 1) ? fntEsp : fntDefault;
                        dl->AddText(f, c.f1 * sMin, pos, c.col, c.text.c_str());
                    }
                    else
                    {
                        dl->AddText(pos, c.col, c.text.c_str());
                    }
                    break;
                }
                case GhopDrawCmd::CMD_BORDER_TEXT:
                {
                    ImFont *f = (c.i1 == 1) ? fntEsp : fntDefault;
                    float sz = c.f1 * sMin;
                    ImVec2 pos = sc(c.p1);
                    float drawX = pos.x;
                    if (c.b1 && f)
                    {
                        ImVec2 ts = f->CalcTextSizeA(sz, FLT_MAX, 0.0f, c.text.c_str());
                        drawX -= ts.x * 0.5f;
                    }
                    if (c.b2)
                    {
                        dl->AddText(f, sz, ImVec2(drawX + 1.0f, pos.y + 1.0f), IM_COL32(0, 0, 0, 255), c.text.c_str());
                        dl->AddText(f, sz, ImVec2(drawX - 1.0f, pos.y - 1.0f), IM_COL32(0, 0, 0, 255), c.text.c_str());
                        dl->AddText(f, sz, ImVec2(drawX + 1.0f, pos.y - 1.0f), IM_COL32(0, 0, 0, 255), c.text.c_str());
                        dl->AddText(f, sz, ImVec2(drawX - 1.0f, pos.y + 1.0f), IM_COL32(0, 0, 0, 255), c.text.c_str());
                    }
                    dl->AddText(f, sz, ImVec2(drawX, pos.y), c.col, c.text.c_str());
                    break;
                }
                case GhopDrawCmd::CMD_BADGE_PILL:
                {
                    float bFontSz = c.f1 * sMin;
                    ImVec2 bTxtSz = fntDefault->CalcTextSizeA(bFontSz, FLT_MAX, 0.0f, c.text.c_str());
                    float bw = bTxtSz.x + 15.0f * sMin;
                    float bh = bTxtSz.y + 5.0f * sMin;
                    ImVec2 base = sc(c.p1);
                    ImVec2 bMin(base.x - bw * 0.5f, base.y);
                    ImVec2 bMax(base.x + bw * 0.5f, base.y + bh);
                    dl->AddRectFilled(bMin, bMax, IM_COL32(10, 13, 19, 195), 5.0f * sMin);
                    dl->AddRect(bMin, bMax, IM_COL32(42, 54, 76, 180), 5.0f * sMin, 0, 1.0f);
                    dl->AddRectFilled(bMin, ImVec2(bMin.x + 2.5f * sMin, bMax.y), c.col, 2.5f * sMin);
                    dl->AddText(fntDefault, bFontSz, ImVec2(bMin.x + 8.5f * sMin, bMin.y + 2.5f * sMin), c.col2, c.text.c_str());
                    break;
                }
                case GhopDrawCmd::CMD_ESP_PILL_TAG:
                {
                    float fontSize = std::max(11.5f, std::min(17.5f, c.f1)) * sMin;
                    std::string label = (c.i1 >= 0) ? (c.text + "  " + std::to_string(c.i1) + "m") : c.text;
                    ImVec2 iconSz = (!c.icon.empty()) ? fntDefault->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, c.icon.c_str()) : ImVec2(0, 0);
                    ImVec2 txtSz  = fntDefault->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, label.c_str());
                    float iconGap = (!c.icon.empty()) ? (5.5f * sMin) : 0.0f;
                    float padX = 8.0f * sMin;
                    float padY = 3.5f * sMin;
                    float pillW = 3.0f * sMin + padX + iconSz.x + iconGap + txtSz.x + padX;
                    float pillH = std::max(iconSz.y, txtSz.y) + padY * 2.0f;
                    ImVec2 pos = sc(c.p1);
                    ImVec2 pMin(pos.x - pillW * 0.5f, pos.y - pillH * 0.5f);
                    ImVec2 pMax(pos.x + pillW * 0.5f, pos.y + pillH * 0.5f);
                    dl->AddRectFilled(pMin, pMax, IM_COL32(11, 14, 20, 205), 6.0f * sMin);
                    dl->AddRect(pMin, pMax, IM_COL32(38, 50, 72, 220), 6.0f * sMin, 0, 1.0f);
                    dl->AddRectFilled(pMin, ImVec2(pMin.x + 3.0f * sMin, pMax.y), c.col, 3.0f * sMin);
                    float curX = pMin.x + 3.0f * sMin + padX;
                    if (!c.icon.empty())
                    {
                        dl->AddText(fntDefault, fontSize, ImVec2(curX, pos.y - iconSz.y * 0.5f), c.col, c.icon.c_str());
                        curX += iconSz.x + iconGap;
                    }
                    dl->AddText(fntDefault, fontSize, ImVec2(curX, pos.y - txtSz.y * 0.5f), IM_COL32(238, 244, 250, 255), label.c_str());
                    if (c.b1)
                    {
                        ImVec2 anchor(pos.x, pMax.y + 5.0f * sMin);
                        dl->AddCircle(anchor, 4.2f * sMin, IM_COL32(8, 10, 14, 190), 14, 1.4f);
                        dl->AddCircleFilled(anchor, 2.3f * sMin, c.col, 12);
                    }
                    break;
                }
                case GhopDrawCmd::CMD_LOOT_CARD:
                {
                    if (c.lootEntries.empty()) break;
                    float fontSz = 11.5f * sMin;
                    float rowH = 16.0f * sMin;
                    float padX = 8.0f * sMin;
                    float padY = 5.0f * sMin;
                    float cardW = 148.0f * sMin;
                    for (const auto &e : c.lootEntries)
                    {
                        if (!e.name) continue;
                        std::string line = (e.count > 1)
                            ? (std::string(e.name) + " x" + std::to_string(e.count))
                            : std::string(e.name);
                        float w = fntDefault->CalcTextSizeA(fontSz, FLT_MAX, 0.0f, line.c_str()).x + 24.0f * sMin;
                        if (w > cardW) cardW = w;
                    }
                    int totalRows = static_cast<int>(c.lootEntries.size()) + (c.lootHidden > 0 ? 1 : 0);
                    float cardH = padY * 2.0f + totalRows * rowH;
                    ImVec2 pos = sc(c.p1);
                    ImVec2 pMin(pos.x - cardW * 0.5f, pos.y);
                    ImVec2 pMax(pos.x + cardW * 0.5f, pos.y + cardH);
                    dl->AddRectFilled(pMin, pMax, IM_COL32(10, 13, 19, 215), 6.0f * sMin);
                    dl->AddRect(pMin, pMax, IM_COL32(42, 54, 76, 200), 6.0f * sMin, 0, 1.0f);
                    float ry = pMin.y + padY;
                    for (const auto &e : c.lootEntries)
                    {
                        if (!e.name) continue;
                        dl->AddCircleFilled(ImVec2(pMin.x + padX + 2.5f * sMin, ry + rowH * 0.5f), 2.5f * sMin, e.col, 8);
                        dl->AddText(fntDefault, fontSz, ImVec2(pMin.x + padX + 9.0f * sMin, ry + 1.5f * sMin), IM_COL32(236, 242, 248, 255), e.name);
                        if (e.count > 1)
                        {
                            std::string cntStr = "x" + std::to_string(e.count);
                            ImVec2 cSz = fntDefault->CalcTextSizeA(fontSz, FLT_MAX, 0.0f, cntStr.c_str());
                            dl->AddText(fntDefault, fontSz, ImVec2(pMax.x - padX - cSz.x, ry + 1.5f * sMin), IM_COL32(56, 210, 240, 235), cntStr.c_str());
                        }
                        ry += rowH;
                    }
                    if (c.lootHidden > 0)
                    {
                        std::string more = "+" + std::to_string(c.lootHidden) + " more";
                        dl->AddText(fntDefault, 10.5f * sMin, ImVec2(pMin.x + padX + 9.0f * sMin, ry + 1.5f * sMin), IM_COL32(130, 145, 168, 220), more.c_str());
                    }
                    break;
                }
                case GhopDrawCmd::CMD_GEAR_BADGE:
                {
                    auto gearColor = [](int lv) -> ImU32 {
                        if (lv <= 0) return IM_COL32(135, 145, 160, 185);
                        if (lv == 1) return IM_COL32(210, 222, 236, 255);
                        if (lv == 2) return IM_COL32(0, 229, 255, 255);
                        if (lv == 3) return IM_COL32(255, 212, 64, 255);
                        return IM_COL32(255, 58, 92, 255);
                    };
                    char hBuf[12], aBuf[12];
                    if (c.i1 > 0) snprintf(hBuf, sizeof(hBuf), "H%d", c.i1);
                    else          snprintf(hBuf, sizeof(hBuf), "H0");
                    if (c.lootHidden > 0) snprintf(aBuf, sizeof(aBuf), "A%d", c.lootHidden);
                    else                  snprintf(aBuf, sizeof(aBuf), "A0");

                    float fSz = 11.0f * sMin;
                    ImVec2 hSz = fntDefault->CalcTextSizeA(fSz, FLT_MAX, 0.0f, hBuf);
                    ImVec2 sSz = fntDefault->CalcTextSizeA(fSz, FLT_MAX, 0.0f, " | ");
                    ImVec2 aSz = fntDefault->CalcTextSizeA(fSz, FLT_MAX, 0.0f, aBuf);
                    float padX = 7.0f * sMin;
                    float pw = hSz.x + sSz.x + aSz.x + padX * 2.0f;
                    float ph = std::max(hSz.y, aSz.y) + 3.5f * sMin;
                    ImVec2 pos = sc(c.p1);
                    ImVec2 pMin(pos.x - pw * 0.5f, pos.y);
                    ImVec2 pMax(pos.x + pw * 0.5f, pos.y + ph);
                    dl->AddRectFilled(pMin, pMax, IM_COL32(10, 13, 19, 195), 4.0f * sMin);
                    dl->AddRect(pMin, pMax, IM_COL32(38, 50, 72, 180), 4.0f * sMin, 0, 1.0f);
                    float curX = pMin.x + padX;
                    float ty = pMin.y + 1.8f * sMin;
                    dl->AddText(fntDefault, fSz, ImVec2(curX, ty), gearColor(c.i1), hBuf);
                    curX += hSz.x;
                    dl->AddText(fntDefault, fSz, ImVec2(curX, ty), IM_COL32(120, 135, 155, 200), " | ");
                    curX += sSz.x;
                    dl->AddText(fntDefault, fSz, ImVec2(curX, ty), gearColor(c.lootHidden), aBuf);
                    break;
                }
                case GhopDrawCmd::CMD_WEAPON_ICON_TAG:
                {
                    float fontSize = std::max(11.5f, std::min(17.5f, c.f1)) * sMin;
                    float iconH = fontSize * 1.15f;
                    float iconW = iconH * 2.25f;
                    bool showText = c.b2 && !c.text.empty();
                    ImVec2 txtSz = showText ? fntDefault->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, c.text.c_str()) : ImVec2(0.0f, 0.0f);
                    float gap = showText ? (6.5f * sMin) : 0.0f;
                    float padX = 7.5f * sMin;
                    float padY = 3.5f * sMin;
                    float stripeW = 3.0f * sMin;
                    float pillW = stripeW + padX + iconW + gap + txtSz.x + padX;
                    float pillH = std::max(iconH, txtSz.y) + padY * 2.0f;
                    ImVec2 pos = sc(c.p1);
                    ImVec2 pMin(pos.x - pillW * 0.5f, pos.y - pillH * 0.5f);
                    ImVec2 pMax(pos.x + pillW * 0.5f, pos.y + pillH * 0.5f);

                    bool activeHand = c.b1;
                    ImU32 bgCol = activeHand ? IM_COL32(11, 14, 20, 212) : IM_COL32(11, 14, 20, 165);
                    ImU32 bdCol = activeHand ? IM_COL32(42, 56, 80, 225) : IM_COL32(55, 70, 95, 165);
                    ImU32 stripeCol = activeHand ? c.col : ((c.col & 0x00FFFFFF) | 0x99000000);
                    ImU32 iconCol = activeHand ? c.col : IM_COL32(165, 185, 208, 225);
                    ImU32 textCol = activeHand ? IM_COL32(238, 244, 250, 255) : IM_COL32(175, 190, 210, 215);

                    dl->AddRectFilled(pMin, pMax, bgCol, 6.0f * sMin);
                    dl->AddRect(pMin, pMax, bdCol, 6.0f * sMin, 0, 1.0f);
                    dl->AddRectFilled(pMin, ImVec2(pMin.x + stripeW, pMax.y), stripeCol, 3.0f * sMin);

                    float curX = pMin.x + stripeW + padX;
                    ImVec2 iMin(curX, pos.y - iconH * 0.5f);
                    ImVec2 iMax(curX + iconW, pos.y + iconH * 0.5f);
                    DrawWeaponSilhouette(dl, iMin, iMax, c.i1, c.text, iconCol);
                    curX += iconW + gap;

                    if (showText)
                    {
                        dl->AddText(fntDefault, fontSize, ImVec2(curX, pos.y - txtSz.y * 0.5f), textCol, c.text.c_str());
                    }
                    break;
                }
            }
        }
    }

private:
    static void DrawWeaponSilhouette(ImDrawList *dl, const ImVec2 &bMin, const ImVec2 &bMax, int weaponId, const std::string &label, ImU32 col)
    {
        if (!dl) return;
        float w = bMax.x - bMin.x;
        float h = bMax.y - bMin.y;
        if (w <= 2.0f || h <= 2.0f) return;

        auto P = [&](float nx, float ny) -> ImVec2 {
            return ImVec2(bMin.x + nx * w, bMin.y + ny * h);
        };
        auto R = [&](float x0, float y0, float x1, float y1, float rnd = 0.0f) {
            dl->AddRectFilled(P(x0, y0), P(x1, y1), col, rnd * h);
        };
        auto Q = [&](float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3) {
            dl->AddQuadFilled(P(x0, y0), P(x1, y1), P(x2, y2), P(x3, y3), col);
        };

        enum WepCat {
            CAT_FIST = 0, CAT_GL, CAT_DP28, CAT_LMG, CAT_SNIPER,
            CAT_AK, CAT_BULLPUP, CAT_AR, CAT_UZI, CAT_DRUM_SMG,
            CAT_SMG, CAT_SHOTGUN, CAT_PISTOL, CAT_CROSSBOW,
            CAT_PAN, CAT_MELEE, CAT_GRENADE
        };

        WepCat cat = CAT_AR;
        if (weaponId == 0)
            cat = CAT_FIST;
        else if (weaponId == 202100)
            cat = CAT_GL;
        else if (weaponId == 105002)
            cat = CAT_DP28;
        else if (weaponId == 105001 || weaponId == 105010)
            cat = CAT_LMG;
        else if (weaponId >= 103001 && weaponId <= 103999)
            cat = CAT_SNIPER;
        else if (weaponId == 101001 || weaponId == 101008 || weaponId == 101009 || weaponId == 101012 || weaponId == 101013)
            cat = CAT_AK;
        else if (weaponId == 101005 || weaponId == 101100)
            cat = CAT_BULLPUP;
        else if (weaponId >= 101000 && weaponId <= 101999)
            cat = CAT_AR;
        else if (weaponId == 102001 || weaponId == 102007)
            cat = CAT_UZI;
        else if (weaponId == 102004 || weaponId == 102005)
            cat = CAT_DRUM_SMG;
        else if (weaponId >= 102000 && weaponId <= 102999)
            cat = CAT_SMG;
        else if (weaponId >= 104000 && weaponId <= 104999)
            cat = CAT_SHOTGUN;
        else if (weaponId >= 106000 && weaponId <= 106999)
            cat = CAT_PISTOL;
        else if (weaponId == 107001)
            cat = CAT_CROSSBOW;
        else if (weaponId == 108004)
            cat = CAT_PAN;
        else if (weaponId >= 108000 && weaponId <= 108999)
            cat = CAT_MELEE;
        else if (weaponId >= 602000 && weaponId <= 602999)
            cat = CAT_GRENADE;
        else
        {
            if (label.find("Fist") != std::string::npos) cat = CAT_FIST;
            else if (label.find("Pan") != std::string::npos) cat = CAT_PAN;
            else if (label.find("Kar") != std::string::npos || label.find("AWM") != std::string::npos || label.find("M24") != std::string::npos || label.find("SKS") != std::string::npos || label.find("SLR") != std::string::npos || label.find("Mini") != std::string::npos || label.find("Mk14") != std::string::npos) cat = CAT_SNIPER;
            else if (label.find("DP") != std::string::npos) cat = CAT_DP28;
            else if (label.find("M249") != std::string::npos || label.find("MG3") != std::string::npos) cat = CAT_LMG;
            else if (label.find("AK") != std::string::npos || label.find("M762") != std::string::npos || label.find("ACE") != std::string::npos) cat = CAT_AK;
            else if (label.find("UZI") != std::string::npos || label.find("Skorpion") != std::string::npos) cat = CAT_UZI;
            else if (label.find("UMP") != std::string::npos || label.find("Vector") != std::string::npos || label.find("MP5") != std::string::npos || label.find("P90") != std::string::npos) cat = CAT_SMG;
            else if (label.find("Frag") != std::string::npos || label.find("Smoke") != std::string::npos || label.find("Molotov") != std::string::npos || label.find("Stun") != std::string::npos) cat = CAT_GRENADE;
        }

        float lw = std::max(1.1f, h * 0.11f);
        switch (cat)
        {
            case CAT_FIST:
                R(0.32f, 0.24f, 0.68f, 0.64f, 0.20f);
                R(0.38f, 0.62f, 0.62f, 0.84f, 0.10f);
                R(0.24f, 0.34f, 0.34f, 0.56f, 0.12f);
                break;
            case CAT_GL:
                R(0.06f, 0.34f, 0.30f, 0.56f, 0.08f);
                Q(0.06f, 0.36f, 0.28f, 0.34f, 0.28f, 0.66f, 0.08f, 0.68f);
                R(0.28f, 0.30f, 0.58f, 0.60f, 0.08f);
                R(0.56f, 0.34f, 0.88f, 0.52f, 0.06f);
                Q(0.34f, 0.58f, 0.44f, 0.58f, 0.40f, 0.86f, 0.30f, 0.86f);
                break;
            case CAT_DP28:
                R(0.04f, 0.42f, 0.28f, 0.62f, 0.06f);
                R(0.26f, 0.36f, 0.62f, 0.56f, 0.05f);
                R(0.30f, 0.20f, 0.56f, 0.34f, 0.18f); // iconic top pan mag
                R(0.62f, 0.40f, 0.96f, 0.49f, 0.03f);
                dl->AddLine(P(0.76f, 0.49f), P(0.84f, 0.82f), col, lw);
                dl->AddLine(P(0.74f, 0.49f), P(0.66f, 0.82f), col, lw);
                break;
            case CAT_LMG:
                R(0.04f, 0.38f, 0.26f, 0.62f, 0.06f);
                R(0.24f, 0.30f, 0.68f, 0.56f, 0.06f);
                R(0.68f, 0.36f, 0.96f, 0.48f, 0.03f);
                R(0.42f, 0.56f, 0.60f, 0.86f, 0.08f); // box ammo drum
                Q(0.28f, 0.56f, 0.36f, 0.56f, 0.32f, 0.82f, 0.24f, 0.82f);
                dl->AddLine(P(0.78f, 0.48f), P(0.86f, 0.84f), col, lw);
                break;
            case CAT_SNIPER:
                Q(0.03f, 0.46f, 0.28f, 0.40f, 0.30f, 0.62f, 0.04f, 0.72f);
                R(0.26f, 0.38f, 0.60f, 0.56f, 0.04f);
                R(0.60f, 0.40f, 0.97f, 0.47f, 0.02f); // long slender barrel
                R(0.92f, 0.37f, 0.98f, 0.50f, 0.02f); // muzzle brake
                R(0.32f, 0.16f, 0.58f, 0.28f, 0.08f); // scope tube
                R(0.36f, 0.28f, 0.40f, 0.38f);
                R(0.50f, 0.28f, 0.54f, 0.38f);
                R(0.40f, 0.56f, 0.50f, 0.74f, 0.03f);
                break;
            case CAT_AK:
                Q(0.04f, 0.42f, 0.24f, 0.38f, 0.24f, 0.58f, 0.05f, 0.68f);
                R(0.24f, 0.36f, 0.66f, 0.56f, 0.04f);
                R(0.66f, 0.40f, 0.95f, 0.48f, 0.02f);
                R(0.84f, 0.31f, 0.88f, 0.41f); // AK front sight
                Q(0.26f, 0.56f, 0.34f, 0.56f, 0.30f, 0.82f, 0.22f, 0.82f);
                // curved banana magazine
                Q(0.45f, 0.56f, 0.54f, 0.56f, 0.58f, 0.74f, 0.49f, 0.74f);
                Q(0.49f, 0.74f, 0.58f, 0.74f, 0.65f, 0.90f, 0.56f, 0.90f);
                break;
            case CAT_BULLPUP:
                R(0.10f, 0.36f, 0.68f, 0.60f, 0.08f);
                R(0.26f, 0.20f, 0.54f, 0.32f, 0.05f);
                R(0.68f, 0.41f, 0.93f, 0.50f, 0.03f);
                Q(0.16f, 0.60f, 0.26f, 0.60f, 0.28f, 0.88f, 0.18f, 0.88f);
                Q(0.46f, 0.60f, 0.54f, 0.60f, 0.52f, 0.84f, 0.44f, 0.84f);
                break;
            case CAT_AR:
                R(0.05f, 0.36f, 0.22f, 0.58f, 0.05f);
                R(0.20f, 0.41f, 0.28f, 0.50f);
                R(0.26f, 0.32f, 0.68f, 0.55f, 0.05f);
                R(0.36f, 0.20f, 0.52f, 0.32f, 0.04f); // optic/rail
                R(0.68f, 0.39f, 0.95f, 0.47f, 0.02f);
                Q(0.29f, 0.55f, 0.37f, 0.55f, 0.33f, 0.84f, 0.25f, 0.84f);
                Q(0.46f, 0.55f, 0.54f, 0.55f, 0.58f, 0.84f, 0.50f, 0.84f);
                break;
            case CAT_UZI:
                dl->AddLine(P(0.14f, 0.42f), P(0.32f, 0.42f), col, lw);
                dl->AddLine(P(0.14f, 0.42f), P(0.14f, 0.60f), col, lw);
                R(0.30f, 0.30f, 0.68f, 0.54f, 0.06f);
                R(0.68f, 0.37f, 0.86f, 0.46f, 0.02f);
                R(0.45f, 0.54f, 0.55f, 0.88f, 0.04f);
                break;
            case CAT_DRUM_SMG:
                Q(0.08f, 0.42f, 0.28f, 0.38f, 0.28f, 0.58f, 0.09f, 0.66f);
                R(0.28f, 0.34f, 0.66f, 0.54f, 0.06f);
                R(0.66f, 0.38f, 0.88f, 0.46f, 0.03f);
                dl->AddCircleFilled(P(0.50f, 0.72f), h * 0.19f, col, 14);
                break;
            case CAT_SMG:
                R(0.12f, 0.36f, 0.26f, 0.54f, 0.04f);
                R(0.26f, 0.30f, 0.66f, 0.54f, 0.06f);
                R(0.66f, 0.37f, 0.88f, 0.46f, 0.03f);
                Q(0.30f, 0.54f, 0.38f, 0.54f, 0.35f, 0.82f, 0.27f, 0.82f);
                Q(0.48f, 0.54f, 0.56f, 0.54f, 0.54f, 0.86f, 0.46f, 0.86f);
                break;
            case CAT_SHOTGUN:
                Q(0.04f, 0.48f, 0.28f, 0.40f, 0.30f, 0.60f, 0.05f, 0.74f);
                R(0.28f, 0.38f, 0.92f, 0.49f, 0.03f);
                R(0.46f, 0.49f, 0.78f, 0.59f, 0.04f); // underbarrel pump
                break;
            case CAT_PISTOL:
                R(0.24f, 0.24f, 0.74f, 0.44f, 0.05f);
                R(0.32f, 0.44f, 0.56f, 0.52f);
                Q(0.26f, 0.44f, 0.40f, 0.44f, 0.34f, 0.84f, 0.20f, 0.84f);
                break;
            case CAT_CROSSBOW:
                R(0.10f, 0.42f, 0.84f, 0.54f, 0.04f);
                dl->AddLine(P(0.68f, 0.14f), P(0.84f, 0.48f), col, lw);
                dl->AddLine(P(0.68f, 0.82f), P(0.84f, 0.48f), col, lw);
                dl->AddLine(P(0.68f, 0.14f), P(0.42f, 0.48f), col, std::max(0.8f, lw * 0.7f));
                dl->AddLine(P(0.68f, 0.82f), P(0.42f, 0.48f), col, std::max(0.8f, lw * 0.7f));
                break;
            case CAT_PAN:
                dl->AddCircleFilled(P(0.62f, 0.50f), h * 0.34f, col, 16);
                R(0.12f, 0.43f, 0.48f, 0.57f, 0.06f);
                break;
            case CAT_MELEE:
                Q(0.16f, 0.62f, 0.78f, 0.20f, 0.84f, 0.34f, 0.24f, 0.74f);
                break;
            case CAT_GRENADE:
                dl->AddCircleFilled(P(0.50f, 0.58f), h * 0.30f, col, 14);
                R(0.44f, 0.18f, 0.56f, 0.32f, 0.04f);
                dl->AddLine(P(0.54f, 0.24f), P(0.66f, 0.38f), col, lw);
                break;
        }
    }

    bool   m_hasArc = false;
    ImVec2 m_arcCenter{};
    float  m_arcRadius = 0.0f;
    float  m_arcMin = 0.0f;
    float  m_arcMax = 0.0f;
    int    m_arcSegs = 16;
};

struct GhopEspFrame
{
    int                  srcW = 0;
    int                  srcH = 0;
    GhopDrawList         drawList;
    GhopIslandSnapshot   island;
    GhopGameInfoSnapshot gameInfo;
};

namespace GhopOverlay
{
    inline std::atomic<bool> g_SurfaceOverlayActive{false};
    inline std::atomic<bool> g_UseInlineFallback{false};
    inline std::atomic<bool> g_SkipScreenshotActive{false};
    inline std::atomic<int>  g_OverlayW{0};
    inline std::atomic<int>  g_OverlayH{0};

    inline GhopDrawList     *g_ActiveRecorder = nullptr;
    inline std::mutex        g_FrameMutex;
    inline GhopEspFrame      g_PublishedFrame;

    inline std::mutex               g_EquipMutex;
    inline std::unordered_map<int, int> g_HelmLvCache;
    inline std::unordered_map<int, int> g_ArmorLvCache;
    inline std::unordered_set<int>      g_PendingHelmIds;
    inline std::unordered_set<int>      g_PendingArmorIds;
    inline std::atomic<int>           g_SpectatorCount{0};
    inline std::atomic<double>        g_HitFxTime{0.0};
    inline std::atomic<float>         g_HitFxDmg{0.0f};
    inline std::atomic<bool>          g_HitFxHead{false};
    inline std::atomic<bool>          g_HitFxHasWorld{false};
    inline std::atomic<float>         g_HitFxWorldX{0.0f};
    inline std::atomic<float>         g_HitFxWorldY{0.0f};
    inline std::atomic<float>         g_HitFxWorldZ{0.0f};

    struct GhopHitBurst
    {
        double   time = 0.0;
        float    dmg = 0.0f;
        bool     head = false;
        bool     hasWorld = false;
        float    wx = 0.0f;
        float    wy = 0.0f;
        float    wz = 0.0f;
        uint32_t seed = 0;
    };
    inline std::mutex   g_HitBurstMutex;
    inline GhopHitBurst g_HitBursts[6]{};
    inline int          g_HitBurstNext = 0;
    inline uint32_t     g_HitBurstSeq = 1;

    inline int FastStaticHelmLv(int itemId)
    {
        if (itemId == 502001) return 1;
        if (itemId == 502002) return 2;
        if (itemId == 502003) return 3;
        if (itemId == 502004 || itemId == 502005 || itemId == 502006) return 4;
        return -1;
    }

    inline int FastStaticArmorLv(int itemId)
    {
        if (itemId == 503001) return 1;
        if (itemId == 503002) return 2;
        if (itemId == 503003) return 3;
        if (itemId == 503004 || itemId == 503005 || itemId == 503006) return 4;
        return -1;
    }

    inline int LookupEquipLevel(bool isHelmet, int itemId)
    {
        if (itemId <= 0) return 0;
        int fast = isHelmet ? FastStaticHelmLv(itemId) : FastStaticArmorLv(itemId);
        if (fast > 0) return fast;

        std::lock_guard<std::mutex> lock(g_EquipMutex);
        auto &cache = isHelmet ? g_HelmLvCache : g_ArmorLvCache;
        auto it = cache.find(itemId);
        if (it != cache.end())
            return it->second;

        auto &pending = isHelmet ? g_PendingHelmIds : g_PendingArmorIds;
        if (pending.size() < 256)
            pending.insert(itemId);
        return 0;
    }

    inline double GetMonotonicSeconds()
    {
        struct timespec ts{};
        clock_gettime(CLOCK_MONOTONIC, &ts);
        return static_cast<double>(ts.tv_sec) + static_cast<double>(ts.tv_nsec) * 1e-9;
    }

    inline void TriggerHitFx(float dmg, bool isHead, bool hasWorld = false, float wx = 0.0f, float wy = 0.0f, float wz = 0.0f)
    {
        double now = GetMonotonicSeconds();
        g_HitFxDmg.store(dmg, std::memory_order_relaxed);
        g_HitFxHead.store(isHead, std::memory_order_relaxed);
        g_HitFxHasWorld.store(hasWorld, std::memory_order_relaxed);
        g_HitFxWorldX.store(wx, std::memory_order_relaxed);
        g_HitFxWorldY.store(wy, std::memory_order_relaxed);
        g_HitFxWorldZ.store(wz, std::memory_order_relaxed);
        g_HitFxTime.store(now, std::memory_order_release);

        std::lock_guard<std::mutex> lock(g_HitBurstMutex);
        GhopHitBurst &slot = g_HitBursts[g_HitBurstNext];
        slot.time = now;
        slot.dmg = dmg;
        slot.head = isHead;
        slot.hasWorld = hasWorld;
        slot.wx = wx;
        slot.wy = wy;
        slot.wz = wz;
        slot.seed = (g_HitBurstSeq++ * 2654435761u) ^ static_cast<uint32_t>(now * 1000.0);
        g_HitBurstNext = (g_HitBurstNext + 1) % 6;
    }

    inline ImU32 HsvToCol32(float h, float s, float v, int alpha = 255)
    {
        float r = 0.0f, g = 0.0f, b = 0.0f;
        ImGui::ColorConvertHSVtoRGB(h, s, v, r, g, b);
        return IM_COL32(static_cast<int>(r * 255.0f), static_cast<int>(g * 255.0f), static_cast<int>(b * 255.0f), alpha);
    }

    inline ImU32 PureHsvToCol32(float h, float s, float v, int alpha = 255)
    {
        if (s <= 0.0f)
        {
            int c = static_cast<int>(v * 255.0f);
            return IM_COL32(c, c, c, alpha);
        }
        h = std::fmod(h, 1.0f);
        if (h < 0.0f) h += 1.0f;
        h *= 6.0f;
        int i = static_cast<int>(h);
        float f = h - static_cast<float>(i);
        float p = v * (1.0f - s);
        float q = v * (1.0f - s * f);
        float t = v * (1.0f - s * (1.0f - f));
        float r = v, g = t, b = p;
        switch (i % 6)
        {
            case 0: r = v; g = t; b = p; break;
            case 1: r = q; g = v; b = p; break;
            case 2: r = p; g = v; b = t; break;
            case 3: r = p; g = q; b = v; break;
            case 4: r = t; g = p; b = v; break;
            case 5: r = v; g = p; b = q; break;
        }
        return IM_COL32(static_cast<int>(r * 255.0f), static_cast<int>(g * 255.0f), static_cast<int>(b * 255.0f), alpha);
    }
} // namespace GhopOverlay
