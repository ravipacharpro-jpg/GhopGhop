// Sleek Slate-Glass animated pill badge with FontAwesome icon + distance tag
static void DrawEspPillTag(ImDrawList *dl, float x, float y, const char *icon,
                           const std::string &title, int distM, ImU32 accentCol,
                           float rawSize = 13.5f, bool pulseAnchor = false)
{
    if (!dl || title.empty())
        return;

    ImFont *fnt = ImGui::GetFont();
    float fontSize = std::max(11.5f, std::min(17.5f, rawSize));
    std::string label = (distM >= 0) ? (title + "  " + std::to_string(distM) + "m") : title;

    ImVec2 iconSz = (icon && icon[0]) ? fnt->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, icon) : ImVec2(0, 0);
    ImVec2 txtSz = fnt->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, label.c_str());

    float iconGap = (icon && icon[0]) ? 5.5f : 0.0f;
    float padX = 8.0f;
    float padY = 3.5f;
    float pillW = 3.0f + padX + iconSz.x + iconGap + txtSz.x + padX;
    float pillH = std::max(iconSz.y, txtSz.y) + padY * 2.0f;

    ImVec2 pMin(x - pillW * 0.5f, y - pillH * 0.5f);
    ImVec2 pMax(x + pillW * 0.5f, y + pillH * 0.5f);

    dl->AddRectFilled(pMin, pMax, IM_COL32(11, 14, 20, 205), 6.0f);
    dl->AddRect(pMin, pMax, IM_COL32(38, 50, 72, 220), 6.0f, 0, 1.0f);
    dl->AddRectFilled(pMin, ImVec2(pMin.x + 3.0f, pMax.y), accentCol, 3.0f);

    float curX = pMin.x + 3.0f + padX;
    if (icon && icon[0])
    {
        dl->AddText(fnt, fontSize, ImVec2(curX, y - iconSz.y * 0.5f), accentCol, icon);
        curX += iconSz.x + iconGap;
    }
    dl->AddText(fnt, fontSize, ImVec2(curX, y - txtSz.y * 0.5f), IM_COL32(238, 244, 250, 255), label.c_str());

    if (pulseAnchor)
    {
        float t = (float)ImGui::GetTime();
        float pulse = 0.5f + 0.5f * sinf(t * 4.5f);
        ImVec2 anchor(x, pMax.y + 5.0f);
        dl->AddCircle(anchor, 3.5f + pulse * 3.0f, (accentCol & 0x00FFFFFF) | ((ImU32)((1.0f - pulse) * 180.0f) << 24), 16, 1.2f);
        dl->AddCircleFilled(anchor, 2.4f, accentCol, 12);
    }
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
                                                  ASTExtraPlayerCharacter *localPlayer,
                                                  int totalEnemies, int totalBots,
                                                  bool menuOpen, bool showThreats,
                                                  bool espHidden)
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

    bool hasValidPlayer = !isObjectInvalid(localPlayer);
    bool matchTelemetry = (!espHidden && showThreats && hasValidPlayer);

    IslandState curState = ISLAND_IDLE;
    if (matchTelemetry)
    {
        bool bAim = (localPlayer->bIsGunADS || localPlayer->bIsWeaponFiring);
        bool bJump = (Tools::IsPtrValid(localPlayer->CharacterMovement) && localPlayer->CharacterMovement->IsFalling());
        bool bCrouch = (localPlayer->PoseState == ESTEPoseState::ESTEPoseState__Crouch ||
                        localPlayer->PoseState == ESTEPoseState::ESTEPoseState__CrouchSprint);
        FVector vel = localPlayer->GetVelocity();
        bool bWalk = (fabsf(vel.X) > 25.0f || fabsf(vel.Y) > 25.0f);

        if (bAim) curState = ISLAND_AIM;
        else if (bJump) curState = ISLAND_JUMP;
        else if (bCrouch) curState = ISLAND_CROUCH;
        else if (bWalk) curState = ISLAND_WALK;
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
    ImU32 glowBase = espHidden
        ? IM_COL32(70, 90, 120, 255)
        : ((curState == ISLAND_AIM || threatNear || menuOpen)
            ? IM_COL32(255, 46, 84, 255)
            : ((userAccent & 0x00FFFFFF) | 0xFF000000));

    // Symmetrical multi-layer glow centered on IslandCenter
    int glowScale = espHidden ? 1 : 3;
    for (int i = glowScale; i >= 1; i--)
    {
        float pad = i * 3.0f * curScale;
        int baseAlpha = (espHidden ? 10 : (16 + (4 - i) * 12)) + (int)(16.0f * s_menuGlowLerp);
        ImU32 alphaBits = (ImU32)std::min(255, baseAlpha) << 24;
        dl->AddRectFilled(
            ImVec2(pMin.x - pad, pMin.y - pad),
            ImVec2(pMax.x + pad, pMax.y + pad),
            (glowBase & 0x00FFFFFF) | alphaBits,
            radius + pad);
    }

    // Drop shadow + dark Slate-Glass pill body + top highlight
    dl->AddRectFilled(ImVec2(pMin.x, pMin.y + 4.0f * curScale), ImVec2(pMax.x, pMax.y + 4.0f * curScale), IM_COL32(0, 0, 0, 95), radius);
    dl->AddRectFilled(pMin, pMax, IM_COL32(11, 14, 20, espHidden ? 205 : 238), radius);
    ImU32 borderCol = menuOpen
        ? IM_COL32(0, 229, 255, 225)
        : (threatNear ? IM_COL32(255, 46, 84, 185) : IM_COL32(38, 50, 72, 225));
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
            int curAmmo = 0, maxAmmo = 0;
            auto wmc = localPlayer->WeaponManagerComponent;
            if (Tools::IsPtrValid(wmc))
            {
                auto curWep = (ASTExtraShootWeapon *)wmc->CurrentWeaponReplicated;
                if (!isObjectInvalid(curWep))
                {
                    curAmmo = curWep->GetCurBulletNumInClipForUI();
                    maxAmmo = curWep->CurMaxBulletNumInOneClip;
                }
            }
            centerStr = (maxAmmo > 0)
                ? (std::to_string(curAmmo) + "/" + std::to_string(maxAmmo))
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
            centerStr = threatNear ? "ALERT" : "IDLE";
            centerCol = threatNear ? IM_COL32(255, 95, 120, 255) : IM_COL32(145, 165, 190, 255);
        }

        float centerFontSz = 13.5f * curScale;
        ImVec2 cSz = fnt->CalcTextSizeA(centerFontSz, FLT_MAX, 0.0f, centerStr.c_str());
        float figW = 14.0f * curScale;
        float gapPx = 7.0f * curScale;
        float blockW = figW + gapPx + cSz.x;
        float figCx = (center.x - blockW * 0.5f + figW * 0.5f) + charWanderX * 0.45f;
        float figCy = center.y + charBobY;

        // Animated mini vector character inside counter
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
        // Always-available Lobby / Compact / Hide-ESP Dynamic Island Menu Trigger
        float pulse = 0.5f + 0.5f * sinf(s_islandAnimTime * 3.5f);
        ImVec2 dotLeft(pMin.x + 16.0f * curScale, center.y);
        ImU32 leftCol = espHidden
            ? IM_COL32(110, 130, 155, 210)
            : (menuOpen ? IM_COL32(0, 229, 255, 255) : IM_COL32(255, 46, 84, 210 + (int)(45.0f * pulse)));
        dl->AddCircleFilled(dotLeft, dotRadius, leftCol, 16);

        const char *brandLeft = "Ghop";
        const char *brandRight = "Ghop";
        const char *suffixTxt = espHidden ? " HIDDEN" : (menuOpen ? " OPEN" : " 4.7");
        ImVec2 s1 = fnt->CalcTextSizeA(badgeFontSz, FLT_MAX, 0.0f, brandLeft);
        ImVec2 s2 = fnt->CalcTextSizeA(badgeFontSz, FLT_MAX, 0.0f, brandRight);
        ImVec2 s3 = fnt->CalcTextSizeA(badgeFontSz, FLT_MAX, 0.0f, suffixTxt);
        float totalTxtW = s1.x + s2.x + s3.x;
        float tx = center.x - totalTxtW * 0.5f;
        float ty = center.y - s1.y * 0.5f;
        dl->AddText(fnt, badgeFontSz, ImVec2(tx, ty), IM_COL32(238, 244, 250, 255), brandLeft);
        dl->AddText(fnt, badgeFontSz, ImVec2(tx + s1.x, ty), IM_COL32(255, 46, 84, 255), brandRight);
        dl->AddText(fnt, badgeFontSz, ImVec2(tx + s1.x + s2.x, ty),
                    espHidden ? IM_COL32(130, 150, 175, 230) : IM_COL32(0, 229, 255, 255), suffixTxt);

        ImVec2 dotRight(pMax.x - 16.0f * curScale, center.y);
        const char *rightIcon = espHidden ? ICON_FA_EYE_SLASH : (menuOpen ? ICON_FA_CHEVRON_UP : ICON_FA_BARS);
        float iconSzPx = 12.0f * curScale;
        ImVec2 rSz = fnt->CalcTextSizeA(iconSzPx, FLT_MAX, 0.0f, rightIcon);
        dl->AddText(fnt, iconSzPx, ImVec2(dotRight.x - rSz.x * 0.5f, center.y - rSz.y * 0.5f),
                    menuOpen ? IM_COL32(0, 229, 255, 255) : IM_COL32(180, 196, 218, 230), rightIcon);
    }

    if (curState == ISLAND_JUMP && s_jumpLerp > 0.2f)
    {
        int tailA = (int)((1.0f - s_jumpLerp) * 140.0f);
        dl->AddRectFilled(ImVec2(pMin.x + 18.0f, pMax.y + 2.0f), ImVec2(pMax.x - 18.0f, pMax.y + 5.0f), IM_COL32(0, 229, 255, tailA), 3.0f);
    }

    return {center, curWidth, curHeight, pMax.y};
}

void GameInformationThread()
{
if (CheckAccess && CheckAccess2 == 1)
         {

if (Alert360 || EnemyisAimingAtYou)
{      
// Blink timer güncelleme
blinkTimer += ImGui::GetIO().DeltaTime;
if (blinkTimer > 0.60f) {
blinkTimer = 0.0f;
blinkState = !blinkState;
}    
}

	if (GameInfo && !HideESP)
	{
		ImGuiStyle &style = ImGui::GetStyle();
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.000f, 0.000f, 0.000f, 0.784f));
		ImGui::SetNextWindowPos(ImVec2(340, 11), ImGuiCond_FirstUseEver, ImVec2(0.15f, 0.1f));
		if (ImGui::Begin(OBFUSCATE("###Gameinformation"), 0, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize))
		{
			auto GWorld = GetWorld();
			UNetDriver *NetDriver = GWorld ? GWorld->NetDriver : nullptr;

			ImGui::Text(OBFUSCATE("Game Information"));
			ImGui::Separator();

			if (GWorld && NetDriver)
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
				string Textt = to_string((int)alivePlayerNum) + Textt2 + to_string((int)aliveTeamNum) + Textt3 + to_string((int)OnlinePlayer);
				string Textttt = Textt4 + forma2stream.str() + Textt5 + format2stream2.str() + Textt6;
				ImGui::Text((Textt).c_str());
				ImGui::Text((Textttt).c_str());
				ImGui::Separator();
				ImGui::Text(isMatchFinish.c_str());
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
}
void *GameInformation(void *)
{
	vector<float> avgVelo;
	while (true)
	{
		int tickMs = (UpdateTickValue >= 16) ? UpdateTickValue : 100;
		bool slept = false;
		if (GameInfo && !HideESP)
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



void DrawESP(ImDrawList *draw, int screenWidth, int screenHeight)
{

if (CheckAccess && CheckAccess2 == 1)
   {
		g_IslandEnemies = 0;
		g_IslandBots = 0;
		g_IslandLocalPlayer = nullptr;

		GameInformationThread();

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
				g_PlayerController = localController;
				g_PlayerCharacter = localPlayer;
				g_IslandLocalPlayer = localPlayer;
                
			if (!HideESP)
			{
				FVector ViewPosY{0, 0, 0};
				if (localPlayer)
				{
					ViewPosY = localPlayer->GetBonePos("Head", {});
					ViewPosY.Z += 10.f;
				}
				D3DMatrix ViewMatrix = GetMatrix(); // Hoisted once per frame for zero-lag ESP
				float espTime = (float)ImGui::GetTime();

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

                        long PlayerBoxClrCf;
                        if (!localController->PlayerCameraManager)
                            continue;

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
              												
                         float Distance = localPlayer->GetDistanceTo(Player) / 100.0f;
                         std::string SkipModel = Player->PlayerName.ToString();
                                                                                               
                          if (SkipModel == "ModelTarget")
                          continue;
                                                
                          if (Distance > 650.0f)
                          continue;

                          if (Player->PlayerKey == localController->PlayerKey)
                          continue;

                          if (Player->TeamID == localController->TeamID)
                          continue;
                                             
                          if (Player->bDead)
                          continue;
                                                
                          if (Player->bHidden)
                          continue;

                          if (Player->bEnsure)
                          totalBots++;
                          else
                          totalEnemies++;				
                          
                          	    
                         if (Alert360)
                         {	    
                         // Renk ayarı
                         Alert360Color = blinkState ? IM_COL32(0, 0, 0, 0) : PlayerBoxClrCf;

					    						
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
                        const auto angle_yaw_rad = DEG2RAD(angle.Y + 180.f);
                        const auto new_point_x = (glWidth / 2) + (30) / 2 * 10 * cosf(angle_yaw_rad);
                        const auto new_point_y = (glHeight / 2) + (30) / 2 * 10 * sinf(angle_yaw_rad);    
                        const float iconSize = 12.0f; // İkon boyutu
                        ImVec2 iconPos = ImVec2(new_point_x - iconSize/2, new_point_y - iconSize/2);                               
							if (Player->Health == 0.00f)
							{
							const float sphereRadius = 4.f;
                          draw->AddCircleFilled(ImVec2(new_point_x, new_point_y), sphereRadius, PlayerBoxClrCf); 
                          } else {
                          if (playerstatus(Player->CurrentStates) == "PARACHUTE")
                          {
                          draw->AddText(iconPos, Alert360Color, ICON_FA_PARACHUTE_BOX); // Paraşüt ikonu (blinking renk
                          } else if (Player->bEnsure)
                        {                     
                        const float sphereRadius = 8.f;
                          draw->AddCircleFilled(ImVec2(new_point_x, new_point_y), sphereRadius, PlayerBoxClrCf); 
                          } else {
                          draw->AddCircle(ImVec2(new_point_x, new_point_y), 8.0f, Alert360Color, 64, 4.0f);
                               }
                              }
                         }
											
						
						auto rootc = Player->RootComponent;
						FVector PlayerPos = *(FVector *)((uintptr_t)rootc + 0x1E4);
						//FVector PlayerPos = Actor->K2_GetActorLocation();
						if (!WorldToScreenPlayer(PlayerPos, Screen, &distanceX, ViewMatrix))
							continue;
									

		    			if (EnemyisAimingAtYou)
			    		{
							if (playerstatus(Player->CurrentStates) == "Aiming")
							{
								float pulseW = 0.5f + 0.5f * sinf(espTime * 10.0f);
								WarnColor = IM_COL32(255, (int)(40 + 180 * pulseW), 60, 255);
								DrawEspPillTag(draw, glWidth * 0.5f, glHeight * 0.19f, ICON_FA_EXCLAMATION_TRIANGLE,
								               "ENEMY AIMING AT YOU", (int)Distance, WarnColor, 16.5f, true);
							}
				    	}
																					
																		
															
						if (PlayerDistance)
						{
							std::string DisText = std::to_string((int)Distance) +"m";
							
							int baseOffsetDis = 5.2;

							if (PlayerName)
								baseOffsetDis += 16;
						   if (HealthStyle == 2)
						      baseOffsetDis += 16;
							if (PlayerTeamID)
								baseOffsetDis += 16;
								

							DrawBorderString(font2, Settings::ESP::Size::Distance, DisText, Screen.X, (Screen.Y + Screen.Z) + baseOffsetDis, ImColor(Settings::ESP::Color::Distance[0], Settings::ESP::Color::Distance[1], Settings::ESP::Color::Distance[2], Settings::ESP::Color::Distance[3]), true);
						}	
						
						if (PlayerID)
            {              
              std::string PlayerID = Player->PlayerUID.ToString(); 
              
              int baseOffsetPID = 5.2;

              if (PlayerName)
                baseOffsetPID += 16;
               if (HealthStyle == 2)
                  baseOffsetPID += 16;
              if (PlayerTeamID)
                baseOffsetPID += 16;
                 if (PlayerDistance)
                baseOffsetPID += 16;  

              DrawBorderString(font2, Settings::ESP::Size::PlayerID, PlayerID, Screen.X, (Screen.Y + Screen.Z) + baseOffsetPID, ImColor(Settings::ESP::Color::PlayerID[0], Settings::ESP::Color::PlayerID[1], Settings::ESP::Color::PlayerID[2], Settings::ESP::Color::PlayerID[3]), true);
            }
						
		             if (PlayerTeamID)
						{							
							std::string TeamID = std::to_string((int)Player->TeamID);
							
							int baseOffsetID = 5.2;

							if (PlayerName)
								baseOffsetID += 16;

							DrawBorderString(font2, Settings::ESP::Size::TeamID, TeamID, Screen.X, (Screen.Y + Screen.Z) + baseOffsetID, ImColor(Settings::ESP::Color::TeamID[0], Settings::ESP::Color::TeamID[1], Settings::ESP::Color::TeamID[2], Settings::ESP::Color::TeamID[3]), true);
						}		
						
											
						if (EnemyAiming && playerstatus(Player->CurrentStates) == "Aiming")
						{
							Text = "AIMING";

							int baseOffsetAim = 5.2;

							if (PlayerName)
								baseOffsetAim += 16;
						   if (HealthStyle == 2)
						      baseOffsetAim += 16;
							if (PlayerTeamID)
								baseOffsetAim += 16;
   							if (PlayerDistance)
								baseOffsetAim += 16;			
						    if (PlayerID)	
							   baseOffsetAim += 16;		    

							DrawBorderString(font2, Settings::ESP::Size::Aiming, Text, Screen.X, (Screen.Y + Screen.Z) + baseOffsetAim, ImColor(Settings::ESP::Color::Aiming[0], Settings::ESP::Color::Aiming[1], Settings::ESP::Color::Aiming[2], Settings::ESP::Color::Aiming[3]), true);
						}			
	
							if (PlayerName)
							{
							    std::string NameText;

							    if (Player->bEnsure)
							    {	
  							      NameText = "Bot";  // Bot
							    } 
							    else 
							    {
							      NameText = Player->PlayerName.ToString();  //  PlayerName
							    }

							    if (Player->Health == 0.00f)
							    {			
     							   DrawBorderString(font2, Settings::ESP::Size::PlayerName, NameText, Screen.X, (Screen.Y + Screen.Z) + 5, IM_COL32(255, 255, 255, 255), true);
							    }
							    else
							    {
							        if (Player->bEnsure)
 							       {		
							            DrawBorderString(font2, Settings::ESP::Size::BotName, NameText, Screen.X, (Screen.Y + Screen.Z) + 5, ImColor(Settings::ESP::Color::BotName[0], Settings::ESP::Color::BotName[1], Settings::ESP::Color::BotName[2], Settings::ESP::Color::BotName[3]), true);
							        }
							        else
							        {
							            DrawBorderString(font2, Settings::ESP::Size::PlayerName, NameText, Screen.X, (Screen.Y + Screen.Z) + 5, ImColor(Settings::ESP::Color::PlayerName[0], Settings::ESP::Color::PlayerName[1], Settings::ESP::Color::PlayerName[2], Settings::ESP::Color::PlayerName[3]), true);
							        }
							    }
							}
							
						   
						if (PlayerLine)
						{
							if (Player->Health > 0)
							{
								float endY = (PlayerBox == true) ? Screen.Y : (Screen.Y - 27.0f);
								float lineW = Settings::ESP::Size::Line;
								if (!Player->bEnsure && Distance < 35.0f)
								{
									lineW += 0.6f;
									draw->AddLine(ImVec2(glWidth * 0.5f, 0.0f), ImVec2(Screen.X, endY),
									              (PlayerBoxClrCf & 0x00FFFFFF) | 0x44000000, lineW + 2.0f);
								}
								draw->AddLine(ImVec2(glWidth * 0.5f, 0.0f), ImVec2(Screen.X, endY), PlayerBoxClrCf, lineW);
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
								float pulse = 0.5f + 0.5f * sinf(espTime * 9.0f);
								wpCol = IM_COL32(255, (int)(55 + pulse * 145), 45, 255);
								weaponname += " [RLD]";
							}
							else
							{
								wpCol = ImColor(Settings::ESP::Color::EnemyWeapon[0], Settings::ESP::Color::EnemyWeapon[1], Settings::ESP::Color::EnemyWeapon[2], Settings::ESP::Color::EnemyWeapon[3]);
							}
							DrawEspPillTag(draw, Screen.X, Screen.Y - baseOffsetWp, wpIcon, weaponname, -1, wpCol, Settings::ESP::Size::EnemyWeapon, isReload);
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
								float closePulse = 0.35f + 0.35f * sinf(espTime * 8.0f);
								ImU32 haloCol = (boxCol & 0x00FFFFFF) | ((ImU32)(closePulse * 140.0f) << 24);
								draw->AddRect(ImVec2(bx - 2.0f, by - 2.0f), ImVec2(bx + bw + 2.0f, by + bh + 2.0f), haloCol, 4.0f, 0, 2.0f);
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


								DrawCircle(Head.X, Head.Y, Screen.Z / 12, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(Chest.X, Chest.Y, Pelvis.X, Pelvis.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);

								DrawLine(Chest.X, Chest.Y, lSholder.X, lSholder.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(Chest.X, Chest.Y, rSholder.X, rSholder.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);

								DrawLine(lSholder.X, lSholder.Y, lElbow.X, lElbow.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(rSholder.X, rSholder.Y, rElbow.X, rElbow.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(lElbow.X, lElbow.Y, lWrist.X, lWrist.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(rElbow.X, rElbow.Y, rWrist.X, rWrist.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);

								DrawLine(Pelvis.X, Pelvis.Y, lThigh.X, lThigh.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(Pelvis.X, Pelvis.Y, rThigh.X, rThigh.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);

								// ayak birleşimi penis ustu
								DrawLine(lThigh.X, lThigh.Y, lKnee.X, lKnee.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(rThigh.X, rThigh.Y, rKnee.X, rKnee.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(lKnee.X, lKnee.Y, lAnkle.X, lAnkle.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);

								DrawLine(rKnee.X, rKnee.Y, rAnkle.X, rAnkle.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
					
						}

                      }
			
					
					if (GameInformation && localController && localPlayer)
					{			
					if (Actor->IsA(ASTExtraGameStateBase::StaticClass()))
					{
						auto InGame = (ASTExtraGameStateBase *)Actor;
                   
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
					


		if (ItemsESP || RedzoneESP || CrateBoxESP || WeaponLine)
					{
						classname = GetItemType(Actor->GetName());
						if (classname.find("Unknown") == std::string::npos)
						{
							int nearestdis = 9999;
							FVector PosV = Actor->K2_GetActorLocation();
							float Distance = Actor->GetDistanceTo(localPlayer) / 100.f;
							if (!Actor->RootComponent)
								continue;
								
							if (Distance > 80)
                                continue;

							if (!WorldToScreen(PosV, Screen, &distanceX, ViewMatrix))
								continue;

							Text = classname + " " + "(" + to_string((int)Distance) + "m)";

							if (RedzoneESP)
							{
								if (classname == oxorany("-"))
								{
									Text = "Air Bomb";
									Text += " (";
									Text += to_string((int)Distance);
									Text += "m)";
									DrawBorderString(font2, 19, Text, Screen.X, Screen.Y + 10, IM_COL32(255,255,255,255), true);
									ImVec2 p1 = ImVec2(Screen.X, Screen.Y + 5);		  // Bottom point of the triangle (below the base)
									ImVec2 p2 = ImVec2(Screen.X + 7, Screen.Y - 5);	  // Top right point of the triangle
									ImVec2 p3 = ImVec2(Screen.X - 7, Screen.Y - 5);	  // Top left point of the triangle
									draw->AddTriangleFilled(p1, p2, p3, IM_COL32(255,255,255,255)); // Red triangle
								}
							}
							int distM = (int)Distance;
							if (classname == oxorany("Airdrop"))
							{
								ImU32 col = ImColor(Settings::ESP::ItemColor::Airdrop[0], Settings::ESP::ItemColor::Airdrop[1], Settings::ESP::ItemColor::Airdrop[2], Settings::ESP::ItemColor::Airdrop[3]);
								DrawEspPillTag(draw, Screen.X, Screen.Y, ICON_FA_PARACHUTE_BOX, classname, distM, col, Settings::ESP::ItemSize::CrateBox, true);
							}
							else if (CrateBoxESP && classname == oxorany("Death Box"))
							{
								ImU32 col = ImColor(Settings::ESP::ItemColor::CrateBox[0], Settings::ESP::ItemColor::CrateBox[1], Settings::ESP::ItemColor::CrateBox[2], Settings::ESP::ItemColor::CrateBox[3]);
								DrawEspPillTag(draw, Screen.X, Screen.Y, ICON_FA_BOX, classname, distM, col, Settings::ESP::ItemSize::CrateBox, true);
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
					
				if (SafezoneESP) {
    UGameplayStatics* gGameplayStatics = (UGameplayStatics*)UGameplayStatics::StaticClass();
    std::string classname = Actor->GetName();
    if (classname.find("BP_radiation") != std::string::npos) {
        FVector2D SafeZone;
        float Distance = Actor->GetDistanceTo(localPlayer) / 100.f;
        if (gGameplayStatics->ProjectWorldToScreen(
            localController, Actor->K2_GetActorLocation(), false, &SafeZone)) {
            std::string s = "Safe Zone";
            s += " [";
            s += std::to_string((int)Distance);
            s += "M]";

DrawBorderString(
    font2,
    Settings::ESP::ItemSize::FlareAmmo,
    s,
    SafeZone.X,
    SafeZone.Y - 10,
    IM_COL32(0, 255, 130, 255),
    true);

        }
    }
}


					if (VehicleESP)
					{
						classname = GetVehicleType(Actor->GetName());
						if (classname.find("Unknown") == std::string::npos)
						{
							FVector PosV = Actor->K2_GetActorLocation();
							float Distance = Actor->GetDistanceTo(localPlayer) / 100.f;
							if (!Actor->RootComponent)
								continue;
							if (!WorldToScreen(PosV, Screen, &distanceX, ViewMatrix))
								continue;
							const char *vehIcon = ICON_FA_CAR;
							if (classname == oxorany("Plane"))
								vehIcon = ICON_FA_PLANE;
							else if (classname == oxorany("Bike") || classname == oxorany("Scooter") || classname == oxorany("Snowbike") || classname == oxorany("Snowmobile") || classname == oxorany("Buggy") || classname == oxorany("Trike") || classname == oxorany("ATV"))
								vehIcon = ICON_FA_MOTORCYCLE;
							else if (classname == oxorany("Boat") || classname == oxorany("Aquarail"))
								vehIcon = ICON_FA_SHIP;

							ImU32 vehCol = ImColor(Settings::ESP::Color::Vehicle[0], Settings::ESP::Color::Vehicle[1], Settings::ESP::Color::Vehicle[2], Settings::ESP::Color::Vehicle[3]);
							if (classname == oxorany("Plane") || (Distance > 9 && Distance < 300))
							{
								DrawEspPillTag(draw, Screen.X, Screen.Y, vehIcon, classname, (int)Distance, vehCol, Settings::ESP::Size::Vehicle, true);
							}
						}
					}

					if (GrenadeWarningESP)
					{
						classname = GetGrenadeType(Actor->GetName());
						if (classname.find("Unknown") == std::string::npos)
						{

							FVector PosV = Actor->K2_GetActorLocation();
							float Distance = Actor->GetDistanceTo(localPlayer) / 100.f;
							Text = classname + " " + "(" + to_string((int)Distance) + "m)";
							if (!Actor->RootComponent)
								continue;
							if (!WorldToScreenPlayer(PosV, Screen, &distanceX, ViewMatrix))
								continue;
							if (Distance > 100.0f)
								continue;
							if (classname == oxorany("Frag"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Grenade, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Grenade[0], Settings::ESP::ItemColor::Grenade[1], Settings::ESP::ItemColor::Grenade[2], Settings::ESP::ItemColor::Grenade[3]), true);
							}

							if (classname == oxorany("Smoke"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Smoke, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Smoke[0], Settings::ESP::ItemColor::Smoke[1], Settings::ESP::ItemColor::Smoke[2], Settings::ESP::ItemColor::Smoke[3]), true);
							}

							if (classname == oxorany("Burn"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Molotov, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Molotov[0], Settings::ESP::ItemColor::Molotov[1], Settings::ESP::ItemColor::Molotov[2], Settings::ESP::ItemColor::Molotov[3]), true);
							}
						}
					}
					
				} // Actor Finish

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
						draw->AddLine(aimBonePosSC, {glWidth / 2.f, FromCenterAimLine ? glHeight / 2.f : (float)glHeight}, ImColor(Settings::ESP::Color::Aimline[0], Settings::ESP::Color::Aimline[1], Settings::ESP::Color::Aimline[2], Settings::ESP::Color::Aimline[3]), Settings::ESP::Size::Aimline);
					}
				}
			}



			g_IslandEnemies = totalEnemies;
			g_IslandBots = totalBots;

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
						s_rgbPhase += ImGui::GetIO().DeltaTime * XEffectSpeed * 0.6f;
						if (s_rgbPhase > 1.0f) s_rgbPhase -= 1.0f;
						float r, g, b;
						ImGui::ColorConvertHSVtoRGB(s_rgbPhase, 1.0f, 1.0f, r, g, b);
						crossCol = IM_COL32((int)(r * 255.f), (int)(g * 255.f), (int)(b * 255.f), 255);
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
