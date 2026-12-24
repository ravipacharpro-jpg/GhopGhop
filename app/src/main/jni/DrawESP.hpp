// Clean 3D projected ground circle (rewritten safely for BGMI 4.7)
static void Draw3DGroundRing(GhopDrawList *dl, const FVector &origin, float radius,
                             ImU32 col, float thickness, const D3DMatrix &vm)
{
    if (!dl || radius <= 0.0f)
        return;
    const int segs = 24;
    const float twoPi = 6.2831853f;
    ImVec2 pts[25];
    bool valid[25];
    int tmpDist = 0;
    for (int i = 0; i <= segs; ++i)
    {
        float theta = ((float)(i % segs) / (float)segs) * twoPi;
        FVector wp(origin.X + radius * cosf(theta), origin.Y + radius * sinf(theta), origin.Z);
        FVector sc{};
        valid[i] = WorldToScreen(wp, sc, &tmpDist, vm);
        pts[i] = ImVec2(sc.X, sc.Y);
    }
    for (int i = 0; i < segs; ++i)
    {
        if (valid[i] && valid[i + 1])
        {
            dl->AddLine(pts[i], pts[i + 1], IM_COL32(8, 10, 14, 150), thickness + 1.2f);
            dl->AddLine(pts[i], pts[i + 1], col, thickness);
        }
    }
}

// Matte VisionOS Slate-Glass Loot Card for Death Box / Airdrop contents
static void DrawDeadboxLootCard(GhopDrawList *dl, float cx, float topY, ASTExtraPlayerCharacter *localPlayer,
                                APickUpListWrapperActor *pickActor)
{
    (void)localPlayer;
    if (!dl || isObjectInvalid(pickActor))
        return;
    UPickUpDataComponent *comp = pickActor->PickUpDataComponent;
    if (isObjectInvalid(comp))
        return;

    auto &dataList = comp->PickUpDataList;
    int n = dataList.Num();
    if (n <= 0 || n > 60 || !Tools::IsPtrValid(&dataList[0]))
        return;

    GhopLootEntrySnap entries[7];
    int shown = 0;
    int hiddenCount = 0;

    for (int j = 0; j < n; ++j)
    {
        int itemId = dataList[j].ID.TypeSpecificID;
        int cnt = std::max(1, dataList[j].Count);
        unsigned int col = 0;
        const char *name = GetDeadboxItemName(itemId, col);
        if (!name)
            continue;

        bool merged = false;
        for (int k = 0; k < shown; ++k)
        {
            if (entries[k].name == name)
            {
                entries[k].count += cnt;
                merged = true;
                break;
            }
        }
        if (!merged)
        {
            if (shown < 7)
                entries[shown++] = {name, cnt, (ImU32)col};
            else
                hiddenCount++;
        }
    }

    if (shown <= 0)
        return;

    dl->AddDeadboxLootCard(cx, topY, entries, shown, hiddenCount);
}

// Sleek Slate-Glass animated pill badge with FontAwesome icon + distance tag
static void DrawEspPillTag(GhopDrawList *dl, float x, float y, const char *icon,
                           const std::string &title, int distM, ImU32 accentCol,
                           float rawSize = 13.5f, bool pulseAnchor = false)
{
    if (!dl || title.empty())
        return;
    dl->AddEspPillTag(x, y, icon, title, distM, accentCol, rawSize, pulseAnchor);
}

struct DynamicIslandRect
{
    ImVec2 center;
    float width;
    float height;
    float bottomY;
};

// Always-visible Dynamic Island Menu Trigger + Live In-Match Threat Counter
static DynamicIslandRect DrawDynamicIslandCounter(ImDrawList *dl, int screenW,
                                                  const GhopIslandSnapshot &island,
                                                  bool menuOpen, bool showThreats,
                                                  bool espHidden, bool streamMode,
                                                  float invScaleX = 1.0f, float invScaleY = 1.0f)
{
    if (!dl || screenW <= 0)
        return {ImVec2(0.0f, 0.0f), 0.0f, 0.0f, 0.0f};

    enum IslandState { ISLAND_IDLE = 0, ISLAND_WALK = 1, ISLAND_JUMP = 2, ISLAND_CROUCH = 3, ISLAND_AIM = 4 };
    static float s_islandAnimTime = 0.0f;
    static float s_walkLerp = 0.0f;
    static float s_jumpLerp = 0.0f;
    static float s_crouchLerp = 0.0f;
    static float s_aimLerp = 0.0f;
    static float s_pillWidth = 196.0f;
    static float s_menuGlowLerp = 0.0f;

    ImGuiIO &io = ImGui::GetIO();
    float dt = std::min(io.DeltaTime, 0.05f);
    s_islandAnimTime += dt;

    int totalEnemies = island.enemies;
    int totalBots = island.bots;
    bool espActuallyBlanked = (!streamMode && espHidden);
    bool matchTelemetry = (!espActuallyBlanked && showThreats && island.valid);

    IslandState curState = ISLAND_IDLE;
    if (matchTelemetry)
    {
        if (island.isAim) curState = ISLAND_AIM;
        else if (island.isJump) curState = ISLAND_JUMP;
        else if (island.isCrouch) curState = ISLAND_CROUCH;
        else if (island.isWalk) curState = ISLAND_WALK;
    }

    const float lerpSpeed = 5.5f;
    s_walkLerp     = (curState == ISLAND_WALK)   ? std::min(s_walkLerp + dt * lerpSpeed, 1.0f)   : std::max(s_walkLerp - dt * lerpSpeed, 0.0f);
    s_jumpLerp     = (curState == ISLAND_JUMP)   ? std::min(s_jumpLerp + dt * lerpSpeed, 1.0f)   : std::max(s_jumpLerp - dt * lerpSpeed, 0.0f);
    s_crouchLerp   = (curState == ISLAND_CROUCH) ? std::min(s_crouchLerp + dt * lerpSpeed, 1.0f) : std::max(s_crouchLerp - dt * lerpSpeed, 0.0f);
    s_aimLerp      = (curState == ISLAND_AIM)    ? std::min(s_aimLerp + dt * lerpSpeed, 1.0f)    : std::max(s_aimLerp - dt * lerpSpeed, 0.0f);
    s_menuGlowLerp = menuOpen                    ? std::min(s_menuGlowLerp + dt * 7.0f, 1.0f)   : std::max(s_menuGlowLerp - dt * 7.0f, 0.0f);

    float curScale  = 1.0f - (1.0f - 0.88f) * s_crouchLerp;
    float curY      = (matchTelemetry ? 46.0f : 38.0f) + s_jumpLerp * (-8.0f);
    float targetW   = matchTelemetry
        ? (226.0f + 54.0f * std::max(s_walkLerp, s_aimLerp))
        : (192.0f + 18.0f * s_menuGlowLerp);
    s_pillWidth    += (targetW - s_pillWidth) * std::min(1.0f, dt * 10.0f);

    float curWidth  = s_pillWidth * curScale;
    float curHeight = 32.0f * curScale;

    ImVec2 center(screenW * 0.5f, curY);
    ImVec2 pMin(center.x - curWidth * 0.5f, center.y - curHeight * 0.5f);
    ImVec2 pMax(center.x + curWidth * 0.5f, center.y + curHeight * 0.5f);
    float radius = curHeight * 0.5f;

    ImU32 userAccent = ImColor(Settings::ESP::Color::Count[0], Settings::ESP::Color::Count[1],
                               Settings::ESP::Color::Count[2], Settings::ESP::Color::Count[3]);
    bool threatNear = matchTelemetry && (totalEnemies + totalBots > 0);
    ImU32 glowBase = espActuallyBlanked
        ? IM_COL32(70, 90, 120, 255)
        : ((streamMode && espHidden)
            ? IM_COL32(0, 229, 255, 255)
            : ((curState == ISLAND_AIM || threatNear || menuOpen)
                ? IM_COL32(255, 46, 84, 255)
                : ((userAccent & 0x00FFFFFF) | 0xFF000000)));

    // Symmetrical multi-layer glow centered on IslandCenter
    int glowScale = espActuallyBlanked ? 1 : 3;
    for (int i = glowScale; i >= 1; i--)
    {
        float pad = i * 3.0f * curScale;
        int baseAlpha = (espActuallyBlanked ? 10 : (16 + (4 - i) * 12)) + (int)(16.0f * s_menuGlowLerp);
        ImU32 alphaBits = (ImU32)std::min(255, baseAlpha) << 24;
        dl->AddRectFilled(
            ImVec2(pMin.x - pad, pMin.y - pad),
            ImVec2(pMax.x + pad, pMax.y + pad),
            (glowBase & 0x00FFFFFF) | alphaBits,
            radius + pad);
    }

    // Drop shadow + dark Slate-Glass pill body + top highlight
    dl->AddRectFilled(ImVec2(pMin.x, pMin.y + 4.0f * curScale), ImVec2(pMax.x, pMax.y + 4.0f * curScale), IM_COL32(0, 0, 0, 95), radius);
    dl->AddRectFilled(pMin, pMax, IM_COL32(11, 14, 20, espActuallyBlanked ? 205 : 238), radius);
    ImU32 borderCol = (streamMode && espHidden)
        ? IM_COL32(0, 229, 255, 225)
        : (menuOpen
            ? IM_COL32(0, 229, 255, 225)
            : (threatNear ? IM_COL32(255, 46, 84, 185) : IM_COL32(38, 50, 72, 225)));
    dl->AddRect(pMin, pMax, borderCol, radius, 0, 1.2f);
    dl->AddLine(ImVec2(pMin.x + radius, pMin.y + 1.5f), ImVec2(pMax.x - radius, pMin.y + 1.5f), IM_COL32(255, 255, 255, 60), 1.2f);

    ImFont *fnt = ImGui::GetFont();
    float badgeFontSz = 14.0f * curScale;
    float dotRadius = 5.0f * curScale;

    if (matchTelemetry)
    {
        // Left: Real Players (Crimson dot + count)
        ImVec2 dotLeft(pMin.x + 16.0f * curScale, center.y);
        dl->AddCircleFilled(dotLeft, dotRadius, IM_COL32(255, 46, 84, 255), 16);
        std::string realStr = std::to_string(totalEnemies);
        ImVec2 realSz = fnt->CalcTextSizeA(badgeFontSz, FLT_MAX, 0.0f, realStr.c_str());
        dl->AddText(fnt, badgeFontSz, ImVec2(dotLeft.x + dotRadius + 6.0f, center.y - realSz.y * 0.5f), IM_COL32(240, 245, 252, 255), realStr.c_str());

        // Right: Bots (Emerald dot + count)
        ImVec2 dotRight(pMax.x - 16.0f * curScale, center.y);
        dl->AddCircleFilled(dotRight, dotRadius, IM_COL32(25, 216, 117, 255), 16);
        std::string botStr = std::to_string(totalBots);
        ImVec2 botSz = fnt->CalcTextSizeA(badgeFontSz, FLT_MAX, 0.0f, botStr.c_str());
        dl->AddText(fnt, badgeFontSz, ImVec2(dotRight.x - dotRadius - 6.0f - botSz.x, center.y - botSz.y * 0.5f), IM_COL32(240, 245, 252, 255), botStr.c_str());

        // Center animated mini character (moves left-right & up-down) + live status
        std::string centerStr;
        ImU32 centerCol = IM_COL32(200, 212, 228, 255);
        float centerYOffset = 0.0f;
        float charWanderX = 0.0f;
        float charBobY = 0.0f;

        if (curState == ISLAND_AIM)
        {
            centerStr = (island.maxAmmo > 0)
                ? (std::to_string(island.curAmmo) + "/" + std::to_string(island.maxAmmo))
                : std::string("AIM");
            centerCol = IM_COL32(255, 215, 70, 255);
            charBobY = sinf(s_islandAnimTime * 10.0f) * 0.8f;
        }
        else if (curState == ISLAND_JUMP)
        {
            charBobY = sinf(s_islandAnimTime * 8.5f) * 3.5f - 1.5f;
            centerYOffset = charBobY * 0.6f;
            centerStr = "JUMP";
            centerCol = IM_COL32(0, 229, 255, 255);
        }
        else if (curState == ISLAND_CROUCH)
        {
            charBobY = 2.0f + sinf(s_islandAnimTime * 4.0f) * 0.6f;
            centerStr = "CROUCH";
            centerCol = IM_COL32(170, 185, 205, 255);
        }
        else if (curState == ISLAND_WALK)
        {
            charWanderX = sinf(s_islandAnimTime * 2.4f) * 9.0f;
            charBobY = -fabsf(cosf(s_islandAnimTime * 11.0f)) * 2.4f;
            int a = 195 + (int)(60.0f * fabsf(sinf(s_islandAnimTime * 4.0f)));
            centerStr = "WALK";
            centerCol = IM_COL32(0, 229, 255, a);
        }
        else
        {
            charBobY = sinf(s_islandAnimTime * 3.2f) * 1.6f;
            centerStr = (streamMode && espHidden)
                ? "STREAM"
                : (threatNear ? "ALERT" : "IDLE");
            centerCol = (streamMode && espHidden)
                ? IM_COL32(0, 229, 255, 255)
                : (threatNear ? IM_COL32(255, 95, 120, 255) : IM_COL32(145, 165, 190, 255));
        }

        float centerFontSz = 13.5f * curScale;
        ImVec2 cSz = fnt->CalcTextSizeA(centerFontSz, FLT_MAX, 0.0f, centerStr.c_str());
        float figW = 14.0f * curScale;
        float gapPx = 7.0f * curScale;
        float blockW = figW + gapPx + cSz.x;
        float figCx = (center.x - blockW * 0.5f + figW * 0.5f) + charWanderX * 0.45f;
        float figCy = center.y + charBobY;

        float headR = 2.6f * curScale;
        float torsoTopY = figCy - 2.6f * curScale + (curState == ISLAND_CROUCH ? 1.8f * curScale : 0.0f);
        float hipY = figCy + (curState == ISLAND_CROUCH ? 4.8f * curScale : 3.4f * curScale);
        float footY = figCy + (curState == ISLAND_CROUCH ? 6.8f * curScale : 8.2f * curScale);

        dl->AddCircleFilled(ImVec2(figCx, torsoTopY - headR - 0.8f * curScale), headR, centerCol, 12);
        dl->AddLine(ImVec2(figCx, torsoTopY), ImVec2(figCx, hipY), centerCol, 1.8f * curScale);

        if (curState == ISLAND_WALK)
        {
            float stride = sinf(s_islandAnimTime * 11.0f) * 4.5f * curScale;
            dl->AddLine(ImVec2(figCx, torsoTopY + 1.0f * curScale), ImVec2(figCx - stride * 0.8f, hipY + 0.5f * curScale), centerCol, 1.4f * curScale);
            dl->AddLine(ImVec2(figCx, torsoTopY + 1.0f * curScale), ImVec2(figCx + stride * 0.8f, hipY + 0.5f * curScale), centerCol, 1.4f * curScale);
            dl->AddLine(ImVec2(figCx, hipY), ImVec2(figCx + stride, footY), centerCol, 1.6f * curScale);
            dl->AddLine(ImVec2(figCx, hipY), ImVec2(figCx - stride, footY), centerCol, 1.6f * curScale);
        }
        else if (curState == ISLAND_JUMP)
        {
            dl->AddLine(ImVec2(figCx, torsoTopY + 1.0f * curScale), ImVec2(figCx - 4.2f * curScale, torsoTopY - 3.2f * curScale), centerCol, 1.5f * curScale);
            dl->AddLine(ImVec2(figCx, torsoTopY + 1.0f * curScale), ImVec2(figCx + 4.2f * curScale, torsoTopY - 3.2f * curScale), centerCol, 1.5f * curScale);
            dl->AddLine(ImVec2(figCx, hipY), ImVec2(figCx - 3.4f * curScale, footY - 1.5f * curScale), centerCol, 1.6f * curScale);
            dl->AddLine(ImVec2(figCx, hipY), ImVec2(figCx + 3.4f * curScale, footY - 1.5f * curScale), centerCol, 1.6f * curScale);
        }
        else if (curState == ISLAND_AIM)
        {
            dl->AddLine(ImVec2(figCx, torsoTopY + 1.2f * curScale), ImVec2(figCx + 6.5f * curScale, torsoTopY + 0.5f * curScale), IM_COL32(255, 46, 84, 255), 1.8f * curScale);
            dl->AddLine(ImVec2(figCx, hipY), ImVec2(figCx - 2.6f * curScale, footY), centerCol, 1.6f * curScale);
            dl->AddLine(ImVec2(figCx, hipY), ImVec2(figCx + 2.6f * curScale, footY), centerCol, 1.6f * curScale);
        }
        else
        {
            float idleSwing = sinf(s_islandAnimTime * 3.2f) * 1.4f * curScale;
            dl->AddLine(ImVec2(figCx, torsoTopY + 1.0f * curScale), ImVec2(figCx - 3.0f * curScale, hipY + idleSwing * 0.4f), centerCol, 1.4f * curScale);
            dl->AddLine(ImVec2(figCx, torsoTopY + 1.0f * curScale), ImVec2(figCx + 3.0f * curScale, hipY - idleSwing * 0.4f), centerCol, 1.4f * curScale);
            dl->AddLine(ImVec2(figCx, hipY), ImVec2(figCx - 2.4f * curScale, footY), centerCol, 1.6f * curScale);
            dl->AddLine(ImVec2(figCx, hipY), ImVec2(figCx + 2.4f * curScale, footY), centerCol, 1.6f * curScale);
        }

        float txtX = center.x - blockW * 0.5f + figW + gapPx;
        dl->AddText(fnt, centerFontSz, ImVec2(txtX, center.y - cSz.y * 0.5f + centerYOffset), centerCol, centerStr.c_str());
    }
    else
    {
        float pulse = 0.5f + 0.5f * sinf(s_islandAnimTime * 3.5f);
        ImVec2 dotLeft(pMin.x + 16.0f * curScale, center.y);
        ImU32 leftCol = espActuallyBlanked
            ? IM_COL32(110, 130, 155, 210)
            : ((streamMode && espHidden)
                ? IM_COL32(0, 229, 255, 235)
                : (menuOpen ? IM_COL32(0, 229, 255, 255) : IM_COL32(255, 46, 84, 210 + (int)(45.0f * pulse))));
        dl->AddCircleFilled(dotLeft, dotRadius, leftCol, 16);

        const char *brandLeft = "Ghop";
        const char *brandRight = "Ghop";
        const char *suffixTxt = (streamMode && espHidden)
            ? " STREAM"
            : (espActuallyBlanked ? " HIDDEN" : (menuOpen ? " OPEN" : " 4.7"));
        ImVec2 s1 = fnt->CalcTextSizeA(badgeFontSz, FLT_MAX, 0.0f, brandLeft);
        ImVec2 s2 = fnt->CalcTextSizeA(badgeFontSz, FLT_MAX, 0.0f, brandRight);
        ImVec2 s3 = fnt->CalcTextSizeA(badgeFontSz, FLT_MAX, 0.0f, suffixTxt);
        float totalTxtW = s1.x + s2.x + s3.x;
        float tx = center.x - totalTxtW * 0.5f;
        float ty = center.y - s1.y * 0.5f;
        dl->AddText(fnt, badgeFontSz, ImVec2(tx, ty), IM_COL32(238, 244, 250, 255), brandLeft);
        dl->AddText(fnt, badgeFontSz, ImVec2(tx + s1.x, ty), IM_COL32(255, 46, 84, 255), brandRight);
        dl->AddText(fnt, badgeFontSz, ImVec2(tx + s1.x + s2.x, ty),
                    espActuallyBlanked ? IM_COL32(130, 150, 175, 230) : IM_COL32(0, 229, 255, 255), suffixTxt);

        ImVec2 dotRight(pMax.x - 16.0f * curScale, center.y);
        const char *rightIcon = espHidden ? ICON_FA_EYE_SLASH : (menuOpen ? ICON_FA_CHEVRON_UP : ICON_FA_BARS);
        float iconSzPx = 12.0f * curScale;
        ImVec2 rSz = fnt->CalcTextSizeA(iconSzPx, FLT_MAX, 0.0f, rightIcon);
        dl->AddText(fnt, iconSzPx, ImVec2(dotRight.x - rSz.x * 0.5f, center.y - rSz.y * 0.5f),
                    (streamMode && espHidden) ? IM_COL32(0, 229, 255, 255) : (menuOpen ? IM_COL32(0, 229, 255, 255) : IM_COL32(180, 196, 218, 230)), rightIcon);
    }

    if (curState == ISLAND_JUMP && s_jumpLerp > 0.2f)
    {
        int tailA = (int)((1.0f - s_jumpLerp) * 140.0f);
        dl->AddRectFilled(ImVec2(pMin.x + 18.0f, pMax.y + 2.0f), ImVec2(pMax.x - 18.0f, pMax.y + 5.0f), IM_COL32(0, 229, 255, tailA), 3.0f);
    }

    g_IslandAnchorX = (invScaleX > 0.0f) ? (center.x * invScaleX) : center.x;
    g_IslandAnchorY = (invScaleY > 0.0f) ? (pMax.y * invScaleY) : pMax.y;
    return {center, curWidth, curHeight, pMax.y};
}

void RenderGameInformationUI(const GhopGameInfoSnapshot &gi, bool allowRender)
{
    if (!(CheckAccess && CheckAccess2 == 1))
        return;

    if (Alert360 || EnemyisAimingAtYou)
    {
        blinkTimer += ImGui::GetIO().DeltaTime;
        if (blinkTimer > 0.60f)
        {
            blinkTimer = 0.0f;
            blinkState = !blinkState;
        }
    }

    if (GameInfo && allowRender)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.000f, 0.000f, 0.000f, 0.784f));
        ImGui::SetNextWindowPos(ImVec2(340, 11), ImGuiCond_FirstUseEver, ImVec2(0.15f, 0.1f));
        if (ImGui::Begin(OBFUSCATE("###Gameinformation"), 0, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Text(OBFUSCATE("Game Information"));
            ImGui::Separator();

            if (gi.inMatch)
            {
                Textt4 = oxorany("Travelled distance: ");
                Textt5 = oxorany("m (");
                Textt6 = oxorany("m/s)");
                Textt3 = oxorany(" team, real players: ");
                Textt2 = oxorany(" players alive with ");
                stringstream format2stream2;
                stringstream forma2stream;
                format2stream2 << std::fixed << std::setprecision(2) << GameInfovelocity;
                forma2stream << std::fixed << std::setprecision(0) << DistanceTravelled;
                string Textt = to_string(gi.alivePlayerNum) + Textt2 + to_string(gi.aliveTeamNum) + Textt3 + to_string(gi.onlinePlayer);
                string Textttt = Textt4 + forma2stream.str() + Textt5 + format2stream2.str() + Textt6;
                ImGui::Text((Textt).c_str());
                ImGui::Text((Textttt).c_str());
                ImGui::Separator();
                ImGui::Text(gi.matchStatus.c_str());
                ImGui::SameLine();
                ImGuiIO &io = ImGui::GetIO();
                char fpsText[64];
                sprintf(fpsText, oxorany(" FPS %.2f"), io.Framerate);
                ImGui::Text(OBFUSCATE("%s"), fpsText);
            }
            else
            {
                ImGui::Text(OBFUSCATE("Not in match."));
                DistanceTravelled = 0;
            }
        }
        ImGui::End();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
    }
}

void GameInformationThread()
{
    GhopGameInfoSnapshot gi{};
    auto GWorld = GetWorld();
    UNetDriver *NetDriver = GWorld ? GWorld->NetDriver : nullptr;
    gi.inMatch = (GWorld && NetDriver);
    gi.alivePlayerNum = alivePlayerNum;
    gi.aliveTeamNum = aliveTeamNum;
    gi.onlinePlayer = OnlinePlayer;
    gi.playerPerTeam = playerPerTeam;
    gi.matchStatus = isMatchFinish;
    RenderGameInformationUI(gi, !HideESP);
}
void *GameInformation(void *)
{
	vector<float> avgVelo;
	while (true)
	{
		int tickMs = (UpdateTickValue >= 16) ? UpdateTickValue : 100;
		bool slept = false;
		bool gameInfoAllow = GhopOverlay::g_SurfaceOverlayActive.load(std::memory_order_relaxed) || !HideESP;
		if (GameInfo && gameInfoAllow)
		{
			auto GWorld = GetWorld();
			if (GWorld)
			{
				UNetDriver *NetDriver = GWorld->NetDriver;
				if (NetDriver)
				{
					if (g_PlayerCharacter && Tools::IsPtrValid(g_PlayerCharacter->RootComponent))
					{
						auto rootc = g_PlayerCharacter->RootComponent;
						FVector Pi = rootc->RelativeLocation;
						Pi.Z = 0;
						std::this_thread::sleep_for(std::chrono::milliseconds(tickMs));
						slept = true;
						if (g_PlayerCharacter && Tools::IsPtrValid(g_PlayerCharacter->RootComponent))
						{
							FVector Pf = g_PlayerCharacter->RootComponent->RelativeLocation;
							Pf.Z = 0;

							float displacement = ((GetDistVec(Pf, Pi)) / 100); // metre
							float velocity = ((displacement * 1000) / (float)tickMs); // m/s
							DistanceTravelled += displacement;
							if (avgVelo.size() < 5)
							{
								avgVelo.push_back(velocity);
							}
							else
							{
								double maxii = *max_element(avgVelo.begin(), avgVelo.end());
								GameInfovelocity = maxii;
								avgVelo.clear();
							}
							GameInfovelocity = velocity;
						}
					}
				}
			}
		}
		if (!slept)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(tickMs));
		}
	}
}



void DrawESP(GhopDrawList *draw, int screenWidth, int screenHeight, GhopEspFrame *outFrame = nullptr, float deltaTime = 0.016f)
{
    struct GhopRecorderScope {
        explicit GhopRecorderScope(GhopDrawList *rec) { GhopOverlay::g_ActiveRecorder = rec; }
        ~GhopRecorderScope() { GhopOverlay::g_ActiveRecorder = nullptr; }
    } recorderGuard(draw);

if (outFrame)
{
    outFrame->island = GhopIslandSnapshot{};
    outFrame->gameInfo = GhopGameInfoSnapshot{};
    outFrame->gameInfo.matchStatus = isMatchFinish;
}
if (CheckAccess && CheckAccess2 == 1)
   {
		g_IslandEnemies = 0;
		g_IslandBots = 0;
		g_IslandLocalPlayer = nullptr;

		auto Actors = GetActors();
		
		int totalEnemies = 0, totalBots = 0;

		ASTExtraPlayerCharacter *localPlayer = 0;
		ASTExtraPlayerController *localController = 0;


		for (int i = 0; i < Actors.size(); i++)
		{
			auto Actor = Actors[i];
			if (isObjectInvalid(Actor))
				continue;

			if (Actor->IsA(ASTExtraPlayerController::StaticClass()))
			{
				localController = (ASTExtraPlayerController *)Actor;
				break;
			}
		}

		if (localController)
		{
			for (int i = 0; i < Actors.size(); i++)
			{
				auto Actor = Actors[i];
				if (isObjectInvalid(Actor))
					continue;

				if (Actor->IsA(ASTExtraPlayerCharacter::StaticClass()))
				{
					if (((ASTExtraPlayerCharacter *)Actor)->PlayerKey ==
						localController->PlayerKey)
					{
						localPlayer = (ASTExtraPlayerCharacter *)Actor;
						break;
					}
				}
			}

			if (localPlayer)
			{
				g_IslandLocalPlayer = localPlayer;

				if (outFrame)
				{
					outFrame->island.valid = true;
					outFrame->island.isAim = (localPlayer->bIsGunADS || localPlayer->bIsWeaponFiring);
					outFrame->island.isJump = (Tools::IsPtrValid(localPlayer->CharacterMovement) && localPlayer->CharacterMovement->IsFalling());
					outFrame->island.isCrouch = (localPlayer->PoseState == ESTEPoseState::ESTEPoseState__Crouch ||
					                             localPlayer->PoseState == ESTEPoseState::ESTEPoseState__CrouchSprint);
					FVector vel = localPlayer->GetVelocity();
					outFrame->island.isWalk = (fabsf(vel.X) > 25.0f || fabsf(vel.Y) > 25.0f);
					if (outFrame->island.isAim)
					{
						auto wmc = localPlayer->WeaponManagerComponent;
						if (Tools::IsPtrValid(wmc))
						{
							auto curWep = (ASTExtraShootWeapon *)wmc->CurrentWeaponReplicated;
							if (!isObjectInvalid(curWep))
							{
								outFrame->island.curAmmo = curWep->GetCurBulletNumInClipForUI();
								outFrame->island.maxAmmo = curWep->CurMaxBulletNumInOneClip;
							}
						}
					}
				}

			bool renderEspNow = GhopOverlay::g_SurfaceOverlayActive.load(std::memory_order_relaxed) || !HideESP;
			if (renderEspNow)
			{
				FVector ViewPosY{0, 0, 0};
				if (localPlayer)
				{
					ViewPosY = localPlayer->GetBonePos("Head", {});
					ViewPosY.Z += 10.f;
				}
				D3DMatrix ViewMatrix = GetMatrix(); // Hoisted once per frame for zero-lag ESP
				float espTime = (float)GhopOverlay::GetMonotonicSeconds();
				float bestAimWarnDist = FLT_MAX;
				float bestGrWarnDist = FLT_MAX;
				std::string bestGrWarnLabel;
				ASTExtraGameStateBase *curGameState = nullptr;

				for (int i = 0; i < Actors.size(); i++)
				{
					auto Actor = Actors[i];
					if (isObjectInvalid(Actor))
						continue;


                                            
			if (BulletPosition)
            {
                 std::string bulletType = GetBulletType(Actor->GetName());
               if (bulletType == "Bullet")  // Sadece gerçek mermileri çiz
                {
                 FVector2D BulletPos;
                  if (BulletPosition && W2S(Actor->K2_GetActorLocation(), &BulletPos))
                  {
               draw->AddCircle(ImVec2(BulletPos.X, BulletPos.Y), 2.f, IM_COL32(255, 0, 0, 255), 6, 1.0f);
                  } 
                }
			}

					if (Actor->IsA(ASTExtraPlayerCharacter::StaticClass()))
				 	{

				        auto Player = (ASTExtraPlayerCharacter *)Actor;		

                        if (!localController->PlayerCameraManager || !Tools::IsPtrValid(Player->RootComponent))
                            continue;
                        if (Player->PlayerKey == localController->PlayerKey || Player->TeamID == localController->TeamID)
                            continue;
                        if (Player->bDead || Player->bHidden)
                            continue;

                        float Distance = localPlayer->GetDistanceTo(Player) / 100.0f;
                        if (Distance > 650.0f)
                            continue;

                        std::string SkipModel = Player->PlayerName.ToString();
                        if (SkipModel == "ModelTarget")
                            continue;

                        if (Player->bEnsure)
                            totalBots++;
                        else
                            totalEnemies++;

                        long PlayerBoxClrCf;

                         FVector screenPos1 = localController->PlayerCameraManager->GetCameraLocation();
                         screenPos1.Z += 320.0f;
                         
                         if (Player->IsInvincible) {
    PlayerBoxClrCf = ImColor(Settings::ESP::Color::Invincible[0], Settings::ESP::Color::Invincible[1], Settings::ESP::Color::Invincible[2], Settings::ESP::Color::Invincible[3]);
                         } else {
     
                         if (!localController->LineOfSightTo(Player, screenPos1, true)) // not visible
                         {

                         if (Player->bEnsure) 
						 {
                          PlayerBoxClrCf = ImColor(Settings::ESP::Color::Bot[0], Settings::ESP::Color::Bot[1], Settings::ESP::Color::Bot[2], Settings::ESP::Color::Bot[3]);
                         }
						 else 
						 {
                          PlayerBoxClrCf = ImColor(Settings::ESP::Color::NoVisible[0], Settings::ESP::Color::NoVisible[1], Settings::ESP::Color::NoVisible[2], Settings::ESP::Color::NoVisible[3]);
                         }

                         }
                         else if (!localController->LineOfSightTo(Actor, {0, 0, 0}, true)) // silent view
                         {

                         if (AutoSilentGodView)
                         {
                          PlayerBoxClrCf = ImColor(Settings::ESP::Color::SilentView[0], Settings::ESP::Color::SilentView[1], Settings::ESP::Color::SilentView[2], Settings::ESP::Color::SilentView[3]);
                         } 
						 else if (Player->bEnsure) 
						 {
                         PlayerBoxClrCf = ImColor(Settings::ESP::Color::Bot[0], Settings::ESP::Color::Bot[1], Settings::ESP::Color::Bot[2], Settings::ESP::Color::Bot[3]);
                         }   
						 else                  
						 {
                         PlayerBoxClrCf = ImColor(Settings::ESP::Color::NoVisible[0], Settings::ESP::Color::NoVisible[1], Settings::ESP::Color::NoVisible[2], Settings::ESP::Color::NoVisible[3]);
                         }    

                         }
                         else if (Player->bEnsure) 
						 {
                         PlayerBoxClrCf = ImColor(Settings::ESP::Color::VisibleBot[0], Settings::ESP::Color::VisibleBot[1], Settings::ESP::Color::VisibleBot[2], Settings::ESP::Color::VisibleBot[3]);
                         } 
						 else 
						 {
                         PlayerBoxClrCf = ImColor(Settings::ESP::Color::Visible[0], Settings::ESP::Color::Visible[1], Settings::ESP::Color::Visible[2], Settings::ESP::Color::Visible[3]);
                         } 
                         }
                         if (Alert360)
                         {
                             // Matte directional compass chevron (non-blinking)
                             bool HAXBEYAlert360 = false;
                             FVector MyPosition{0, 0, 0}, EntityPosition{0, 0, 0};
                             ASTExtraVehicleBase* CurrentVehicle = Player->CurrentVehicle;
                             if (CurrentVehicle && CurrentVehicle->RootComponent) {
                                 MyPosition = CurrentVehicle->RootComponent->RelativeLocation;
                             } else if (Player->RootComponent) {
                                 MyPosition = Player->RootComponent->RelativeLocation;
                             }
                             ASTExtraVehicleBase* CurrentVehicleAI = localPlayer->CurrentVehicle;
                             if (CurrentVehicleAI && CurrentVehicleAI->RootComponent) {
                                 EntityPosition = CurrentVehicleAI->RootComponent->RelativeLocation;
                             } else if (localPlayer->RootComponent) {
                                 EntityPosition = localPlayer->RootComponent->RelativeLocation;
                             }
                             FVector EntityPos = WorldToRadar(localController->PlayerCameraManager->CameraCache.POV.Rotation.Yaw, MyPosition, EntityPosition, NULL, NULL, Vector3(glWidth, glHeight, 0), HAXBEYAlert360);
                             FVector angle = FVector();
                             Vector3 toEntity = Vector3((float)(glWidth / 2) - EntityPos.X, (float)(glHeight / 2) - EntityPos.Y, 0.0f);
                             VectorAnglesRadar(toEntity, angle);
                             const float rad = DEG2RAD(angle.Y + 180.f);
                             const float radarR = 152.0f;
                             const float px = (glWidth * 0.5f) + radarR * cosf(rad);
                             const float py = (glHeight * 0.5f) + radarR * sinf(rad);
                             if (Player->Health == 0.00f)
                             {
                                 draw->AddCircleFilled(ImVec2(px, py), 3.8f, PlayerBoxClrCf, 12);
                             }
                             else if (playerstatus(Player->CurrentStates) == "PARACHUTE")
                             {
                                 draw->AddText(ImVec2(px - 6.0f, py - 6.0f), PlayerBoxClrCf, ICON_FA_PARACHUTE_BOX);
                             }
                             else
                             {
                                 float sz = Player->bEnsure ? 6.5f : 8.5f;
                                 float fx = cosf(rad), fy = sinf(rad);
                                 float sx = -fy, sy = fx;
                                 ImVec2 tip(px + fx * sz, py + fy * sz);
                                 ImVec2 left(px - fx * (sz * 0.55f) + sx * (sz * 0.65f), py - fy * (sz * 0.55f) + sy * (sz * 0.65f));
                                 ImVec2 right(px - fx * (sz * 0.55f) - sx * (sz * 0.65f), py - fy * (sz * 0.55f) - sy * (sz * 0.65f));
                                 draw->AddTriangleFilled(tip, left, right, PlayerBoxClrCf);
                                 draw->AddTriangle(tip, left, right, IM_COL32(8, 10, 14, 210), 1.3f);
                             }
                         }
											
						
						auto rootc = Player->RootComponent;
						FVector PlayerPos = *(FVector *)((uintptr_t)rootc + 0x1E4);
						//FVector PlayerPos = Actor->K2_GetActorLocation();
						if (!WorldToScreenPlayer(PlayerPos, Screen, &distanceX, ViewMatrix))
							continue;
									

						if (EnemyisAimingAtYou && playerstatus(Player->CurrentStates) == "Aiming")
						{
							if (Distance < bestAimWarnDist)
								bestAimWarnDist = Distance;
						}

						// Unified frosted VisionOS micro-nameplate ([Team] Name • 45m)
						float infoNextY = (Screen.Y + Screen.Z) + 6.0f;
						if (PlayerName || PlayerTeamID || PlayerDistance)
						{
							std::string badgeStr;
							if (PlayerTeamID)
								badgeStr += "[" + std::to_string((int)Player->TeamID) + "] ";
							if (PlayerName)
								badgeStr += Player->bEnsure ? "Bot" : Player->PlayerName.ToString();
							if (PlayerDistance)
							{
								if (!badgeStr.empty()) badgeStr += " | ";
								badgeStr += std::to_string((int)Distance) + "m";
							}

							ImU32 stripeCol = (ImU32)PlayerBoxClrCf;
							ImU32 textCol = IM_COL32(236, 242, 248, 255);
							if (Player->Health <= 0.0f)
								textCol = IM_COL32(215, 220, 228, 220);
							else if (Player->bEnsure)
								textCol = ImColor(Settings::ESP::Color::BotName[0], Settings::ESP::Color::BotName[1], Settings::ESP::Color::BotName[2], Settings::ESP::Color::BotName[3]);
							else if (PlayerName)
								textCol = ImColor(Settings::ESP::Color::PlayerName[0], Settings::ESP::Color::PlayerName[1], Settings::ESP::Color::PlayerName[2], Settings::ESP::Color::PlayerName[3]);

							float bFontSz = std::max(11.5f, std::min(16.0f, Settings::ESP::Size::PlayerName));
							infoNextY = draw->AddBadgePill(Screen.X, infoNextY, bFontSz, stripeCol, textCol, badgeStr);
						}

						if (PlayerArmor)
						{
							int helmLv = 0, armorLv = 0;
							auto *avatarComp = Player->AvatarComponent2;
							if (!isObjectInvalid(avatarComp) && avatarComp->IsA(UCharacterAvatarComponent2::StaticClass()))
							{
								const auto &syncData = avatarComp->NetAvatarData.SlotSyncData;
								int nSlots = syncData.Num();
								if (nSlots > 0 && nSlots < 64 && Tools::IsPtrValid(const_cast<void *>(static_cast<const void *>(&syncData[0]))))
								{
									for (int s = 0; s < nSlots; ++s)
									{
										int sid = syncData[s].SlotID;
										int iid = syncData[s].ItemId;
										int aid = syncData[s].AdditionalItemID;
										if (sid == 9)
										{
											int lv = GhopOverlay::LookupEquipLevel(true, iid);
											if (lv <= 0 && aid > 0) lv = GhopOverlay::LookupEquipLevel(true, aid);
											if (lv > helmLv) helmLv = lv;
										}
										else if (sid == 10)
										{
											int lv = GhopOverlay::LookupEquipLevel(false, iid);
											if (lv <= 0 && aid > 0) lv = GhopOverlay::LookupEquipLevel(false, aid);
											if (lv > armorLv) armorLv = lv;
										}
									}
								}
							}
							if (helmLv > 0 || armorLv > 0)
							{
								infoNextY = draw->AddGearBadge(Screen.X, infoNextY, helmLv, armorLv);
							}
						}

						if (PlayerID)
						{
							std::string uidStr = Player->PlayerUID.ToString();
							DrawBorderString(font2, Settings::ESP::Size::PlayerID, uidStr, Screen.X, infoNextY, ImColor(Settings::ESP::Color::PlayerID[0], Settings::ESP::Color::PlayerID[1], Settings::ESP::Color::PlayerID[2], Settings::ESP::Color::PlayerID[3]), true);
							infoNextY += 14.0f;
						}

						if (EnemyAiming && playerstatus(Player->CurrentStates) == "Aiming")
						{
							DrawBorderString(font2, Settings::ESP::Size::Aiming, "AIMING", Screen.X, infoNextY, ImColor(Settings::ESP::Color::Aiming[0], Settings::ESP::Color::Aiming[1], Settings::ESP::Color::Aiming[2], Settings::ESP::Color::Aiming[3]), true);
						}

						if (PlayerLine)
						{
							if (Player->Health > 0)
							{
								float originX = (g_IslandAnchorX > 1.0f) ? g_IslandAnchorX : (glWidth * 0.5f);
								float originY = (g_IslandAnchorY > 1.0f) ? g_IslandAnchorY : 54.0f;
								float endX = Screen.X;
								float endY = (PlayerBox == true) ? Screen.Y : (Screen.Y - 27.0f);
								float lineW = Settings::ESP::Size::Line + ((!Player->bEnsure && Distance < 35.0f) ? 0.5f : 0.0f);
								ImU32 baseCol = (ImU32)PlayerBoxClrCf;
								ImU32 colRgb = baseCol & 0x00FFFFFF;

								// 3-segment alpha-tapered tactical line originating from Dynamic Island bottom edge
								float x1 = originX + (endX - originX) * 0.35f;
								float y1 = originY + (endY - originY) * 0.35f;
								float x2 = originX + (endX - originX) * 0.72f;
								float y2 = originY + (endY - originY) * 0.72f;
								draw->AddLine(ImVec2(originX, originY), ImVec2(x1, y1), colRgb | 0x38000000, std::max(0.8f, lineW * 0.65f));
								draw->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), colRgb | 0x8C000000, std::max(0.9f, lineW * 0.85f));
								draw->AddLine(ImVec2(x2, y2), ImVec2(endX, endY), baseCol, lineW);

								// Minimal matte diamond target anchor
								float dR = 3.2f;
								draw->AddQuadFilled(
									ImVec2(endX, endY - dR), ImVec2(endX + dR, endY),
									ImVec2(endX, endY + dR), ImVec2(endX - dR, endY), baseCol);
							}
						}

						if (EnemyWeapon)
						{
							int baseOffsetWp = 24;
							if (HealthStyle == 1)
								baseOffsetWp += 10;

							std::string weaponname = "Fist";
							if (auto WeaponManagerComponent = Player->WeaponManagerComponent)
							{
								auto PropSlot = WeaponManagerComponent->GetCurrentUsingPropSlot();
								if ((int)PropSlot.GetValue() >= 1 && (int)PropSlot.GetValue() <= 3)
								{
									if (auto CurrentWeaponReplicated = WeaponManagerComponent->CurrentWeaponReplicated)
									{
										weaponname = CurrentWeaponReplicated->GetWeaponName().ToString();
									}
								}
							}

							ImU32 wpCol;
							const char *wpIcon = ICON_FA_CROSSHAIRS;
							bool isReload = (playerstatus(Player->CurrentStates) == "RELOADING");
							if (weaponname == "Fist")
							{
								wpCol = IM_COL32(25, 216, 117, 255);
								wpIcon = ICON_FA_BOLT;
							}
							else if (isReload)
							{
								wpCol = IM_COL32(240, 175, 55, 255);
								weaponname += " [RLD]";
							}
							else
							{
								wpCol = ImColor(Settings::ESP::Color::EnemyWeapon[0], Settings::ESP::Color::EnemyWeapon[1], Settings::ESP::Color::EnemyWeapon[2], Settings::ESP::Color::EnemyWeapon[3]);
							}
							DrawEspPillTag(draw, Screen.X, Screen.Y - baseOffsetWp, wpIcon, weaponname, -1, wpCol, Settings::ESP::Size::EnemyWeapon, false);
						}

						if (PlayerHealth)
						{
							if (HealthStyle == 0)
							{
								float barH = Screen.Z + 8.0f;
								float bx = Screen.X - (Screen.Z / 4.0f) - 5.0f;
								float by = Screen.Y - 4.0f;
								float pct = 0.0f;
								ImU32 hpCol;
								if (Player->Health > 0.0f && Player->HealthMax > 0.0f)
								{
									pct = std::max(0.0f, std::min(1.0f, Player->Health / Player->HealthMax));
									hpCol = (Player->Health > 70.0f)
										? ImColor(Settings::ESP::Color::Health1[0], Settings::ESP::Color::Health1[1], Settings::ESP::Color::Health1[2], Settings::ESP::Color::Health1[3])
										: ((Player->Health > 30.0f)
											? ImColor(Settings::ESP::Color::Health2[0], Settings::ESP::Color::Health2[1], Settings::ESP::Color::Health2[2], Settings::ESP::Color::Health2[3])
											: ImColor(Settings::ESP::Color::Health3[0], Settings::ESP::Color::Health3[1], Settings::ESP::Color::Health3[2], Settings::ESP::Color::Health3[3]));
								}
								else
								{
									if (Tools::IsPtrValid(Player->NearDeatchComponent) && Player->NearDeatchComponent->BreathMax > 0.0f)
										pct = std::max(0.0f, std::min(1.0f, Player->NearDeatchComponent->Breath / Player->NearDeatchComponent->BreathMax));
									hpCol = ImColor(Settings::ESP::Color::Health3[0], Settings::ESP::Color::Health3[1], Settings::ESP::Color::Health3[2], Settings::ESP::Color::Health3[3]);
								}
								draw->AddRectFilled(ImVec2(bx, by), ImVec2(bx + 4.0f, by + barH), IM_COL32(11, 14, 20, 210), 2.0f);
								if (pct > 0.0f)
									draw->AddRectFilled(ImVec2(bx, by + barH * (1.0f - pct)), ImVec2(bx + 4.0f, by + barH), hpCol, 2.0f);
								draw->AddRect(ImVec2(bx, by), ImVec2(bx + 4.0f, by + barH), IM_COL32(38, 50, 72, 220), 2.0f, 0, 1.0f);
							}

							if (HealthStyle == 1)
							{
								float maxHp = (Player->HealthMax > 0.0f) ? Player->HealthMax : 100.0f;
								float curHp = std::max(0.0f, std::min(Player->Health, maxHp));
								float pct = curHp / maxHp;
								float barWidth = std::max(44.0f, (density / 8.0f) - 13.0f);
								float barHeight = 6.0f;
								ImVec2 barStart(Screen.X - barWidth * 0.5f, Screen.Y - 12.0f);
								ImVec2 barEndRect(barStart.x + barWidth, barStart.y + barHeight);
								ImVec2 barEndFilled(barStart.x + barWidth * pct, barStart.y + barHeight);

								ImU32 barColor;
								if (curHp > 70.0f)
									barColor = IM_COL32(25, 216, 117, 255);
								else if (curHp > 30.0f)
									barColor = IM_COL32(255, 195, 35, 255);
								else
								{
									float pulseHp = 0.5f + 0.5f * sinf(espTime * 10.0f);
									barColor = IM_COL32(255, (int)(35 + 45 * pulseHp), 70, 255);
								}
								draw->AddRectFilled(barStart, barEndRect, IM_COL32(11, 14, 20, 215), 3.0f);
								if (pct > 0.0f)
									draw->AddRectFilled(barStart, barEndFilled, barColor, 3.0f);
								draw->AddRect(barStart, barEndRect, IM_COL32(38, 50, 72, 230), 3.0f, 0, 1.0f);
							}

							if (HealthStyle == 2)
							{
								int baseOffset = 5.2;
								if (PlayerName) baseOffset += 16;
								if (PlayerTeamID) baseOffset += 16;
								Text = std::to_string((int)Player->Health) + " HP";
								DrawBorderString(font2, Settings::ESP::Size::TextHealth, Text, Screen.X, (Screen.Y + Screen.Z) + baseOffset, ImColor(Settings::ESP::Color::TextHealth[0], Settings::ESP::Color::TextHealth[1], Settings::ESP::Color::TextHealth[2], Settings::ESP::Color::TextHealth[3]), true);
							}
						}

						if (PlayerBox)
						{
							ImU32 boxCol = BoxVisibilty
								? (ImU32)PlayerBoxClrCf
								: (ImU32)ImColor(Settings::ESP::Color::Box[0], Settings::ESP::Color::Box[1], Settings::ESP::Color::Box[2], Settings::ESP::Color::Box[3]);
							float bx = Screen.X - (Screen.Z / 4.0f) - 2.0f;
							float by = Screen.Y - 4.0f;
							float bw = (Screen.Z / 2.0f) + 3.0f;
							float bh = Screen.Z + 5.0f;
							if (!Player->bEnsure && Distance < 35.0f && Player->Health > 0.0f)
							{
								draw->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bw, by + bh), (boxCol & 0x00FFFFFF) | 0x12000000, 2.0f);
							}
							DrawCorneredBox(bx, by, bw, bh, boxCol, Settings::ESP::Size::Box);
						}
											



						
						if (PlayerSkeleton)
						{
						FVector HeadPos = Player->GetBonePos("Head", {});
						FVector ChestPos = Player->GetBonePos("neck_01", {});
						FVector PelvisPos = Player->GetBonePos("pelvis", {});
						FVector lSholderPos = Player->GetBonePos("upperarm_l", {});
						FVector rSholderPos = Player->GetBonePos("upperarm_r", {});
						FVector lElbowPos = Player->GetBonePos("lowerarm_l", {});
						FVector rElbowPos = Player->GetBonePos("lowerarm_r", {});
						FVector lWristPos = Player->GetBonePos("hand_l", {});
						FVector rWristPos = Player->GetBonePos("hand_r", {});
						FVector lThighPos = Player->GetBonePos("thigh_l", {});
						FVector rThighPos = Player->GetBonePos("thigh_r", {});
						FVector lKneePos = Player->GetBonePos("calf_l", {});
						FVector rKneePos = Player->GetBonePos("calf_r", {});
						FVector lAnklePos = Player->GetBonePos("foot_l", {});
						FVector rAnklePos = Player->GetBonePos("foot_r", {});
						
							HeadPos = HeadPos;
							HeadPos.Z += 2;
							if (!WorldToScreenBone(ViewMatrix, HeadPos, Head, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, ChestPos, Chest, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, PelvisPos, Pelvis, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, lSholderPos, lSholder, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, rSholderPos, rSholder, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, lElbowPos, lElbow, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, rElbowPos, rElbow, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, lWristPos, lWrist, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, rWristPos, rWrist, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, lThighPos, lThigh, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, rThighPos, rThigh, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, lKneePos, lKnee, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, rKneePos, rKnee, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, lAnklePos, lAnkle, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, rAnklePos, rAnkle, &Distance))
								continue;


								auto DrawBone = [&](const FVector &a, const FVector &b) {
									draw->AddLine(ImVec2(a.X, a.Y), ImVec2(b.X, b.Y), IM_COL32(8, 10, 14, 175), Settings::ESP::Size::Skeleton + 1.4f);
									draw->AddLine(ImVec2(a.X, a.Y), ImVec2(b.X, b.Y), (ImU32)PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								};
								DrawCircle(Head.X, Head.Y, Screen.Z / 12, IM_COL32(8, 10, 14, 175), Settings::ESP::Size::Skeleton + 1.4f);
								DrawCircle(Head.X, Head.Y, Screen.Z / 12, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawBone(Chest, Pelvis);
								DrawBone(Chest, lSholder);
								DrawBone(Chest, rSholder);
								DrawBone(lSholder, lElbow);
								DrawBone(rSholder, rElbow);
								DrawBone(lElbow, lWrist);
								DrawBone(rElbow, rWrist);
								DrawBone(Pelvis, lThigh);
								DrawBone(Pelvis, rThigh);
								DrawBone(lThigh, lKnee);
								DrawBone(rThigh, rKnee);
								DrawBone(lKnee, lAnkle);
								DrawBone(rKnee, rAnkle);
					
						}

                      }
			
					
					if (Actor->IsA(ASTExtraGameStateBase::StaticClass()))
					{
						auto InGame = (ASTExtraGameStateBase *)Actor;
						curGameState = InGame;
						if (GameInformation && localController && localPlayer)
						{
							int TimeRemind;
							alivePlayerNum = InGame->AlivePlayerNum;
							TimeRemind = InGame->ElapsedTime;
							aliveTeamNum = InGame->AliveTeamNum;
							OnlinePlayer = InGame->PlayerNum;
							playerPerTeam = InGame->PlayerNumPerTeam;

							if (alivePlayerNum <= 4 && aliveTeamNum == 1)
							{
								isMatchFinish = oxorany("Connected to lobby, please exit.");
							}
							else
							{
								isMatchFinish = oxorany(" In match (") + std::to_string(TimeRemind) + oxorany(" seconds)");
							}
						}
					}
					


		if (ItemsESP || RedzoneESP || CrateBoxESP || CrateItemsESP || WeaponLine)
					{
						classname = GetItemType(Actor->GetName());
						bool isWrapperList = Actor->IsA(APickUpListWrapperActor::StaticClass());
						if (classname == "Unknown" && isWrapperList && (CrateBoxESP || CrateItemsESP))
						{
							classname = (Actor->GetName().find("AirDrop") != std::string::npos) ? "Airdrop" : "Death Box";
						}
						if (classname.find("Unknown") == std::string::npos)
						{
							int nearestdis = 9999;
							FVector PosV = Actor->K2_GetActorLocation();
							float Distance = Actor->GetDistanceTo(localPlayer) / 100.f;
							if (!Actor->RootComponent)
								continue;

							if (RedzoneESP && (classname == oxorany("-") || classname == oxorany("Bomb")))
							{
								if (Distance <= 600.0f && WorldToScreen(PosV, Screen, &distanceX, ViewMatrix))
								{
									const char *rzLbl = (classname == oxorany("Bomb")) ? "Red Zone" : "Air Bomb";
									DrawEspPillTag(draw, Screen.X, Screen.Y, ICON_FA_BOMB, rzLbl, (int)Distance, IM_COL32(255, 52, 74, 255), 14.0f, true);
									if (Distance <= 120.0f)
										Draw3DGroundRing(draw, PosV, 450.0f, IM_COL32(255, 52, 74, 175), 1.5f, ViewMatrix);
								}
								continue;
							}

							if (Distance > 80)
								continue;

							if (!WorldToScreen(PosV, Screen, &distanceX, ViewMatrix))
								continue;

							Text = classname + " " + "(" + to_string((int)Distance) + "m)";
							int distM = (int)Distance;
							if (classname == oxorany("Airdrop"))
							{
								ImU32 col = ImColor(Settings::ESP::ItemColor::Airdrop[0], Settings::ESP::ItemColor::Airdrop[1], Settings::ESP::ItemColor::Airdrop[2], Settings::ESP::ItemColor::Airdrop[3]);
								DrawEspPillTag(draw, Screen.X, Screen.Y, ICON_FA_PARACHUTE_BOX, classname, distM, col, Settings::ESP::ItemSize::CrateBox, true);
								if (CrateItemsESP && isWrapperList && Distance <= 75.0f)
									DrawDeadboxLootCard(draw, Screen.X, Screen.Y + 18.0f, localPlayer, (APickUpListWrapperActor *)Actor);
							}
							else if ((CrateBoxESP || CrateItemsESP) && classname == oxorany("Death Box"))
							{
								if (CrateBoxESP)
								{
									ImU32 col = ImColor(Settings::ESP::ItemColor::CrateBox[0], Settings::ESP::ItemColor::CrateBox[1], Settings::ESP::ItemColor::CrateBox[2], Settings::ESP::ItemColor::CrateBox[3]);
									DrawEspPillTag(draw, Screen.X, Screen.Y, ICON_FA_BOX, classname, distM, col, Settings::ESP::ItemSize::CrateBox, true);
								}
								if (CrateItemsESP && isWrapperList && Distance <= 75.0f)
									DrawDeadboxLootCard(draw, Screen.X, Screen.Y + (CrateBoxESP ? 18.0f : 4.0f), localPlayer, (APickUpListWrapperActor *)Actor);
							}
							else if (ItemsESP)
							{
								static const struct {
									bool *enabled;
									const char *name;
									float *size;
									float *color;
									const char *icon;
								} kItemRules[] = {
									{&Settings::ESP::Item::AKM, "AKM", &Settings::ESP::ItemSize::AKM, Settings::ESP::ItemColor::AKM, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::M762, "M762", &Settings::ESP::ItemSize::M762, Settings::ESP::ItemColor::M762, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::Mk47Mutant, "Mk47 Mutant", &Settings::ESP::ItemSize::Mk47Mutant, Settings::ESP::ItemColor::Mk47Mutant, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::DP28, "DP28", &Settings::ESP::ItemSize::DP28, Settings::ESP::ItemColor::DP28, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::Scarl, "SCAR-L", &Settings::ESP::ItemSize::Scarl, Settings::ESP::ItemColor::Scarl, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::M416, "M416", &Settings::ESP::ItemSize::M416, Settings::ESP::ItemColor::M416, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::M16A4, "M16A4", &Settings::ESP::ItemSize::M16A4, Settings::ESP::ItemColor::M16A4, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::G36C, "G36C", &Settings::ESP::ItemSize::G36C, Settings::ESP::ItemColor::G36C, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::QBZ, "QBZ", &Settings::ESP::ItemSize::QBZ, Settings::ESP::ItemColor::QBZ, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::QBU, "QBU", &Settings::ESP::ItemSize::QBU, Settings::ESP::ItemColor::QBU, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::SLR, "SLR", &Settings::ESP::ItemSize::SLR, Settings::ESP::ItemColor::SLR, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::Mini14, "Mini-14", &Settings::ESP::ItemSize::Mini14, Settings::ESP::ItemColor::Mini14, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::M24, "M24", &Settings::ESP::ItemSize::M24, Settings::ESP::ItemColor::M24, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::Kar98k, "Kar98k", &Settings::ESP::ItemSize::Kar98k, Settings::ESP::ItemColor::Kar98k, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::PP19Bizon, "PP19", &Settings::ESP::ItemSize::PP19Bizon, Settings::ESP::ItemColor::PP19Bizon, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::ThompsonSMG, "Tommy Gun", &Settings::ESP::ItemSize::ThompsonSMG, Settings::ESP::ItemColor::ThompsonSMG, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::MP5K, "MP5K", &Settings::ESP::ItemSize::MP5K, Settings::ESP::ItemColor::MP5K, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::UMP45, "UMP9", &Settings::ESP::ItemSize::UMP45, Settings::ESP::ItemColor::UMP45, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::Uzi, "Uzi", &Settings::ESP::ItemSize::Uzi, Settings::ESP::ItemColor::Uzi, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::Pan, "Pan", &Settings::ESP::ItemSize::Pan, Settings::ESP::ItemColor::Pan, ICON_FA_SHIELD_ALT},
									{&Settings::ESP::Item::FlareGun, "Flare Gun", &Settings::ESP::ItemSize::FlareGun, Settings::ESP::ItemColor::FlareGun, ICON_FA_CROSSHAIRS},
									{&Settings::ESP::Item::FlareGun, "Portal", &Settings::ESP::ItemSize::FlareGun, Settings::ESP::ItemColor::FlareGun, ICON_FA_BOLT},
									{&Settings::ESP::Item::FlareGun, "Dance Grenade", &Settings::ESP::ItemSize::FlareGun, Settings::ESP::ItemColor::FlareGun, ICON_FA_BOMB},
									{&Settings::ESP::Item::FlareAmmo, "Flare", &Settings::ESP::ItemSize::FlareAmmo, Settings::ESP::ItemColor::FlareAmmo, ICON_FA_BOLT},
									{&Settings::ESP::Item::Ammo772, "7.62mm", &Settings::ESP::ItemSize::Ammo772, Settings::ESP::ItemColor::Ammo772, ICON_FA_BOLT},
									{&Settings::ESP::Item::Ammo556, "5.56mm", &Settings::ESP::ItemSize::Ammo556, Settings::ESP::ItemColor::Ammo556, ICON_FA_BOLT},
									{&Settings::ESP::Item::Ammo9mm, "9mm", &Settings::ESP::ItemSize::Ammo9mm, Settings::ESP::ItemColor::Ammo9mm, ICON_FA_BOLT},
									{&Settings::ESP::Item::Ammo45acp, "45ACP", &Settings::ESP::ItemSize::Ammo45acp, Settings::ESP::ItemColor::Ammo45acp, ICON_FA_BOLT},
									{&Settings::ESP::Item::Holo, "Holo", &Settings::ESP::ItemSize::Holo, Settings::ESP::ItemColor::Holo, ICON_FA_BINOCULARS},
									{&Settings::ESP::Item::RedDot, "Red dot", &Settings::ESP::ItemSize::RedDot, Settings::ESP::ItemColor::RedDot, ICON_FA_BINOCULARS},
									{&Settings::ESP::Item::Scope2x, "2x scope", &Settings::ESP::ItemSize::Scope2x, Settings::ESP::ItemColor::Scope2x, ICON_FA_BINOCULARS},
									{&Settings::ESP::Item::Scope3x, "3x scope", &Settings::ESP::ItemSize::Scope3x, Settings::ESP::ItemColor::Scope3x, ICON_FA_BINOCULARS},
									{&Settings::ESP::Item::Scope4x, "4x scope", &Settings::ESP::ItemSize::Scope4x, Settings::ESP::ItemColor::Scope4x, ICON_FA_BINOCULARS},
									{&Settings::ESP::Item::Scope6x, "6x scope", &Settings::ESP::ItemSize::Scope6x, Settings::ESP::ItemColor::Scope6x, ICON_FA_BINOCULARS},
									{&Settings::ESP::Item::Scope8x, "8x scope", &Settings::ESP::ItemSize::Scope8x, Settings::ESP::ItemColor::Scope8x, ICON_FA_BINOCULARS},
									{&Settings::ESP::Item::CantedSight, "Canted Sight", &Settings::ESP::ItemSize::CantedSight, Settings::ESP::ItemColor::CantedSight, ICON_FA_BINOCULARS},
									{&Settings::ESP::Item::QuickDrawMagSMGPistol, "Quickdraw Mag (SMG, Pistols)", &Settings::ESP::ItemSize::QuickDrawMagSMGPistol, Settings::ESP::ItemColor::QuickDrawMagSMGPistol, ICON_FA_BOX},
									{&Settings::ESP::Item::ExtendedMagSMGPistol, "Extended Mag (SMG, Pistols)", &Settings::ESP::ItemSize::ExtendedMagSMGPistol, Settings::ESP::ItemColor::ExtendedMagSMGPistol, ICON_FA_BOX},
									{&Settings::ESP::Item::ExtendedQuickDrawMagSMGPistol, "Extended Quickdraw Mag (SMG, Pistols)", &Settings::ESP::ItemSize::ExtendedQuickDrawMagSMGPistol, Settings::ESP::ItemColor::ExtendedQuickDrawMagSMGPistol, ICON_FA_BOX},
									{&Settings::ESP::Item::ExtendedQuickDrawMagAR, "Extended Quickdraw Mag (AR)", &Settings::ESP::ItemSize::ExtendedQuickDrawMagAR, Settings::ESP::ItemColor::ExtendedQuickDrawMagAR, ICON_FA_BOX},
									{&Settings::ESP::Item::CompensatorAR, "Compensator (AR)", &Settings::ESP::ItemSize::CompensatorAR, Settings::ESP::ItemColor::CompensatorAR, ICON_FA_BOX},
									{&Settings::ESP::Item::CompensatorSMG, "Compensator (SMG)", &Settings::ESP::ItemSize::CompensatorSMG, Settings::ESP::ItemColor::CompensatorSMG, ICON_FA_BOX},
									{&Settings::ESP::Item::FlashHiderSMG, "Flash Hider (SMG)", &Settings::ESP::ItemSize::FlashHiderSMG, Settings::ESP::ItemColor::FlashHiderSMG, ICON_FA_BOX},
									{&Settings::ESP::Item::FlashHiderSnipers, "Flash hider (Snipers)", &Settings::ESP::ItemSize::FlashHiderSnipers, Settings::ESP::ItemColor::FlashHiderSnipers, ICON_FA_BOX},
									{&Settings::ESP::Item::SuppressorSnipers, "Suppressor (Snipers)", &Settings::ESP::ItemSize::SuppressorSnipers, Settings::ESP::ItemColor::SuppressorSnipers, ICON_FA_BOX},
									{&Settings::ESP::Item::VerticalForegrip, "Vertical foregrip", &Settings::ESP::ItemSize::VerticalForegrip, Settings::ESP::ItemColor::VerticalForegrip, ICON_FA_BOX},
									{&Settings::ESP::Item::HalfGrip, "Half grip", &Settings::ESP::ItemSize::HalfGrip, Settings::ESP::ItemColor::HalfGrip, ICON_FA_BOX},
									{&Settings::ESP::Item::LightGrip, "Light grip", &Settings::ESP::ItemSize::LightGrip, Settings::ESP::ItemColor::LightGrip, ICON_FA_BOX},
									{&Settings::ESP::Item::ThumbGrip, "Thumb grip", &Settings::ESP::ItemSize::ThumbGrip, Settings::ESP::ItemColor::ThumbGrip, ICON_FA_BOX},
									{&Settings::ESP::Item::TackStockM416Vector, "Tack stock for M416, Vector", &Settings::ESP::ItemSize::TackStockM416Vector, Settings::ESP::ItemColor::TackStockM416Vector, ICON_FA_BOX},
									{&Settings::ESP::Item::CheekPadSnipers, "Cheek pad (Snipers)", &Settings::ESP::ItemSize::CheekPadSnipers, Settings::ESP::ItemColor::CheekPadSnipers, ICON_FA_BOX},
									{&Settings::ESP::Item::BulletLoops, "Bullet loops (Kar98, Win94)", &Settings::ESP::ItemSize::BulletLoops, Settings::ESP::ItemColor::BulletLoops, ICON_FA_BOX},
									{&Settings::ESP::Item::Gascan, "Gas can", &Settings::ESP::ItemSize::Gascan, Settings::ESP::ItemColor::Gascan, ICON_FA_GAS_PUMP},
									{&Settings::ESP::Item::BackPack1, "Bag 1", &Settings::ESP::ItemSize::BackPack1, Settings::ESP::ItemColor::BackPack1, ICON_FA_SHIELD_ALT},
									{&Settings::ESP::Item::BackPack2, "Bag 2", &Settings::ESP::ItemSize::BackPack2, Settings::ESP::ItemColor::BackPack2, ICON_FA_SHIELD_ALT},
									{&Settings::ESP::Item::BackPack3, "Bag 3", &Settings::ESP::ItemSize::BackPack3, Settings::ESP::ItemColor::BackPack3, ICON_FA_SHIELD_ALT},
									{&Settings::ESP::Item::Armor1, "Armor 1", &Settings::ESP::ItemSize::Armor1, Settings::ESP::ItemColor::Armor1, ICON_FA_SHIELD_ALT},
									{&Settings::ESP::Item::Armor2, "Armor 2", &Settings::ESP::ItemSize::Armor2, Settings::ESP::ItemColor::Armor2, ICON_FA_SHIELD_ALT},
									{&Settings::ESP::Item::Armor3, "Armor 3", &Settings::ESP::ItemSize::Armor3, Settings::ESP::ItemColor::Armor3, ICON_FA_SHIELD_ALT},
									{&Settings::ESP::Item::Helmet1, "Helmet 1", &Settings::ESP::ItemSize::Helmet1, Settings::ESP::ItemColor::Helmet1, ICON_FA_SHIELD_ALT},
									{&Settings::ESP::Item::Helmet2, "Helmet 2", &Settings::ESP::ItemSize::Helmet2, Settings::ESP::ItemColor::Helmet2, ICON_FA_SHIELD_ALT},
									{&Settings::ESP::Item::Helmet3, "Helmet 3", &Settings::ESP::ItemSize::Helmet3, Settings::ESP::ItemColor::Helmet3, ICON_FA_SHIELD_ALT},
									{&Settings::ESP::Item::Grenade, "Frag", &Settings::ESP::ItemSize::Grenade, Settings::ESP::ItemColor::Grenade, ICON_FA_BOMB},
									{&Settings::ESP::Item::Smoke, "Smoke", &Settings::ESP::ItemSize::Smoke, Settings::ESP::ItemColor::Smoke, ICON_FA_BOMB},
									{&Settings::ESP::Item::Molotov, "Molotov", &Settings::ESP::ItemSize::Molotov, Settings::ESP::ItemColor::Molotov, ICON_FA_BOMB},
									{&Settings::ESP::Item::Medkit, "Med Kit", &Settings::ESP::ItemSize::Medkit, Settings::ESP::ItemColor::Medkit, ICON_FA_MEDKIT},
									{&Settings::ESP::Item::FirstAidKid, "First Aid Kit", &Settings::ESP::ItemSize::FirstAidKid, Settings::ESP::ItemColor::FirstAidKid, ICON_FA_MEDKIT},
									{&Settings::ESP::Item::PainKiller, "Painkiller", &Settings::ESP::ItemSize::PainKiller, Settings::ESP::ItemColor::PainKiller, ICON_FA_MEDKIT},
									{&Settings::ESP::Item::EnergyDrink, "Energy Drink", &Settings::ESP::ItemSize::EnergyDrink, Settings::ESP::ItemColor::EnergyDrink, ICON_FA_MEDKIT},
									{&Settings::ESP::Item::Adrenaline, "Adrenaline Syringe", &Settings::ESP::ItemSize::Adrenaline, Settings::ESP::ItemColor::Adrenaline, ICON_FA_MEDKIT}
								};

								for (const auto &rule : kItemRules)
								{
									if (*(rule.enabled) && classname == rule.name)
									{
										ImU32 col = ImColor(rule.color[0], rule.color[1], rule.color[2], rule.color[3]);
										DrawEspPillTag(draw, Screen.X, Screen.Y, rule.icon, classname, distM, col, *(rule.size), false);
										break;
									}
								}
							}
						
						// NearestARAddress = TmpNearestARAddress;
						if (WeaponLine)
						{
						       if (Distance <= 100.0f)
       {
       float bottomY = (float)screenHeight;
       if (classname == oxorany("AKM"))
       {
        DrawLine(screenWidth * 0.5f, bottomY, Screen.X, Screen.Y, IM_COL32(255, 0, 0, 255), 2.f);
       }
       if (classname == oxorany("M416"))
       {
        DrawLine(screenWidth * 0.5f, bottomY, Screen.X, Screen.Y, IM_COL32(255, 0, 0, 255), 2.f);
       }

       if (classname == oxorany("SCAR-L"))
       {
        DrawLine(screenWidth * 0.5f, bottomY, Screen.X, Screen.Y, IM_COL32(255, 0, 0, 255), 2.f);
       }

       if (classname == oxorany("M762"))
       {       
        DrawLine(screenWidth * 0.5f, bottomY, Screen.X, Screen.Y, IM_COL32(255, 0, 0, 255), 2.f);
       }
      }
					}
					}
					}
					
				if (SafezoneESP)
				{
					std::string actorNm = Actor->GetName();
					if (actorNm.find("BP_radiation") != std::string::npos && Actor->RootComponent)
					{
						FVector radLoc = Actor->K2_GetActorLocation();
						float radDist = Actor->GetDistanceTo(localPlayer) / 100.f;
						FVector radSc{};
						if (WorldToScreen(radLoc, radSc, &distanceX, ViewMatrix))
						{
							DrawEspPillTag(draw, radSc.X, radSc.Y, ICON_FA_SHIELD_ALT, "Radiation Zone", (int)radDist, IM_COL32(25, 225, 135, 255), 14.0f, true);
						}
					}
				}


					if (VehicleESP)
					{
						std::string vehLabel;
						const char *vehIcon = ICON_FA_CAR;
						bool isVeh = Actor->IsA(ASTExtraVehicleBase::StaticClass());
						if (isVeh)
						{
							auto *veh = (ASTExtraVehicleBase *)Actor;
							if (localPlayer->CurrentVehicle == veh)
								continue;
							switch (veh->VehicleShapeType)
							{
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_Motorbike:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_Motorbike_SideCart:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_ATGMotorCycle:
									vehLabel = "Motorcycle";
									vehIcon = ICON_FA_MOTORCYCLE;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_Scooter:
									vehLabel = "Scooter";
									vehIcon = ICON_FA_MOTORCYCLE;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_SnowBike:
									vehLabel = "Snowbike";
									vehIcon = ICON_FA_MOTORCYCLE;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_SnowMobile:
									vehLabel = "Snowmobile";
									vehIcon = ICON_FA_MOTORCYCLE;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_Buggy:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_HeavyBuggy:
									vehLabel = "Buggy";
									vehIcon = ICON_FA_CAR;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_ATV:
									vehLabel = "ATV";
									vehIcon = ICON_FA_CAR;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_Dacia:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_HeavyDacia:
									vehLabel = "Dacia";
									vehIcon = ICON_FA_CAR;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_UAZ:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_UAZ01:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_UAZ02:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_UAZ03:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_UAZ_PS:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_HeavyUAZ:
									vehLabel = "UAZ";
									vehIcon = ICON_FA_CAR;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_Mirado:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_Mirado01:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_GoldMirado:
									vehLabel = "Mirado";
									vehIcon = ICON_FA_CAR;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_PickUp:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_PickUp01:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_HeavyPickup:
									vehLabel = "PickUp";
									vehIcon = ICON_FA_CAR;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_MiniBus:
									vehLabel = "Minibus";
									vehIcon = ICON_FA_CAR;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_Rony:
									vehLabel = "Rony";
									vehIcon = ICON_FA_CAR;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_TukTukTuk:
									vehLabel = "Tuk";
									vehIcon = ICON_FA_CAR;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_Amphibious:
									vehLabel = "BRDM";
									vehIcon = ICON_FA_CAR;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_LadaNiva:
									vehLabel = "Lada Niva";
									vehIcon = ICON_FA_CAR;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_BigFoot:
									vehLabel = "Bigfoot";
									vehIcon = ICON_FA_CAR;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_Lamborghini:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_Lamborghini01:
									vehLabel = "Coupe";
									vehIcon = ICON_FA_CAR;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_PG117:
									vehLabel = "PG117";
									vehIcon = ICON_FA_SHIP;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_Aquarail:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_Surfboard:
									vehLabel = "Aquarail";
									vehIcon = ICON_FA_SHIP;
									break;
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_UH60:
								case ESTExtraVehicleShapeType::ESTExtraVehicleShapeType__VST_HeavyUH60:
									vehLabel = "UH60";
									vehIcon = ICON_FA_PLANE;
									break;
								default:
									vehLabel = GetVehicleType(Actor->GetName());
									if (vehLabel == oxorany("Unknown") && Actor->GetName().find("Plane") == std::string::npos)
										vehLabel = "Vehicle";
									if (vehLabel == oxorany("Bike") || vehLabel == oxorany("Scooter") || vehLabel == oxorany("Snowbike") || vehLabel == oxorany("Snowmobile") || vehLabel == oxorany("Motorcycle"))
										vehIcon = ICON_FA_MOTORCYCLE;
									else if (vehLabel == oxorany("Boat") || vehLabel == oxorany("Aquarail") || vehLabel == oxorany("PG117"))
										vehIcon = ICON_FA_SHIP;
									else if (vehLabel == oxorany("Plane"))
										vehIcon = ICON_FA_PLANE;
									break;
							}
						}
						else
						{
							vehLabel = GetVehicleType(Actor->GetName());
							if (vehLabel == oxorany("Plane"))
								vehIcon = ICON_FA_PLANE;
							else if (vehLabel == oxorany("Bike") || vehLabel == oxorany("Scooter") || vehLabel == oxorany("Snowbike") || vehLabel == oxorany("Snowmobile") || vehLabel == oxorany("Motorcycle"))
								vehIcon = ICON_FA_MOTORCYCLE;
							else if (vehLabel == oxorany("Boat") || vehLabel == oxorany("Aquarail") || vehLabel == oxorany("PG117"))
								vehIcon = ICON_FA_SHIP;
						}

						if (!vehLabel.empty() && vehLabel.find("Unknown") == std::string::npos && Actor->RootComponent)
						{
							FVector PosV = Actor->K2_GetActorLocation();
							float Distance = Actor->GetDistanceTo(localPlayer) / 100.f;
							if ((vehLabel == oxorany("Plane") || vehLabel == oxorany("UH60") || (Distance > 3.0f && Distance < 400.0f)) &&
							    WorldToScreen(PosV, Screen, &distanceX, ViewMatrix))
							{
								ImU32 vehCol = ImColor(Settings::ESP::Color::Vehicle[0], Settings::ESP::Color::Vehicle[1], Settings::ESP::Color::Vehicle[2], Settings::ESP::Color::Vehicle[3]);
								DrawEspPillTag(draw, Screen.X, Screen.Y, vehIcon, vehLabel, (int)Distance, vehCol, Settings::ESP::Size::Vehicle, true);
							}
						}
					}

					if (GrenadeWarningESP)
					{
						bool isGrenadeActor = Actor->IsA(ASTExtraGrenadeBase::StaticClass());
						classname = GetGrenadeType(Actor->GetName());
						if (isGrenadeActor && classname == "Unknown")
							classname = "Frag";
						if (classname.find("Unknown") == std::string::npos)
						{
							if (!Actor->RootComponent || Actor->bHidden)
								continue;
							if (isGrenadeActor && ((ASTExtraGrenadeBase *)Actor)->IsServerAlreadyExplodedCpp)
								continue;
							FVector PosV = Actor->K2_GetActorLocation();
							float Distance = Actor->GetDistanceTo(localPlayer) / 100.f;
							if (Distance > 100.0f)
								continue;

							// Zero-alloc fuse timer tracking
							struct GrTrack { uintptr_t ptr; float startT; float lastSeenT; };
							static GrTrack s_grTrack[32] = {};
							uintptr_t grKey = (uintptr_t)Actor;
							float nowGrT = espTime;
							int slotIdx = -1, freeIdx = -1, oldestIdx = 0;
							for (int g = 0; g < 32; ++g)
							{
								if (s_grTrack[g].ptr == grKey && (nowGrT - s_grTrack[g].lastSeenT) < 1.5f)
								{
									slotIdx = g;
									break;
								}
								if (freeIdx < 0 && (s_grTrack[g].ptr == 0 || (nowGrT - s_grTrack[g].lastSeenT) > 2.0f))
									freeIdx = g;
								if (s_grTrack[g].lastSeenT < s_grTrack[oldestIdx].lastSeenT)
									oldestIdx = g;
							}
							if (slotIdx < 0)
							{
								slotIdx = (freeIdx >= 0) ? freeIdx : oldestIdx;
								s_grTrack[slotIdx] = {grKey, nowGrT, nowGrT};
							}
							else
							{
								s_grTrack[slotIdx].lastSeenT = nowGrT;
							}

							float totalFuse = (classname == "Frag") ? 5.5f : 7.0f;
							float elapsed = std::max(0.0f, nowGrT - s_grTrack[slotIdx].startT);
							float remSec = std::max(0.0f, totalFuse - elapsed);
							float fuseFrac = std::max(0.0f, std::min(1.0f, remSec / totalFuse));

							// 3D Ground Blast Radius Circle (Matte Tactical, non-blinking)
							if (Distance <= 45.0f)
							{
								if (classname == oxorany("Frag"))
								{
									Draw3DGroundRing(draw, PosV, 480.0f, IM_COL32(235, 58, 78, 175), 1.6f, ViewMatrix);
									Draw3DGroundRing(draw, PosV, 820.0f, IM_COL32(240, 175, 55, 105), 1.1f, ViewMatrix);
								}
								else if (classname == oxorany("Burn"))
								{
									Draw3DGroundRing(draw, PosV, 420.0f, IM_COL32(245, 145, 45, 165), 1.5f, ViewMatrix);
								}
							}

							// Close-range danger pill tracking (drawn once for closest threat)
							if (Distance <= 10.0f && (classname == oxorany("Frag") || classname == oxorany("Burn")))
							{
								if (Distance < bestGrWarnDist)
								{
									bestGrWarnDist = Distance;
									bestGrWarnLabel = (classname == "Frag") ? "DANGER: FRAG NEARBY" : "DANGER: MOLOTOV NEARBY";
								}
							}

							if (!WorldToScreen(PosV, Screen, &distanceX, ViewMatrix))
								continue;

							int grDist = (int)Distance;
							char timeBuf[16];
							snprintf(timeBuf, sizeof(timeBuf), "%.1fs", remSec);
							ImU32 grCol = IM_COL32(235, 58, 78, 255);
							const char *grIcon = ICON_FA_BOMB;
							std::string grTitle = "Frag | ";
							float grSz = Settings::ESP::ItemSize::Grenade;

							if (classname == oxorany("Frag"))
							{
								grCol = ImColor(Settings::ESP::ItemColor::Grenade[0], Settings::ESP::ItemColor::Grenade[1], Settings::ESP::ItemColor::Grenade[2], Settings::ESP::ItemColor::Grenade[3]);
								grIcon = ICON_FA_BOMB;
								grTitle = std::string("Frag | ") + timeBuf;
								grSz = Settings::ESP::ItemSize::Grenade;
							}
							else if (classname == oxorany("Burn"))
							{
								grCol = ImColor(Settings::ESP::ItemColor::Molotov[0], Settings::ESP::ItemColor::Molotov[1], Settings::ESP::ItemColor::Molotov[2], Settings::ESP::ItemColor::Molotov[3]);
								grIcon = ICON_FA_FIRE;
								grTitle = std::string("Molotov | ") + timeBuf;
								grSz = Settings::ESP::ItemSize::Molotov;
							}
							else if (classname == oxorany("Smoke"))
							{
								grCol = ImColor(Settings::ESP::ItemColor::Smoke[0], Settings::ESP::ItemColor::Smoke[1], Settings::ESP::ItemColor::Smoke[2], Settings::ESP::ItemColor::Smoke[3]);
								grIcon = ICON_FA_CLOUD;
								grTitle = "Smoke";
								grSz = Settings::ESP::ItemSize::Smoke;
							}
							else
							{
								grCol = IM_COL32(220, 225, 235, 255);
								grIcon = ICON_FA_BOLT;
								grTitle = "Stun";
							}

							DrawEspPillTag(draw, Screen.X, Screen.Y, grIcon, grTitle, grDist, grCol, grSz, false);

							// Radial Countdown Fuse Arc for lethal throwables
							if (classname == oxorany("Frag") || classname == oxorany("Burn"))
							{
								ImVec2 ringCenter(Screen.X, Screen.Y + 18.0f);
								float rRad = 8.0f;
								draw->AddCircleFilled(ringCenter, rRad + 1.5f, IM_COL32(10, 13, 19, 215), 16);
								draw->AddCircle(ringCenter, rRad, IM_COL32(42, 54, 76, 200), 16, 2.0f);
								if (fuseFrac > 0.02f)
								{
									draw->PathClear();
									draw->PathArcTo(ringCenter, rRad, -1.570796f, -1.570796f + 6.283185f * fuseFrac, 20);
									draw->PathStroke(grCol, 0, 2.4f);
								}
							}
						}
					}
					
				} // Actor Finish

			if (!isObjectInvalid(curGameState) && Tools::IsPtrValid(localPlayer->RootComponent))
			{
				FVector myLoc = localPlayer->K2_GetActorLocation();
				if (SafezoneESP)
				{
					FVector whiteCircle = curGameState->WhiteCircle;
					if (whiteCircle.Z > 100.0f)
					{
						float dx = whiteCircle.X - myLoc.X;
						float dy = whiteCircle.Y - myLoc.Y;
						float centerDistM = sqrtf(dx * dx + dy * dy) / 100.0f;
						float radM = whiteCircle.Z / 100.0f;
						float edgeDistM = centerDistM - radM;
						FVector safePos(whiteCircle.X, whiteCircle.Y, myLoc.Z);
						FVector safeSc{};
						int tmpD = 0;
						if (WorldToScreen(safePos, safeSc, &tmpD, ViewMatrix))
						{
							DrawEspPillTag(draw, safeSc.X, safeSc.Y, ICON_FA_SHIELD_ALT,
							               "Safe Zone", (int)centerDistM, IM_COL32(25, 225, 135, 255), 14.0f, true);
						}
						if (edgeDistM > 0.0f)
						{
							DrawEspPillTag(draw, glWidth * 0.5f, glHeight * 0.13f, ICON_FA_SHIELD_ALT,
							               "OUTSIDE SAFE ZONE", (int)edgeDistM, IM_COL32(25, 225, 135, 255), 14.5f, false);
						}
					}
				}
				if (RedzoneESP)
				{
					FVector airArea = curGameState->AirAttackArea;
					if (airArea.Z > 100.0f)
					{
						float dx = airArea.X - myLoc.X;
						float dy = airArea.Y - myLoc.Y;
						float distCm = sqrtf(dx * dx + dy * dy);
						float distM = distCm / 100.0f;
						FVector rzPos(airArea.X, airArea.Y, myLoc.Z);
						FVector rzSc{};
						int tmpD = 0;
						if (WorldToScreen(rzPos, rzSc, &tmpD, ViewMatrix))
						{
							DrawEspPillTag(draw, rzSc.X, rzSc.Y, ICON_FA_EXCLAMATION_TRIANGLE,
							               "Red Zone", (int)distM, IM_COL32(255, 52, 74, 255), 14.5f, true);
						}
						if (distCm <= airArea.Z)
						{
							DrawEspPillTag(draw, glWidth * 0.5f, glHeight * 0.32f, ICON_FA_EXCLAMATION_TRIANGLE,
							               "INSIDE RED ZONE", (int)distM, IM_COL32(255, 52, 74, 255), 15.0f, false);
						}
					}
				}
			}

			int specN = PlayerSpectator ? GhopOverlay::g_SpectatorCount.load(std::memory_order_relaxed) : 0;
			if (specN > 0)
			{
				char specLbl[40];
				snprintf(specLbl, sizeof(specLbl), "WATCHED BY %d", specN);
				DrawEspPillTag(draw, glWidth * 0.5f, glHeight * 0.085f, ICON_FA_EYE,
				               specLbl, -1, IM_COL32(255, 168, 38, 255), 15.0f, false);
			}
			if (bestAimWarnDist < FLT_MAX)
			{
				DrawEspPillTag(draw, glWidth * 0.5f, glHeight * 0.19f, ICON_FA_EXCLAMATION_TRIANGLE,
				               "ENEMY AIMING AT YOU", (int)bestAimWarnDist, IM_COL32(235, 58, 78, 255), 16.0f, false);
			}
			if (bestGrWarnDist < FLT_MAX)
			{
				DrawEspPillTag(draw, glWidth * 0.5f, glHeight * 0.26f, ICON_FA_EXCLAMATION_TRIANGLE,
				               bestGrWarnLabel, (int)bestGrWarnDist, IM_COL32(235, 58, 78, 255), 15.0f, false);
			}

			if (MethodAimLine)
			{
				ASTExtraPlayerCharacter *Target = GetBestLineTarget();
				if (!isObjectInvalid(Target) && !Target->IsInvincible && Tools::IsPtrValid(Target->RootComponent))
				{
					FVector aimBonePos = Target->GetBonePos("Head", {});
					if (!IsValidVector(aimBonePos) || (aimBonePos.X == 0.f && aimBonePos.Y == 0.f && aimBonePos.Z == 0.f))
						aimBonePos = Target->K2_GetActorLocation() + FVector{0.f, 0.f, 60.f};
					aimBonePos.Z += (float)MethodAimPostitionZ;
					ImVec2 aimBonePosSC;
					if (W2S(aimBonePos, (FVector2D *)&aimBonePosSC))
					{
						ImVec2 startAim(glWidth * 0.5f, FromCenterAimLine ? (glHeight * 0.5f) : (float)glHeight);
						ImU32 aimCol = ImColor(Settings::ESP::Color::Aimline[0], Settings::ESP::Color::Aimline[1], Settings::ESP::Color::Aimline[2], Settings::ESP::Color::Aimline[3]);
						ImU32 aimRgb = aimCol & 0x00FFFFFF;
						ImVec2 midAim(startAim.x + (aimBonePosSC.x - startAim.x) * 0.45f, startAim.y + (aimBonePosSC.y - startAim.y) * 0.45f);
						draw->AddLine(startAim, midAim, aimRgb | 0x45000000, std::max(0.8f, Settings::ESP::Size::Aimline * 0.7f));
						draw->AddLine(midAim, aimBonePosSC, aimCol, Settings::ESP::Size::Aimline);
						draw->AddCircle(aimBonePosSC, 5.5f, IM_COL32(8, 10, 14, 190), 16, 2.0f);
						draw->AddCircle(aimBonePosSC, 5.5f, aimCol, 16, 1.3f);
					}
				}
			}



			g_IslandEnemies = totalEnemies;
			g_IslandBots = totalBots;
			if (outFrame)
			{
				outFrame->island.enemies = totalEnemies;
				outFrame->island.bots = totalBots;
				auto GWorldSnap = GetWorld();
				UNetDriver *NetDriverSnap = GWorldSnap ? GWorldSnap->NetDriver : nullptr;
				outFrame->gameInfo.inMatch = (GWorldSnap && NetDriverSnap);
				outFrame->gameInfo.alivePlayerNum = alivePlayerNum;
				outFrame->gameInfo.aliveTeamNum = aliveTeamNum;
				outFrame->gameInfo.onlinePlayer = OnlinePlayer;
				outFrame->gameInfo.playerPerTeam = playerPerTeam;
				outFrame->gameInfo.matchStatus = isMatchFinish;
			}

				if (BulletTrajectory && draw && Tools::IsPtrValid(localPlayer->WeaponManagerComponent) &&
				    Tools::IsPtrValid(localController->PlayerCameraManager))
				{
					static float s_trajSuppressUntil = 0.0f;
					static float s_tracerUntil = 0.0f;
					static FVector s_tracerStart{}, s_tracerEnd{};
					static bool s_wasFiringLast = false;

					const auto &pov = localController->PlayerCameraManager->CameraCache.POV;
					float pRad = DEG2RAD(pov.Rotation.Pitch);
					float yRad = DEG2RAD(pov.Rotation.Yaw);
					FVector fwd(cosf(pRad) * cosf(yRad), cosf(pRad) * sinf(yRad), sinf(pRad));

					auto *curWep = (ASTExtraShootWeapon *)localPlayer->WeaponManagerComponent->CurrentWeaponReplicated;
					float bulletSpd = !isObjectInvalid(curWep) ? curWep->GetBulletFireSpeedFromEntity() : 0.0f;

					if (localPlayer->bIsWeaponFiring && bulletSpd > 1000.0f)
					{
						if (!s_wasFiringLast)
						{
							s_tracerStart = FVector(
								pov.Location.X + fwd.X * 140.0f,
								pov.Location.Y + fwd.Y * 140.0f,
								pov.Location.Z + fwd.Z * 140.0f - 12.0f);
							s_tracerEnd = FVector(
								s_tracerStart.X + fwd.X * 12000.0f,
								s_tracerStart.Y + fwd.Y * 12000.0f,
								s_tracerStart.Z + fwd.Z * 12000.0f);
							s_tracerUntil = espTime + 0.14f;
						}
						s_wasFiringLast = true;
						s_trajSuppressUntil = espTime + 0.65f;
					}
					else
					{
						s_wasFiringLast = false;
					}

					if (espTime < s_tracerUntil)
					{
						FVector scA{}, scB{};
						int dA = 0, dB = 0;
						if (WorldToScreen(s_tracerStart, scA, &dA, ViewMatrix) &&
						    WorldToScreen(s_tracerEnd, scB, &dB, ViewMatrix))
						{
							float frac = std::max(0.0f, std::min(1.0f, (s_tracerUntil - espTime) / 0.14f));
							int al = (int)(frac * 210.0f);
							draw->AddLine(ImVec2(scA.X, scA.Y), ImVec2(scB.X, scB.Y), IM_COL32(255, 210, 80, al), 1.6f);
						}
					}
					else if (localPlayer->bIsGunADS && espTime >= s_trajSuppressUntil && bulletSpd > 1000.0f)
					{
						FVector p0(
							pov.Location.X + fwd.X * 130.0f,
							pov.Location.Y + fwd.Y * 130.0f,
							pov.Location.Z + fwd.Z * 130.0f - 10.0f);
						ImVec2 prevPt{};
						bool hasPrev = false;
						ImVec2 lastPt{};
						bool hasLast = false;
						const int kSteps = 14;
						const float kStepDt = 0.052f;
						for (int st = 1; st <= kSteps; ++st)
						{
							float t = st * kStepDt;
							float dist = bulletSpd * t;
							FVector wp(
								p0.X + fwd.X * dist,
								p0.Y + fwd.Y * dist,
								p0.Z + fwd.Z * dist - (0.5f * 980.0f * t * t));
							FVector sc{};
							int d = 0;
							if (WorldToScreen(wp, sc, &d, ViewMatrix))
							{
								ImVec2 curPt(sc.X, sc.Y);
								if (hasPrev)
								{
									int alpha = 215 - (st * 9);
									draw->AddLine(prevPt, curPt, IM_COL32(0, 229, 255, std::max(60, alpha)), 1.7f);
								}
								if (st == 4 || st == 8 || st == 12)
								{
									draw->AddCircleFilled(curPt, 2.3f, IM_COL32(255, 215, 75, 210), 8);
								}
								prevPt = curPt;
								hasPrev = true;
								lastPt = curPt;
								hasLast = true;
							}
							else
							{
								hasPrev = false;
							}
						}
						if (hasLast)
						{
							draw->AddCircle(lastPt, 6.0f, IM_COL32(8, 10, 14, 190), 16, 2.0f);
							draw->AddCircle(lastPt, 6.0f, IM_COL32(0, 229, 255, 230), 16, 1.3f);
							draw->AddCircleFilled(lastPt, 2.1f, IM_COL32(255, 46, 84, 240), 10);
						}
					}
				}

				if (AimEnable && AimMode == 4 && AimFov && draw && Tools::IsPtrValid(localController->PlayerCameraManager))
				{
					float camFov = localController->PlayerCameraManager->CameraCache.POV.FOV;
					if (camFov < 20.0f || camFov > 150.0f) camFov = 90.0f;
					float effFov = BypassFovLimit ? 42.0f : CameraAimFov;
					float radRatio = tanf(DEG2RAD(std::min(44.0f, effFov))) / tanf(DEG2RAD(camFov * 0.5f));
					float fovRadiusPx = std::max(18.0f, std::min((float)glHeight * 0.48f, (glWidth * 0.5f) * radRatio));
					ImVec2 ctr(glWidth * 0.5f, glHeight * 0.5f);
					draw->AddCircle(ctr, fovRadiusPx, IM_COL32(0, 229, 255, 115), 48, 1.2f);
				}

				if (CrossController && OverlayCrosshair && draw && !localPlayer->bIsGunADS)
				{
					ImU32 crossCol = IM_COL32(
						(int)(testfuckencolor3[0] * 255.f),
						(int)(testfuckencolor3[1] * 255.f),
						(int)(testfuckencolor3[2] * 255.f),
						(int)(testfuckencolor3[3] * 255.f));
					if (RgbCross)
					{
						static float s_rgbPhase = 0.0f;
						s_rgbPhase += deltaTime * XEffectSpeed * 0.6f;
						if (s_rgbPhase > 1.0f) s_rgbPhase -= 1.0f;
						crossCol = GhopOverlay::PureHsvToCol32(s_rgbPhase, 1.0f, 1.0f, 255);
					}
					float cx = screenWidth * 0.5f;
					float cy = screenHeight * 0.5f;
					float gap = SmallCrosshair ? 2.5f : 5.0f;
					float len = SmallCrosshair ? 6.0f : 10.0f;
					ImU32 outlineCol = IM_COL32(0, 0, 0, 180);
					draw->AddLine(ImVec2(cx - gap - len, cy), ImVec2(cx - gap, cy), outlineCol, 3.0f);
					draw->AddLine(ImVec2(cx + gap, cy), ImVec2(cx + gap + len, cy), outlineCol, 3.0f);
					draw->AddLine(ImVec2(cx, cy - gap - len), ImVec2(cx, cy - gap), outlineCol, 3.0f);
					draw->AddLine(ImVec2(cx, cy + gap), ImVec2(cx, cy + gap + len), outlineCol, 3.0f);
					draw->AddLine(ImVec2(cx - gap - len, cy), ImVec2(cx - gap, cy), crossCol, 1.6f);
					draw->AddLine(ImVec2(cx + gap, cy), ImVec2(cx + gap + len, cy), crossCol, 1.6f);
					draw->AddLine(ImVec2(cx, cy - gap - len), ImVec2(cx, cy - gap), crossCol, 1.6f);
					draw->AddLine(ImVec2(cx, cy + gap), ImVec2(cx, cy + gap + len), crossCol, 1.6f);
					draw->AddCircleFilled(ImVec2(cx, cy), 1.8f, crossCol);
				}

				if (XEffect && draw)
				{
					double hitTime = GhopOverlay::g_HitFxTime.load(std::memory_order_acquire);
					double hitAge = (hitTime > 0.0) ? (espTime - hitTime) : -1.0;
					double maxDur = (XEffectStyle == 4) ? 1.15 : 0.60;
					if (hitAge >= 0.0 && hitAge <= maxDur)
					{
						float p = (float)(hitAge / maxDur);
						float fade = std::max(0.0f, 1.0f - p * p);
						int alphaMain = std::max(0, std::min(255, (int)(255.0f * fade)));
						float punch = 1.0f + 0.25f * expf(-p * 9.0f);
						float armLen = (24.0f + (float)std::max(1, XEffectSizez) * 0.95f) * punch;
						float gap = armLen * 0.24f;
						float cx = (float)screenWidth * 0.5f;
						float cy = (float)screenHeight * 0.5f;
						if (XEffectStyle == 4 && GhopOverlay::g_HitFxHasWorld.load(std::memory_order_relaxed))
						{
							FVector hw(
								GhopOverlay::g_HitFxWorldX.load(std::memory_order_relaxed),
								GhopOverlay::g_HitFxWorldY.load(std::memory_order_relaxed),
								GhopOverlay::g_HitFxWorldZ.load(std::memory_order_relaxed));
							FVector hs{};
							int hdist = 0;
							if (WorldToScreen(hw, hs, &hdist, ViewMatrix) &&
								hs.X > 20.0f && hs.X < (float)screenWidth - 20.0f &&
								hs.Y > 20.0f && hs.Y < (float)screenHeight - 20.0f)
							{
								cx = hs.X;
								cy = hs.Y;
							}
						}
						bool waveRgb = (GhopOverlay::g_HitFxHead.load(std::memory_order_relaxed) ? HeadRandom : BodyRandom) || RgbXEffect;
						float wavePhase = (float)(espTime * (double)std::max(1.0f, XEffectSpeed) * 0.55);

						auto pickArmCol = [&](float offset, int alpha) -> ImU32 {
							if (waveRgb)
							{
								float h = fmodf(wavePhase + offset, 1.0f);
								if (h < 0.0f) h += 1.0f;
								return GhopOverlay::PureHsvToCol32(h, 0.92f, 1.0f, alpha);
							}
							const float *c = GhopOverlay::g_HitFxHead.load(std::memory_order_relaxed) ? testfuckencolor : testfuckencolor2;
							return IM_COL32((int)(c[0] * 255.f), (int)(c[1] * 255.f), (int)(c[2] * 255.f), alpha);
						};

						// Expanding wave shockwave ripple rings
						float r1 = armLen * (0.40f + 0.58f * p);
						float r2 = armLen * (0.68f + 0.72f * p);
						int ringAlpha1 = std::max(0, std::min(220, (int)(175.0f * fade)));
						int ringAlpha2 = std::max(0, std::min(180, (int)(110.0f * (1.0f - p))));

						static const float kDirs[4][2] = {
							{-0.70710678f, -0.70710678f},
							{ 0.70710678f, -0.70710678f},
							{-0.70710678f,  0.70710678f},
							{ 0.70710678f,  0.70710678f}
						};
						float coreThick = std::max(2.6f, std::min(5.2f, armLen * 0.045f));
						int styleMode = XEffectStyle;
						float speedMul = std::max(1.0f, XEffectSpeed);
						ImU32 dmgCol = pickArmCol(0.35f, alphaMain);

						if (styleMode == 1)
						{
							// Style 1: Fire Flame (molten gold -> orange -> crimson flames + rising embers)
							ImU32 ringGlow = IM_COL32(255, 110, 20, ringAlpha1);
							ImU32 ringCore = IM_COL32(255, 210, 70, ringAlpha2);
							draw->AddCircle(ImVec2(cx, cy), r1, ringGlow, 40, 2.6f);
							draw->AddCircle(ImVec2(cx, cy), r2, ringCore, 40, 1.5f);
							const int kSegs = 6;
							for (int a = 0; a < 4; ++a)
							{
								float nx = -kDirs[a][1];
								float ny =  kDirs[a][0];
								for (int s = 0; s < kSegs; ++s)
								{
									float t0 = (float)s / (float)kSegs;
									float t1 = (float)(s + 1) / (float)kSegs;
									float wave0 = sinf((float)(espTime * 16.0 * speedMul * 0.25) + t0 * 5.5f + a * 1.3f) * (armLen * 0.08f) * t0;
									float wave1 = sinf((float)(espTime * 16.0 * speedMul * 0.25) + t1 * 5.5f + a * 1.3f) * (armLen * 0.08f) * t1;
									float d0 = gap + armLen * t0;
									float d1 = gap + armLen * t1;
									ImVec2 p0(cx + kDirs[a][0] * d0 + nx * wave0, cy + kDirs[a][1] * d0 + ny * wave0 - p * t0 * 10.0f);
									ImVec2 p1(cx + kDirs[a][0] * d1 + nx * wave1, cy + kDirs[a][1] * d1 + ny * wave1 - p * t1 * 10.0f);
									int cr = 255;
									int cg = (int)(225.0f * (1.0f - t0 * 0.78f));
									int cb = (int)(65.0f * (1.0f - t0));
									draw->AddLine(p0, p1, IM_COL32(255, 65, 10, (int)(alphaMain * 0.45f)), coreThick * 2.8f);
									draw->AddLine(p0, p1, IM_COL32(cr, cg, cb, alphaMain), coreThick * (1.25f - 0.45f * t0));
								}
							}
							// Rising fire embers
							for (int e = 0; e < 10; ++e)
							{
								float ang = e * 0.6283f + (float)hitTime * 3.1f;
								float dist = gap + armLen * (0.35f + 0.75f * p + 0.08f * (e % 3));
								ImVec2 ep(cx + cosf(ang) * dist, cy + sinf(ang) * dist - p * (18.0f + (e % 4) * 8.0f));
								draw->AddCircleFilled(ep, 2.2f + (e % 2) * 1.1f, IM_COL32(255, 185 - (e * 12) % 90, 30, alphaMain), 8);
							}
							dmgCol = IM_COL32(255, 185, 55, alphaMain);
						}
						else if (styleMode == 2)
						{
							// Style 2: Lightning (electric jagged sky-bolt arcs + branches)
							ImU32 elecAura = IM_COL32(0, 210, 255, ringAlpha1);
							ImU32 elecCore = IM_COL32(215, 248, 255, ringAlpha2);
							draw->AddCircle(ImVec2(cx, cy), r1, elecAura, 36, 2.4f);
							draw->AddCircle(ImVec2(cx, cy), r2, elecCore, 36, 1.3f);
							unsigned int tickSeed = (unsigned int)(espTime * 28.0 * speedMul);
							auto hashJ = [&](int idx) -> float {
								unsigned int x = (unsigned int)(idx * 73856093u) ^ (tickSeed * 19349663u);
								x = ((x >> 13) ^ x) * 1274126177u;
								return ((float)(x & 1023u) / 1023.0f) * 2.0f - 1.0f;
							};
							const int kSegs = 6;
							for (int a = 0; a < 4; ++a)
							{
								float nx = -kDirs[a][1];
								float ny =  kDirs[a][0];
								ImVec2 prev(cx + kDirs[a][0] * gap, cy + kDirs[a][1] * gap);
								for (int s = 1; s <= kSegs; ++s)
								{
									float t = (float)s / (float)kSegs;
									float d = gap + armLen * t;
									float jit = (s < kSegs) ? hashJ(a * 17 + s) * (armLen * 0.14f) : 0.0f;
									ImVec2 cur(cx + kDirs[a][0] * d + nx * jit, cy + kDirs[a][1] * d + ny * jit);
									draw->AddLine(prev, cur, IM_COL32(20, 175, 255, (int)(alphaMain * 0.48f)), coreThick * 2.8f);
									draw->AddLine(prev, cur, IM_COL32(225, 250, 255, alphaMain), coreThick * 0.92f);
									// Forked secondary mini spark bolt
									if (s == 3 || s == 5)
									{
										float side = (s == 3) ? 1.0f : -1.0f;
										ImVec2 br(cur.x + (kDirs[a][0] * 0.4f + nx * side * 0.85f) * (armLen * 0.24f),
												  cur.y + (kDirs[a][1] * 0.4f + ny * side * 0.85f) * (armLen * 0.24f));
										draw->AddLine(cur, br, IM_COL32(80, 225, 255, (int)(alphaMain * 0.85f)), coreThick * 0.65f);
									}
									prev = cur;
								}
							}
							dmgCol = IM_COL32(140, 240, 255, alphaMain);
						}
						else if (styleMode == 4)
						{
							// Style 4: Brutal Blood Splat (realistic organic splash cloud, directional mist, & dripping trails)
							auto hashF = [&](int idx) -> float {
								unsigned int x = (unsigned int)(idx * 2654435761u) ^ ((unsigned int)(hitTime * 1000.0) * 19349663u);
								x = ((x >> 13) ^ x) * 1274126177u;
								return (float)(x & 1023u) / 1023.0f;
							};

							// Soft expanding dark arterial mist shockwave
							draw->AddCircleFilled(ImVec2(cx, cy), armLen * (0.28f + 0.30f * p), IM_COL32(90, 4, 12, (int)(alphaMain * 0.32f)), 24);
							draw->AddCircle(ImVec2(cx, cy), r1 * 0.95f, IM_COL32(165, 8, 22, (int)(alphaMain * 0.65f)), 36, 2.8f);

							// Heavy organic multi-lobe blood splat clusters around hit impact
							for (int c = 0; c < 9; ++c)
							{
								float ang = hashF(c + 1) * 6.283185f;
								float rad = armLen * (0.08f + 0.32f * hashF(c + 20)) * (0.7f + 0.4f * std::min(1.0f, p * 3.0f));
								float blobR = armLen * (0.085f + 0.085f * hashF(c + 40)) * (1.0f - 0.30f * p);
								ImVec2 bp(cx + cosf(ang) * rad, cy + sinf(ang) * rad + p * p * 14.0f);
								draw->AddCircleFilled(bp, blobR * 1.25f, IM_COL32(82, 2, 10, (int)(alphaMain * 0.55f)), 14);
								draw->AddCircleFilled(bp, blobR, IM_COL32(188, 12, 24, (int)(alphaMain * 0.85f)), 14);
							}

							// Sharp high-velocity directional blood streaks + micro mist spray
							for (int s = 0; s < 24; ++s)
							{
								float ang = (float)s * 0.2618f + (hashF(s + 100) - 0.5f) * 0.28f;
								float burst = std::min(1.0f, p * 3.5f);
								float reach = armLen * (0.35f + 0.95f * hashF(s + 140)) * (0.30f + 0.70f * burst);
								float gravY = p * p * (18.0f + 34.0f * hashF(s + 180));
								ImVec2 pStart(cx + cosf(ang) * (reach * 0.22f), cy + sinf(ang) * (reach * 0.22f) + gravY * 0.35f);
								ImVec2 pEnd(cx + cosf(ang) * reach, cy + sinf(ang) * reach + gravY);
								float w = (1.6f + 2.8f * hashF(s + 220)) * (1.0f - 0.35f * p);
								ImU32 streakCol = (s % 3 == 0) ? IM_COL32(238, 24, 38, alphaMain) : IM_COL32(162, 10, 22, alphaMain);
								draw->AddLine(pStart, pEnd, streakCol, w);
								draw->AddCircleFilled(pEnd, w * 0.85f, IM_COL32(215, 16, 30, alphaMain), 8);
							}

							// Slow gravity-driven blood drips sliding down vertically
							for (int d = 0; d < 5; ++d)
							{
								float offX = (hashF(d + 300) - 0.5f) * (armLen * 0.95f);
								float startY = cy + (hashF(d + 320) - 0.4f) * (armLen * 0.45f);
								float dripLen = armLen * (0.35f + 0.55f * p) * (0.6f + 0.6f * hashF(d + 340));
								float rTop = std::max(1.5f, 3.4f * (1.0f - 0.4f * p));
								draw->AddLine(ImVec2(cx + offX, startY), ImVec2(cx + offX, startY + dripLen), IM_COL32(150, 8, 18, (int)(alphaMain * 0.82f)), rTop);
								draw->AddCircleFilled(ImVec2(cx + offX, startY + dripLen), rTop * 1.15f, IM_COL32(210, 14, 28, alphaMain), 10);
							}
							dmgCol = IM_COL32(255, 42, 58, alphaMain);
						}
						else if (styleMode == 3)
						{
							// Style 3: Blood Splatter (deep crimson hit cross + spraying blood droplets)
							ImU32 bloodRing = IM_COL32(185, 12, 24, ringAlpha1);
							draw->AddCircle(ImVec2(cx, cy), r1, bloodRing, 36, 2.4f);
							for (int a = 0; a < 4; ++a)
							{
								ImVec2 p0(cx + kDirs[a][0] * gap, cy + kDirs[a][1] * gap);
								ImVec2 p1(cx + kDirs[a][0] * (gap + armLen * 0.92f), cy + kDirs[a][1] * (gap + armLen * 0.92f));
								draw->AddLine(p0, p1, IM_COL32(120, 0, 12, (int)(alphaMain * 0.55f)), coreThick * 2.5f);
								draw->AddLine(p0, p1, IM_COL32(235, 22, 38, alphaMain), coreThick * 1.1f);
							}
							for (int b = 0; b < 14; ++b)
							{
								float baseAng = (float)b * 0.4488f + fmodf((float)hitTime * 7.3f, 6.283f);
								float spd = 0.45f + 0.75f * ((float)((b * 37) % 10) / 10.0f);
								float dist = gap * 0.8f + armLen * spd * (0.35f + 0.85f * p);
								float dropR = (2.2f + (float)(b % 3) * 1.4f) * (1.0f - 0.35f * p);
								ImVec2 bp(cx + cosf(baseAng) * dist, cy + sinf(baseAng) * dist + p * p * 16.0f);
								ImVec2 tail(cx + cosf(baseAng) * (dist * 0.78f), cy + sinf(baseAng) * (dist * 0.78f) + p * p * 10.0f);
								draw->AddLine(tail, bp, IM_COL32(190, 14, 28, (int)(alphaMain * 0.75f)), dropR * 1.1f);
								draw->AddCircleFilled(bp, dropR, IM_COL32(225, 18, 34, alphaMain), 10);
							}
							dmgCol = IM_COL32(255, 52, 68, alphaMain);
						}
						else
						{
							// Style 0: Wave RGB
							draw->AddCircle(ImVec2(cx, cy), r1, pickArmCol(0.15f, ringAlpha1), 40, 2.2f);
							draw->AddCircle(ImVec2(cx, cy), r2, pickArmCol(0.55f, ringAlpha2), 40, 1.4f);
							const int kSegs = 5;
							for (int a = 0; a < 4; ++a)
							{
								for (int s = 0; s < kSegs; ++s)
								{
									float t0 = (float)s / (float)kSegs;
									float t1 = (float)(s + 1) / (float)kSegs;
									float d0 = gap + armLen * t0;
									float d1 = gap + armLen * t1;
									ImVec2 p0(cx + kDirs[a][0] * d0, cy + kDirs[a][1] * d0);
									ImVec2 p1(cx + kDirs[a][0] * d1, cy + kDirs[a][1] * d1);
									float hueOff = (float)a * 0.22f + t0 * 0.28f;
									draw->AddLine(p0, p1, pickArmCol(hueOff, (int)(alphaMain * 0.38f)), coreThick * 2.4f);
									draw->AddLine(p0, p1, pickArmCol(hueOff, alphaMain), coreThick);
								}
							}
						}

						// Floating crisp damage pop
						float dmgVal = GhopOverlay::g_HitFxDmg.load(std::memory_order_relaxed);
						if (dmgVal > 0.5f)
						{
							char dmgBuf[32];
							bool isHead = GhopOverlay::g_HitFxHead.load(std::memory_order_relaxed);
							snprintf(dmgBuf, sizeof(dmgBuf), isHead ? "-%.0f HEAD" : "-%.0f HIT", dmgVal);
							float tx = cx + gap + armLen * 0.58f;
							float ty = cy - gap - armLen * 0.45f - p * 26.0f;
							float fsz = std::max(14.0f, std::min(22.0f, armLen * 0.20f));
							draw->AddText(0, fsz, ImVec2(tx + 1.5f, ty + 1.5f), IM_COL32(0, 0, 0, alphaMain), dmgBuf);
							draw->AddText(0, fsz, ImVec2(tx, ty), dmgCol, dmgBuf);
						}
					}
				}
			} // end !HideESP
		     	} // localPlayer Finish
		     	else
		     	{
		     		g_PlayerController = localController;
		     		g_PlayerCharacter = nullptr;
		     	}
	          } // end of localController
			else
			{
				g_PlayerController = nullptr;
				g_PlayerCharacter = nullptr;
			}
		}
  }
