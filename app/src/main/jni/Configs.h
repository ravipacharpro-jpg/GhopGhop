static std::string gg = oxorany("/data/user/0/") + GetPackageName() + oxorany("/files/Config.ini");

void SaveConfig()
{
    CSimpleIni ini;
    ini.SetUnicode();

    ini.SetBoolValue("ESP", "Draw enemy line", PlayerLine);
    ini.SetBoolValue("ESP", "Show enemy skeleton", PlayerSkeleton);
    ini.SetBoolValue("ESP", "Show enemy health", PlayerHealth);
    ini.SetBoolValue("ESP", "Show enemy distance", PlayerDistance);
    ini.SetBoolValue("ESP", "Show enemy name", PlayerName);
    ini.SetBoolValue("ESP", "Show enemy weapon", EnemyWeapon);
    ini.SetBoolValue("ESP", "Show enemy weapon icon", EnemyWeaponIcon);
    ini.SetBoolValue("ESP", "Show enemy box", PlayerBox);
    ini.SetBoolValue("ESP", "Box Visibilty", BoxVisibilty);
    ini.SetBoolValue("ESP", "Show enemy count", TotalEnemy);
    ini.SetBoolValue("ESP", "Hide ESP", HideESP);
    ini.SetBoolValue("ESP", "Draw enemy warning", EnemyisAimingAtYou);
    ini.SetBoolValue("ESP", "Show enemy aiming", EnemyAiming);
    ini.SetBoolValue("ESP", "Show bullet position", BulletPosition);
    ini.SetBoolValue("ESP", "Draw enemy alert", Alert360);
    ini.SetBoolValue("ESP", "Game Information", GameInfo);
    ini.SetBoolValue("ESP", "Text Border", TextBorder);
    ini.SetBoolValue("ESP", "Show redzone", RedzoneESP);
    ini.SetBoolValue("ESP", "Show deadbox", CrateBoxESP);
    ini.SetBoolValue("ESP", "Show deadbox items", CrateItemsESP);
    ini.SetBoolValue("ESP", "Show safezone", SafezoneESP);
    ini.SetBoolValue("ESP", "Show items", ItemsESP);
    ini.SetBoolValue("ESP", "Show vehicle", VehicleESP);
    ini.SetBoolValue("ESP", "Show armor", PlayerArmor);
    ini.SetBoolValue("ESP", "Show Spectator", PlayerSpectator);
    ini.SetBoolValue("ESP", "Bullet trajectory", BulletTrajectory);
    ini.SetBoolValue("ESP", "Show Nearest Weapon(AR)", WeaponLine);
    ini.SetBoolValue("ESP", "Show grande location", GrenadeWarningESP);
    ini.SetBoolValue("ESP", "Show enemy team", PlayerTeamID);
    ini.SetBoolValue("ESP", "Show enemy id", PlayerID);
   

    ini.SetDoubleValue("ESP", "Bot color[0]", Settings::ESP::Color::Bot[0]);
    ini.SetDoubleValue("ESP", "Bot color[1]", Settings::ESP::Color::Bot[1]);
    ini.SetDoubleValue("ESP", "Bot color[2]", Settings::ESP::Color::Bot[2]);
    ini.SetDoubleValue("ESP", "Bot color[3]", Settings::ESP::Color::Bot[3]);
    
    ini.SetDoubleValue("ESP", "PlayerID color[0]", Settings::ESP::Color::PlayerID[0]);
    ini.SetDoubleValue("ESP", "PlayerID color[1]", Settings::ESP::Color::PlayerID[1]);
    ini.SetDoubleValue("ESP", "PlayerID color[2]", Settings::ESP::Color::PlayerID[2]);
    ini.SetDoubleValue("ESP", "PlayerID color[3]", Settings::ESP::Color::PlayerID[3]);

    ini.SetDoubleValue("ESP", "Box color[0]", Settings::ESP::Color::NoVisBox[0]);
    ini.SetDoubleValue("ESP", "Box color[1]", Settings::ESP::Color::NoVisBox[1]);
    ini.SetDoubleValue("ESP", "Box color[2]", Settings::ESP::Color::NoVisBox[2]);
    ini.SetDoubleValue("ESP", "Box color[3]", Settings::ESP::Color::NoVisBox[3]);

    ini.SetDoubleValue("ESP", "Visible bot color[0]", Settings::ESP::Color::VisibleBot[0]);
    ini.SetDoubleValue("ESP", "Visible bot color[1]", Settings::ESP::Color::VisibleBot[1]);
    ini.SetDoubleValue("ESP", "Visible bot color[2]", Settings::ESP::Color::VisibleBot[2]);
    ini.SetDoubleValue("ESP", "Visible bot color[3]", Settings::ESP::Color::VisibleBot[3]);

    ini.SetDoubleValue("ESP", "Aiming color[0]", Settings::ESP::Color::Aiming[0]);
    ini.SetDoubleValue("ESP", "Aiming color[1]", Settings::ESP::Color::Aiming[1]);
    ini.SetDoubleValue("ESP", "Aiming color[2]", Settings::ESP::Color::Aiming[2]);
    ini.SetDoubleValue("ESP", "Aiming color[3]", Settings::ESP::Color::Aiming[3]);

    ini.SetDoubleValue("ESP", "Silent view color[0]", Settings::ESP::Color::SilentView[0]);
    ini.SetDoubleValue("ESP", "Silent view color[1]", Settings::ESP::Color::SilentView[1]);
    ini.SetDoubleValue("ESP", "Silent view color[2]", Settings::ESP::Color::SilentView[2]);
    ini.SetDoubleValue("ESP", "Silent view color[3]", Settings::ESP::Color::SilentView[3]);

    ini.SetDoubleValue("ESP", "No visible color[0]", Settings::ESP::Color::NoVisible[0]);
    ini.SetDoubleValue("ESP", "No visible color[1]", Settings::ESP::Color::NoVisible[1]);
    ini.SetDoubleValue("ESP", "No visible color[2]", Settings::ESP::Color::NoVisible[2]);
    ini.SetDoubleValue("ESP", "No visible color[3]", Settings::ESP::Color::NoVisible[3]);

    ini.SetDoubleValue("ESP", "Visible color[0]", Settings::ESP::Color::Visible[0]);
    ini.SetDoubleValue("ESP", "Visible color[1]", Settings::ESP::Color::Visible[1]);
    ini.SetDoubleValue("ESP", "Visible color[2]", Settings::ESP::Color::Visible[2]);
    ini.SetDoubleValue("ESP", "Visible color[3]", Settings::ESP::Color::Visible[3]);

    ini.SetDoubleValue("ESP", "Invincible color[0]", Settings::ESP::Color::Invincible[0]);
    ini.SetDoubleValue("ESP", "Invincible color[1]", Settings::ESP::Color::Invincible[1]);
    ini.SetDoubleValue("ESP", "Invincible color[2]", Settings::ESP::Color::Invincible[2]);
    ini.SetDoubleValue("ESP", "Invincible color[3]", Settings::ESP::Color::Invincible[3]);

    ini.SetDoubleValue("ESP", "Aim line color[0]", Settings::ESP::Color::Aimline[0]);
    ini.SetDoubleValue("ESP", "Aim line color[1]", Settings::ESP::Color::Aimline[1]);
    ini.SetDoubleValue("ESP", "Aim line color[2]", Settings::ESP::Color::Aimline[2]);
    ini.SetDoubleValue("ESP", "Aim line color[3]", Settings::ESP::Color::Aimline[3]);

    ini.SetDoubleValue("ESP", "Fov color[0]", Settings::ESP::Color::Fov[0]);
    ini.SetDoubleValue("ESP", "Fov color[1]", Settings::ESP::Color::Fov[1]);
    ini.SetDoubleValue("ESP", "Fov color[2]", Settings::ESP::Color::Fov[2]);
    ini.SetDoubleValue("ESP", "Fov color[3]", Settings::ESP::Color::Fov[3]);

    ini.SetDoubleValue("ESP", "Bot name color[0]", Settings::ESP::Color::BotName[0]);
    ini.SetDoubleValue("ESP", "Bot name color[1]", Settings::ESP::Color::BotName[1]);
    ini.SetDoubleValue("ESP", "Bot name color[2]", Settings::ESP::Color::BotName[2]);
    ini.SetDoubleValue("ESP", "Bot name color[3]", Settings::ESP::Color::BotName[3]);

    ini.SetDoubleValue("ESP", "Player name color[0]", Settings::ESP::Color::PlayerName[0]);
    ini.SetDoubleValue("ESP", "Player name color[1]", Settings::ESP::Color::PlayerName[1]);
    ini.SetDoubleValue("ESP", "Player name color[2]", Settings::ESP::Color::PlayerName[2]);
    ini.SetDoubleValue("ESP", "Player name color[3]", Settings::ESP::Color::PlayerName[3]);

    ini.SetDoubleValue("ESP", "Count color[0]", Settings::ESP::Color::Count[0]);
    ini.SetDoubleValue("ESP", "Count color[1]", Settings::ESP::Color::Count[1]);
    ini.SetDoubleValue("ESP", "Count color[2]", Settings::ESP::Color::Count[2]);
    ini.SetDoubleValue("ESP", "Count color[3]", Settings::ESP::Color::Count[3]);
    
    ini.SetDoubleValue("ESP", "TeamID Color [0]", Settings::ESP::Color::TeamID[0]);
    ini.SetDoubleValue("ESP", "TeamID Color [1]", Settings::ESP::Color::TeamID[1]);
    ini.SetDoubleValue("ESP", "TeamID Color [2]", Settings::ESP::Color::TeamID[2]);
    ini.SetDoubleValue("ESP", "TeamID Color [3]", Settings::ESP::Color::TeamID[3]);
    
    ini.SetDoubleValue("ESP", "TextHealth Color [0]", Settings::ESP::Color::TextHealth[0]);
    ini.SetDoubleValue("ESP", "TextHealth Color [1]", Settings::ESP::Color::TextHealth[1]);
    ini.SetDoubleValue("ESP", "TextHealth Color [2]", Settings::ESP::Color::TextHealth[2]);
    ini.SetDoubleValue("ESP", "TextHealth Color [3]", Settings::ESP::Color::TextHealth[3]);
    
    ini.SetDoubleValue("ESP", "Distance color[0]", Settings::ESP::Color::Distance[0]);
    ini.SetDoubleValue("ESP", "Distance color[1]", Settings::ESP::Color::Distance[1]);
    ini.SetDoubleValue("ESP", "Distance color[2]", Settings::ESP::Color::Distance[2]);
    ini.SetDoubleValue("ESP", "Distance color[3]", Settings::ESP::Color::Distance[3]);

    ini.SetDoubleValue("ESP", "Weapon color[0]", Settings::ESP::Color::EnemyWeapon[0]);
    ini.SetDoubleValue("ESP", "Weapon color[1]", Settings::ESP::Color::EnemyWeapon[1]);
    ini.SetDoubleValue("ESP", "Weapon color[2]", Settings::ESP::Color::EnemyWeapon[2]);
    ini.SetDoubleValue("ESP", "Weapon color[3]", Settings::ESP::Color::EnemyWeapon[3]);

    ini.SetDoubleValue("ESP", "No Vis Knock[0]", Settings::ESP::Color::NoVisKnock[0]);
    ini.SetDoubleValue("ESP", "No Vis Knock[1]", Settings::ESP::Color::NoVisKnock[1]);
    ini.SetDoubleValue("ESP", "No Vis Knock[2]", Settings::ESP::Color::NoVisKnock[2]);
    ini.SetDoubleValue("ESP", "No Vis Knock[3]", Settings::ESP::Color::NoVisKnock[3]);

    ini.SetDoubleValue("ESP", "Vis knock color[0]", Settings::ESP::Color::VisKnock[0]);
    ini.SetDoubleValue("ESP", "Vis knock color[1]", Settings::ESP::Color::VisKnock[1]);
    ini.SetDoubleValue("ESP", "Vis knock color[2]", Settings::ESP::Color::VisKnock[2]);
    ini.SetDoubleValue("ESP", "Vis knock color[3]", Settings::ESP::Color::VisKnock[3]);
 
    ini.SetDoubleValue("ESP", "Health Style", HealthStyle);
    ini.SetDoubleValue("ESP", "Distance size", Settings::ESP::Size::Distance);
    ini.SetDoubleValue("ESP", "ID size", Settings::ESP::Size::PlayerID);
    ini.SetDoubleValue("ESP", "Aiming size", Settings::ESP::Size::Aiming);
    ini.SetDoubleValue("ESP", "Box size", Settings::ESP::Size::Box);
    ini.SetDoubleValue("ESP", "Weapon size", Settings::ESP::Size::EnemyWeapon);
    ini.SetDoubleValue("ESP", "Aim line size", Settings::ESP::Size::Aimline);
    ini.SetDoubleValue("ESP", "Fov size", Settings::ESP::Size::Fov);
    ini.SetDoubleValue("ESP", "Bot name size", Settings::ESP::Size::BotName);
    ini.SetDoubleValue("ESP", "Player name size", Settings::ESP::Size::PlayerName);
    ini.SetDoubleValue("ESP", "Line size", Settings::ESP::Size::Line);
    ini.SetDoubleValue("ESP", "Skeleton size", Settings::ESP::Size::Skeleton);
    ini.SetDoubleValue("ESP", "Update Tick Value", UpdateTickValue);
    ini.SetBoolValue("Aim", "Auto Fire", AutoFire);
    ini.SetBoolValue("Aim", "Vis Check", VisCheck);
    ini.SetBoolValue("Aim", "Ignore Knocked", IgnoreKnocked);
    ini.SetBoolValue("Aim", "Ignore Bot", IgnoreBot);
    ini.SetBoolValue("Aim", "Target Training Dummies", TargetTrainingDummies);
    ini.SetBoolValue("Aim", "Aim Enable", AimEnable);
    ini.SetBoolValue("Aim", "From Center Aim Line", FromCenterAimLine);
    ini.SetBoolValue("Aim", "Fix Fake Damage", FixFakeDamage);
    ini.SetBoolValue("Aim", "Bypass Fov Limit", BypassFovLimit);
    ini.SetBoolValue("Aim", "Aim Line", MethodAimLine);
    ini.SetBoolValue("Aim", "Aim Prediction", AimPrediction);
    ini.SetBoolValue("Aim", "Aim Humanize", AimHumanize);
    ini.SetLongValue("Aim", "Aim Dir Clamp Deg", AimDirClampDeg);
    ini.SetLongValue("Aim", "Silent Aim Max Dist M", SilentAimMaxDistM);
    ini.SetBoolValue("Aim", "AutoFire Burst", AutoFireBurst);
    ini.SetLongValue("Aim", "AutoFire Burst Rounds", AutoFireBurstRounds);
    ini.SetDoubleValue("Aim", "AutoFire Burst Pause", AutoFireBurstPause);
    ini.SetBoolValue("Aim", "Risk Cooldown", RiskCooldown);
    ini.SetBoolValue("Memory", "Weapon Safe Profile", WeaponSafeProfile);
    ini.SetBoolValue("Memory", "Safe Status HUD", SafeStatusHUD);
    ini.SetBoolValue("Memory", "Safe Mode", SafeMode);
    ini.SetDoubleValue("Aim", "Aim Z Postition", MethodAimPostitionZ);
    ini.SetDoubleValue("Aim", "Aim Mode", AimMode);
    ini.SetDoubleValue("Aim", "Camera Aim Smooth", CameraAimSmooth);
    ini.SetDoubleValue("Aim", "Camera Aim FOV", CameraAimFov);
    ini.SetLongValue("Aim", "Camera Bone Mode", CameraAimBoneMode);
    ini.SetBoolValue("Memory", "Auto Heal", AutoHeal);
    ini.SetLongValue("Memory", "Auto Heal HP", AutoHealThreshold);
    ini.SetBoolValue("Memory", "FTF", AutoSilentGodViewFake);
    ini.SetBoolValue("Memory", "Silent God View", AutoSilentGodView);
    ini.SetBoolValue("Memory", "Instant Hit", InstantHit);
    ini.SetBoolValue("Memory", "Fast Parachute", FastParachute);
    ini.SetBoolValue("Memory", "X Effect", XEffect);
    ini.SetLongValue("Memory", "X Effect Style", XEffectStyle);
    ini.SetLongValue("Memory", "Crosshair Style", CrosshairStyle);
    ini.SetBoolValue("Memory", "Universal Holo Camo", HoloCamo);
    ini.SetBoolValue("Memory", "Smart Loot", SmartLoot);
    ini.SetBoolValue("Memory", "Sticky Grenade", GrenadeAim);
    ini.SetBoolValue("Memory", "Rgb X Effect", RgbXEffect);
    ini.SetBoolValue("Memory", "Rgb Cross", RgbCross);
    ini.SetBoolValue("Memory", "Overlay Crosshair", OverlayCrosshair);
    ini.SetBoolValue("Memory", "Small Crosshair", SmallCrosshair);
    ini.SetBoolValue("Memory", "Show Damage", ShowDamage);
    ini.SetBoolValue("Memory", "Peek God", PeekGod);
    ini.SetBoolValue("Memory", "Touch God View", God.GodTouch);
    ini.SetBoolValue("Memory", "Ipad View", IpadView);
    ini.SetBoolValue("Memory", "Fast Swich", FastSwich);
    ini.SetBoolValue("Memory", "Fast Run", FastRun);
    ini.SetBoolValue("Memory", "Flash V1", FlashV1);
    ini.SetBoolValue("Memory", "Auto Speed Flash", AutoSpeedFlash);
    ini.SetDoubleValue("Memory", "Flash V1 Value", FlashV1Value);
    ini.SetBoolValue("Memory", "God View", GodView);
    ini.SetBoolValue("Memory", "No Recoil", NoRecoil);
    ini.SetBoolValue("Memory", "Fast Shoot", FastShoot);
    ini.SetBoolValue("Memory", "Player God View", PlayerGodView);
    ini.SetBoolValue("Memory", "Fast Scope", FastScope);
    ini.SetBoolValue("Memory", "Fast Car", FastCar);
    ini.SetBoolValue("Memory", "Auto Vehicle Recovery", AutoVehicleRecovery);
    ini.SetBoolValue("Memory", "Fly Car", FlyCar);
    ini.SetDoubleValue("Memory", "Fly Car Mode", FlyCarMode);
    ini.SetBoolValue("Memory", "Crosshair Controller", CrossController);
    ini.SetBoolValue("Memory", "Weapon Size", WeaponSize);
    ini.SetBoolValue("Memory", "Player Size", PlayerSize);
    ini.SetBoolValue("Memory", "Fly Player", FlyPlayer);
    ini.SetBoolValue("Memory", "Scope Fov", ScopeFov);
    ini.SetBoolValue("Memory", "No Spread", NoSpread);
    ini.SetBoolValue("Memory", "No Fog", NoFog);
    ini.SetBoolValue("Memory", "No Grass", NoGrass);
    ini.SetBoolValue("Memory", "No Smoke", NoSmoke);
    ini.SetBoolValue("Memory", "Unlock 120 FPS", Unlock120FPS);
    ini.SetBoolValue("Account", "Auto Guest Login", AutoGuestLogin);
    ini.SetBoolValue("Account", "Guest Skip Training", GuestSkipTraining);
    ini.SetBoolValue("Memory", "Black Sky", BlackSky);
    ini.SetBoolValue("Memory", "Spin Player", SpinPlayer);
    ini.SetBoolValue("Memory", "Slow Motion", SlowMotion);
    ini.SetDoubleValue("Memory", "Fpp View Value", FppViewValue);
    ini.SetDoubleValue("Memory", "Fast Car Value", FastCarValue);
    ini.SetDoubleValue("Memory", "Scope Fov Value", ScopeFovValue);
    ini.SetDoubleValue("Memory", "Weapon Size Value", WeaponSizeValue);
    ini.SetDoubleValue("Memory", "Fast Shoot Value", FastShootValue);
    ini.SetDoubleValue("Memory", "Fast Run Mode", FastRunMode);
    ini.SetDoubleValue("Memory", "Fast Run Value", FastRunValue);
    ini.SetDoubleValue("Memory", "X Effect Value", XEffectSizez);
    ini.SetDoubleValue("Memory", "Slow Mode", SlowMode);
    ini.SetDoubleValue("Memory", "Ipad View Value", IpadViewValue);
    ini.SetDoubleValue("Memory", "Instant Hit Value", InstantHitValue);
    ini.SetDoubleValue("Memory", "Fly Car Value", FlyCarValue);
    ini.SetDoubleValue("Memory", "Fly Player Value", FlyPlayerValue);
    ini.SetDoubleValue("Memory", "Spin Player Value", SpinPlayerValue);
    ini.SetDoubleValue("Memory", "Player Size Value", PlayerSizeValue);
    ini.SetDoubleValue("Memory", "Slow Motion Value", SlowMotionValue);
    ini.SaveFile(gg.c_str());
}

void LoadConfig()
{
    CSimpleIni ini;
    ini.SetUnicode();

    SI_Error rc = ini.LoadFile(gg.c_str());
    if (rc < 0)
    {
        // Load failed
    }
    PlayerLine = ini.GetBoolValue("ESP", "Draw enemy line", true);
    PlayerSkeleton = ini.GetBoolValue("ESP", "Show enemy skeleton", true);
    PlayerHealth = ini.GetBoolValue("ESP", "Show enemy health", true);
    PlayerDistance = ini.GetBoolValue("ESP", "Show enemy distance", true);
    PlayerName = ini.GetBoolValue("ESP", "Show enemy name", true);
    EnemyWeapon = ini.GetBoolValue("ESP", "Show enemy weapon", true);
    EnemyWeaponIcon = ini.GetBoolValue("ESP", "Show enemy weapon icon", true);
    PlayerBox = ini.GetBoolValue("ESP", "Show enemy box", true);
    BoxVisibilty = ini.GetBoolValue("ESP", "Box Visibilty", true);
    TotalEnemy = ini.GetBoolValue("ESP", "Show enemy count", true);
    HideESP = ini.GetBoolValue("ESP", "Hide ESP", false);
    PlayerTeamID = ini.GetBoolValue("ESP", "Show enemy team", true);
    PlayerID = ini.GetBoolValue("ESP", "Show enemy id", false);    
    EnemyisAimingAtYou = ini.GetBoolValue("ESP", "Draw enemy warning", true);
    BulletPosition = ini.GetBoolValue("ESP", "Show bullet position", false);
    EnemyAiming = ini.GetBoolValue("ESP", "Show enemy aiming", true);
    Alert360 = ini.GetBoolValue("ESP", "Draw enemy alert", true);
    GameInfo = ini.GetBoolValue("ESP", "Game Information", false);
    TextBorder = ini.GetBoolValue("ESP", "Text Border", true);
    WeaponLine = ini.GetBoolValue("ESP", "Show Nearest Weapon(AR)", false);
    CrateBoxESP = ini.GetBoolValue("ESP", "Show deadbox", false);
    CrateItemsESP = ini.GetBoolValue("ESP", "Show deadbox items", false);
    SafezoneESP = ini.GetBoolValue("ESP", "Show safezone", false);
    RedzoneESP = ini.GetBoolValue("ESP", "Show redzone", false);
    ItemsESP = ini.GetBoolValue("ESP", "Show items", false);
    VehicleESP = ini.GetBoolValue("ESP", "Show vehicle", false);
    PlayerArmor = ini.GetBoolValue("ESP", "Show armor", true);
    PlayerSpectator = ini.GetBoolValue("ESP", "Show Spectator", true);
    BulletTrajectory = ini.GetBoolValue("ESP", "Bullet trajectory", true);
    GrenadeWarningESP = ini.GetBoolValue("ESP", "Show grande location", false);
    HealthStyle = ini.GetDoubleValue("ESP", "Health Style", 1);
    AutoFire = ini.GetBoolValue("Aim", "Auto Fire", false);
    VisCheck = ini.GetBoolValue("Aim", "Vis Check", false);
    IgnoreKnocked = ini.GetBoolValue("Aim", "Ignore Knocked", false);
    IgnoreBot = ini.GetBoolValue("Aim", "Ignore Bot", false);
    TargetTrainingDummies = ini.GetBoolValue("Aim", "Target Training Dummies", true);
    MethodAimLine = ini.GetBoolValue("Aim", "Aim Line", false);
    AimPrediction = ini.GetBoolValue("Aim", "Aim Prediction", true);
    AimHumanize = ini.GetBoolValue("Aim", "Aim Humanize", true);
    AimDirClampDeg = (int)ini.GetLongValue("Aim", "Aim Dir Clamp Deg", 12);
    if (AimDirClampDeg < 3 || AimDirClampDeg > 45) AimDirClampDeg = 12;
    SilentAimMaxDistM = (int)ini.GetLongValue("Aim", "Silent Aim Max Dist M", 60);
    if (SilentAimMaxDistM < 0 || SilentAimMaxDistM > 300) SilentAimMaxDistM = 60;
    AutoFireBurst = ini.GetBoolValue("Aim", "AutoFire Burst", true);
    AutoFireBurstRounds = (int)ini.GetLongValue("Aim", "AutoFire Burst Rounds", 8);
    AutoFireBurstPause = (float)ini.GetDoubleValue("Aim", "AutoFire Burst Pause", 0.12f);
    RiskCooldown = ini.GetBoolValue("Aim", "Risk Cooldown", true);
    WeaponSafeProfile = ini.GetBoolValue("Memory", "Weapon Safe Profile", true);
    SafeStatusHUD = ini.GetBoolValue("Memory", "Safe Status HUD", false);
    SafeMode = ini.GetBoolValue("Memory", "Safe Mode", false);
    BypassFovLimit = ini.GetBoolValue("Aim", "Bypass Fov Limit", false);
    FixFakeDamage = ini.GetBoolValue("Aim", "Fix Fake Damage", false);
    FromCenterAimLine = ini.GetBoolValue("Aim", "From Center Aim Line", false);
    AimEnable = ini.GetBoolValue("Aim", "Aim Enable", false);
    AimMode = ini.GetDoubleValue("Aim", "Aim Mode", 0);
    UpdateTickValue = ini.GetDoubleValue("ESP", "UpdateTickValue", 100);
      
    Settings::ESP::Color::Bot[0] = ini.GetDoubleValue("ESP", "Bot color[0]", 1.0);
    Settings::ESP::Color::Bot[1] = ini.GetDoubleValue("ESP", "Bot color[1]", 0.0);
    Settings::ESP::Color::Bot[2] = ini.GetDoubleValue("ESP", "Bot color[2]", 1.0);
    Settings::ESP::Color::Bot[3] = ini.GetDoubleValue("ESP", "Bot color[3]", 1.0);
    
    Settings::ESP::Color::PlayerID[0] = ini.GetDoubleValue("ESP", "PlayerID color[0]", 1.0);
    Settings::ESP::Color::PlayerID[1] = ini.GetDoubleValue("ESP", "PlayerID color[1]", 0.0);
    Settings::ESP::Color::PlayerID[2] = ini.GetDoubleValue("ESP", "PlayerID color[2]", 1.0);
    Settings::ESP::Color::PlayerID[3] = ini.GetDoubleValue("ESP", "PlayerID color[3]", 1.0);


    Settings::ESP::Color::NoVisBox[0] = ini.GetDoubleValue("ESP", "Box color[0]", 1.0);
    Settings::ESP::Color::NoVisBox[1] = ini.GetDoubleValue("ESP", "Box color[1]", 1.0);
    Settings::ESP::Color::NoVisBox[2] = ini.GetDoubleValue("ESP", "Box color[2]", 1.0);
    Settings::ESP::Color::NoVisBox[3] = ini.GetDoubleValue("ESP", "Box color[3]", 1.0);
        
    Settings::ESP::Color::TextHealth[0] = ini.GetDoubleValue("ESP", "TextHealth color[0]", 1.0);
    Settings::ESP::Color::TextHealth[1] = ini.GetDoubleValue("ESP", "TextHealth color[1]", 1.0);
    Settings::ESP::Color::TextHealth[2] = ini.GetDoubleValue("ESP", "TextHealth color[2]", 1.0);
    Settings::ESP::Color::TextHealth[3] = ini.GetDoubleValue("ESP", "TextHealth color[3]", 1.0);

    Settings::ESP::Color::VisibleBot[0] = ini.GetDoubleValue("ESP", "Visible bot color[0]", 0.0);
    Settings::ESP::Color::VisibleBot[1] = ini.GetDoubleValue("ESP", "Visible bot color[1]", 1.0);
    Settings::ESP::Color::VisibleBot[2] = ini.GetDoubleValue("ESP", "Visible bot color[2]", 0.5);
    Settings::ESP::Color::VisibleBot[3] = ini.GetDoubleValue("ESP", "Visible bot color[3]", 1.0);
    
     Settings::ESP::Color::TeamID[0] = ini.GetDoubleValue("ESP", "TeamID Color [0]", 0.0);
    Settings::ESP::Color::TeamID[1] = ini.GetDoubleValue("ESP", "TeamID Color [1]", 1.0);
    Settings::ESP::Color::TeamID[2] = ini.GetDoubleValue("ESP", "TeamID Color [2]", 0.5);
    Settings::ESP::Color::TeamID[3] = ini.GetDoubleValue("ESP", "TeamID Color [3]", 1.0);

    Settings::ESP::Color::Aiming[0] = ini.GetDoubleValue("ESP", "Aiming color  [0]", 1.0);
    Settings::ESP::Color::Aiming[1] = ini.GetDoubleValue("ESP", "Aiming color  [1]", 0.0);
    Settings::ESP::Color::Aiming[2] = ini.GetDoubleValue("ESP", "Aiming color  [2]", 0.0);
    Settings::ESP::Color::Aiming[3] = ini.GetDoubleValue("ESP", "Aiming color  [3]", 1.0);

    Settings::ESP::Color::SilentView[0] = ini.GetDoubleValue("ESP", "Silent view color[0]", 0.0);
    Settings::ESP::Color::SilentView[1] = ini.GetDoubleValue("ESP", "Silent view color[1]", 1.0);
    Settings::ESP::Color::SilentView[2] = ini.GetDoubleValue("ESP", "Silent view color[2]", 1.0);
    Settings::ESP::Color::SilentView[3] = ini.GetDoubleValue("ESP", "Silent view color[3]", 1.0);

    Settings::ESP::Color::NoVisible[0] = ini.GetDoubleValue("ESP", "No visible color[0]", 1.0);
    Settings::ESP::Color::NoVisible[1] = ini.GetDoubleValue("ESP", "No visible color[1]", 0.0);
    Settings::ESP::Color::NoVisible[2] = ini.GetDoubleValue("ESP", "No visible color[2]", 0.0);
    Settings::ESP::Color::NoVisible[3] = ini.GetDoubleValue("ESP", "No visible color[3]", 1.0);

    Settings::ESP::Color::Visible[0] = ini.GetDoubleValue("ESP", "Visible color[0]", 0.0);
    Settings::ESP::Color::Visible[1] = ini.GetDoubleValue("ESP", "Visible color[1]", 1.0);
    Settings::ESP::Color::Visible[2] = ini.GetDoubleValue("ESP", "Visible color[2]", 0.0);
    Settings::ESP::Color::Visible[3] = ini.GetDoubleValue("ESP", "Visible color[3]", 1.0);

    Settings::ESP::Color::Invincible[0] = ini.GetDoubleValue("ESP", "Invincible color[0]", 1.0);
    Settings::ESP::Color::Invincible[1] = ini.GetDoubleValue("ESP", "Invincible color[1]", 1.0);
    Settings::ESP::Color::Invincible[2] = ini.GetDoubleValue("ESP", "Invincible color[2]", 0.0);
    Settings::ESP::Color::Invincible[3] = ini.GetDoubleValue("ESP", "Invincible color[3]", 1.0);

    Settings::ESP::Color::Aimline[0] = ini.GetDoubleValue("ESP", "Aim line color[0]", 1.0);
    Settings::ESP::Color::Aimline[1] = ini.GetDoubleValue("ESP", "Aim line color[1]", 1.0);
    Settings::ESP::Color::Aimline[2] = ini.GetDoubleValue("ESP", "Aim line color[2]", 1.0);
    Settings::ESP::Color::Aimline[3] = ini.GetDoubleValue("ESP", "Aim line color[3]", 1.0);

    Settings::ESP::Color::Fov[0] = ini.GetDoubleValue("ESP", "Fov color[0]", 1.0);
    Settings::ESP::Color::Fov[1] = ini.GetDoubleValue("ESP", "Fov color[1]", 0.0);
    Settings::ESP::Color::Fov[2] = ini.GetDoubleValue("ESP", "Fov color[2]", 0.0);
    Settings::ESP::Color::Fov[3] = ini.GetDoubleValue("ESP", "Fov color[3]", 1.0);

    Settings::ESP::Color::BotName[0] = ini.GetDoubleValue("ESP", "Bot name color[0]", 0.0);
    Settings::ESP::Color::BotName[1] = ini.GetDoubleValue("ESP", "Bot name color[1]", 0.7);
    Settings::ESP::Color::BotName[2] = ini.GetDoubleValue("ESP", "Bot name color[2]", 1.0);
    Settings::ESP::Color::BotName[3] = ini.GetDoubleValue("ESP", "Bot name color[3]", 1.0);

    Settings::ESP::Color::PlayerName[0] = ini.GetDoubleValue("ESP", "Player name color[0]", 1.0);
    Settings::ESP::Color::PlayerName[1] = ini.GetDoubleValue("ESP", "Player name color[1]", 1.0);
    Settings::ESP::Color::PlayerName[2] = ini.GetDoubleValue("ESP", "Player name color[2]", 0.0);
    Settings::ESP::Color::PlayerName[3] = ini.GetDoubleValue("ESP", "Player name color[3]", 1.0);

    Settings::ESP::Color::Distance[0] = ini.GetDoubleValue("ESP", "Distance color[0]", 1.0);
    Settings::ESP::Color::Distance[1] = ini.GetDoubleValue("ESP", "Distance color[1]", 1.0);
    Settings::ESP::Color::Distance[2] = ini.GetDoubleValue("ESP", "Distance color[2]", 1.0);
    Settings::ESP::Color::Distance[3] = ini.GetDoubleValue("ESP", "Distance color[3]", 1.0);
    
    Settings::ESP::Color::Count[0] = ini.GetDoubleValue("ESP", "Count color[0]", 0.0);
    Settings::ESP::Color::Count[1] = ini.GetDoubleValue("ESP", "Count color[1]", 1.0);
    Settings::ESP::Color::Count[2] = ini.GetDoubleValue("ESP", "Count color[2]", 0.0);
    Settings::ESP::Color::Count[3] = ini.GetDoubleValue("ESP", "Count color[3]", 1.0);

    Settings::ESP::Color::EnemyWeapon[0] = ini.GetDoubleValue("ESP", "Weapon color[0]", 1.0);
    Settings::ESP::Color::EnemyWeapon[1] = ini.GetDoubleValue("ESP", "Weapon color[1]", 1.0);
    Settings::ESP::Color::EnemyWeapon[2] = ini.GetDoubleValue("ESP", "Weapon color[2]", 0.0);
    Settings::ESP::Color::EnemyWeapon[3] = ini.GetDoubleValue("ESP", "Weapon color[3]", 1.0);

    Settings::ESP::Color::NoVisKnock[0] = ini.GetDoubleValue("ESP", "No Vis Knock[0]", 0.7);
    Settings::ESP::Color::NoVisKnock[1] = ini.GetDoubleValue("ESP", "No Vis Knock[1]", 0.7);
    Settings::ESP::Color::NoVisKnock[2] = ini.GetDoubleValue("ESP", "No Vis Knock[2]", 0.7);
    Settings::ESP::Color::NoVisKnock[3] = ini.GetDoubleValue("ESP", "No Vis Knock[3]", 1.0);

    Settings::ESP::Color::VisKnock[0] = ini.GetDoubleValue("ESP", "Vis knock color[0]", 1.0);
    Settings::ESP::Color::VisKnock[1] = ini.GetDoubleValue("ESP", "Vis knock color[1]", 1.0);
    Settings::ESP::Color::VisKnock[2] = ini.GetDoubleValue("ESP", "Vis knock color[2]", 1.0);
    Settings::ESP::Color::VisKnock[3] = ini.GetDoubleValue("ESP", "Vis knock color[3]", 1.0);

    Settings::ESP::Size::Fov = ini.GetDoubleValue("ESP", "Fov size", 1.000f);
    Settings::ESP::Size::Aimline = ini.GetDoubleValue("ESP", "Aim line size", 1.0f);
    Settings::ESP::Size::EnemyWeapon = ini.GetDoubleValue("ESP", "Weapon size", 14.0f);
    Settings::ESP::Size::PlayerID = ini.GetDoubleValue("ESP", "ID size", 14.0f);
    Settings::ESP::Size::Box = ini.GetDoubleValue("ESP", "Box size", 1.5f);
    Settings::ESP::Size::Aiming = ini.GetDoubleValue("ESP", "Aiming size", 15.0f);
    Settings::ESP::Size::Distance = ini.GetDoubleValue("ESP", "Distance size", 15.0f);
    Settings::ESP::Size::Skeleton = ini.GetDoubleValue("ESP", "Skeleton size", 1.0f);
    Settings::ESP::Size::Line = ini.GetDoubleValue("ESP", "Line size", 1.0f);
    Settings::ESP::Size::PlayerName = ini.GetDoubleValue("ESP", "Player name size", 14.0f);
    Settings::ESP::Size::BotName = ini.GetDoubleValue("ESP", "Bot name size", 15.0f);
    MethodAimPostitionZ = ini.GetDoubleValue("Aim", "Aim Z Postition", 0.f);
    CameraAimSmooth = (float)ini.GetDoubleValue("Aim", "Camera Aim Smooth", 4.5f);
    CameraAimFov = (float)ini.GetDoubleValue("Aim", "Camera Aim FOV", 16.0f);
    CameraAimBoneMode = (int)ini.GetLongValue("Aim", "Camera Bone Mode", 0);
    AutoHeal = ini.GetBoolValue("Memory", "Auto Heal", false);
    AutoHealThreshold = (int)ini.GetLongValue("Memory", "Auto Heal HP", 45);
    AutoSilentGodViewFake = false;
    AutoSilentGodView = false;
    FastShoot = ini.GetBoolValue("Memory", "Fast Shoot", false);
    NoRecoil = ini.GetBoolValue("Memory", "No Recoil", false);
    GodView = ini.GetBoolValue("Memory", "God View", false);
    PlayerGodView = false;
    God.GodTouch = false;
    FastRun = ini.GetBoolValue("Memory", "Fast Run", false);
    FlashV1 = false;
    FlashV1Value = 0.085f;
    AutoSpeedFlash = ini.GetBoolValue("Memory", "Auto Speed Flash", false);
    FastSwich = ini.GetBoolValue("Memory", "Fast Swich", false);
    IpadView = ini.GetBoolValue("Memory", "Ipad View", false);
    PeekGod = false;
    ShowDamage = ini.GetBoolValue("Memory", "Show Damage", false);
    RgbCross = ini.GetBoolValue("Memory", "Rgb Cross", false);
    OverlayCrosshair = ini.GetBoolValue("Memory", "Overlay Crosshair", false);
    SmallCrosshair = ini.GetBoolValue("Memory", "Small Crosshair", false);
    RgbXEffect = ini.GetBoolValue("Memory", "Rgb X Effect", false);
    XEffect = ini.GetBoolValue("Memory", "X Effect", false);
    XEffectStyle = (int)ini.GetLongValue("Memory", "X Effect Style", 0);
    HoloCamo = ini.GetBoolValue("Memory", "Universal Holo Camo", false);
    SmartLoot = ini.GetBoolValue("Memory", "Smart Loot", false);
    GrenadeAim = ini.GetBoolValue("Memory", "Sticky Grenade", false);
    FastParachute = ini.GetBoolValue("Memory", "Fast Parachute", false);
    InstantHit = ini.GetBoolValue("Memory", "Instant Hit", false);
    CrossController = ini.GetBoolValue("Memory", "Crosshair Controller", false);
    CrosshairStyle = (int)ini.GetLongValue("Memory", "Crosshair Style", 0);
    if (CrosshairStyle < 0 || CrosshairStyle > 3) CrosshairStyle = 0;
    FlyCar = ini.GetBoolValue("Memory", "Fly Car", false);
    FlyCarMode = ini.GetDoubleValue("Memory", "Fly Car Mode", 0);
    FastCar = ini.GetBoolValue("Memory", "Fast Car", false);
    AutoVehicleRecovery = ini.GetBoolValue("Memory", "Auto Vehicle Recovery", true);
    WeaponSize = ini.GetBoolValue("Memory", "Weapon Size", false);
    SlowMotion = ini.GetBoolValue("Memory", "Slow Motion", false);
    PlayerSize = ini.GetBoolValue("Memory", "Player Size", false);
    FlyPlayer = ini.GetBoolValue("Memory", "Fly Player", false);
    FastScope = ini.GetBoolValue("Memory", "Fast Scope", false);
    ScopeFov = ini.GetBoolValue("Memory", "Scope Fov", false);
    NoSpread = ini.GetBoolValue("Memory", "No Spread", false);
    BlackSky = ini.GetBoolValue("Memory", "Black Sky", false);
    NoGrass = ini.GetBoolValue("Memory", "No Grass", false);
    NoFog = ini.GetBoolValue("Memory", "No Fog", false);
    NoSmoke = ini.GetBoolValue("Memory", "No Smoke", false);
    Unlock120FPS = ini.GetBoolValue("Memory", "Unlock 120 FPS", false);
    // Fix #74: Guest login is ALWAYS default ON — ignore saved false so a stale
    // config can never leave the account on a third-party login screen.
    AutoGuestLogin = true;
    GuestSkipTraining = true;
    SpinPlayer = ini.GetBoolValue("Memory", "Spin Player", false);
    SpinPlayerValue = ini.GetDoubleValue("Memory", "Spin Player Value", 25);
    SlowMotionValue = ini.GetDoubleValue("Memory", "Slow Motion Value", 0.450f);
    SlowMode = ini.GetDoubleValue("Memory", "Slow Mode", 0);
    FastRunMode = ini.GetDoubleValue("Memory", "Fast Run Mode", 0);
    FastRunValue = ini.GetDoubleValue("Memory", "Fast Run Value", 1.500f);
    XEffectSizez = ini.GetDoubleValue("Memory", "X Effect Value", 60);
    IpadViewValue = ini.GetDoubleValue("Memory", "Ipad View Value", 115);
    InstantHitValue = ini.GetDoubleValue("Memory", "Instant Hit Value", 3000);
    FppViewValue = ini.GetDoubleValue("Memory", "Fpp View Value", 103);
    FastShootValue = ini.GetDoubleValue("Memory", "Fast Shoot Value", 35);
    FastCarValue = ini.GetDoubleValue("Memory", "Fast Car Value", 1800);
    ScopeFovValue = ini.GetDoubleValue("Memory", "Scope Fov Value", 95);
    WeaponSizeValue = ini.GetDoubleValue("Memory", "Weapon Size Value", 1.000f);
    PlayerSizeValue = ini.GetDoubleValue("Memory", "Player Size Value", 1.000f);
    FlyPlayerValue = ini.GetDoubleValue("Memory", "Fly Player Value", -0.500f);
    FlyCarValue = ini.GetDoubleValue("Memory", "Fly Car Value", 1500);
   
}

void UnloadConfig()
{

    CSimpleIni ini;
    ini.SetUnicode();

    PlayerLine = true;
    PlayerSkeleton = true;
    PlayerHealth = true;
    PlayerDistance = true;
    PlayerName = true;
    TotalEnemy = true;
    HideESP = false;
    PlayerBox = true;
    BoxVisibilty = true;
    EnemyisAimingAtYou = true;
    EnemyAiming = true;
    EnemyWeapon = true;
    EnemyWeaponIcon = true;
    BulletPosition = false;
    Alert360 = true;
    GameInfo = false;
    CrateBoxESP = false;
    CrateItemsESP = false;
    RedzoneESP = false;
    VehicleESP = false;
    GrenadeWarningESP = false;
    PlayerID = false;
    PlayerArmor = true;
    PlayerSpectator = true;
    BulletTrajectory = true;
    SafezoneESP = false;
    ItemsESP = false;
    AimEnable = false;
    AutoFire = false;
    VisCheck = false;
    IgnoreKnocked = false;
    IgnoreBot = false;
    TargetTrainingDummies = true;
    MethodAimLine = false;
    BypassFovLimit = false;
    FixFakeDamage = false;
    WeaponLine = false;
    FromCenterAimLine = false;
    MethodAimPostitionZ = 0.f;
    AimPrediction = true;
    AimHumanize = true;
    AimDirClampDeg = 12;
    SilentAimMaxDistM = 60;
    AutoFireBurst = true;
    AutoFireBurstRounds = 8;
    AutoFireBurstPause = 0.12f;
    RiskCooldown = true;
    WeaponSafeProfile = true;
    SafeStatusHUD = false;
    SafeMode = false;
    CameraAimSmooth = 4.5f;
    CameraAimFov = 16.0f;
    CameraAimBoneMode = 0;
    AutoHeal = false;
    AutoHealThreshold = 45;
    AimMode = 0.f;
    AutoSilentGodViewFake = false;
    AutoSilentGodView = false;
    CrosshairStyle = 0;
    InstantHit = false;
    FastParachute = false;
    XEffect = false;
    HoloCamo = false;
    SmartLoot = false;
    GrenadeAim = false;
    HeadRandom = true;
    BodyRandom = true;
    RgbXEffect = false;
    RgbCross = false;
    ShowDamage = false;
    PeekGod = false;
    God.GodTouch= false;
    IpadView = false;
    FastSwich = false;
    FastRun = false;
    FlashV1 = false;
    FlashV1Value = 0.085f;
    AutoSpeedFlash = false;
    GodView = false;
    BlackSky = false;
    NoGrass = false;
    NoFog = false;
    NoSmoke = false;
    SlowMotion = false;
    NoRecoil = false;
    FastShoot = false;
    PlayerGodView = false;
    PlayerSize = false;
    CrossController = false;
    SmallCrosshair = false;
    OverlayCrosshair = false;
    FastCar = false;
    AutoVehicleRecovery = true;
    FlyCar = false;
    FlyPlayer = false;
    WeaponSize = false;
    FastScope = false;
    ScopeFov = false;
    NoSpread = false;
    Unlock120FPS = false;
    SpinPlayer = false;
    AutoGuestLogin = true;
    GuestSkipTraining = true;
    InstantHitValue = 3000;
    IpadViewValue = 115;
    XEffectSizez = 60;
    XEffectStyle = 0;
    FastRunMode = 0;
    FastRunValue = 1.500f;
    FastShootValue = 35;
    FppViewValue = 103;
    ScopeFovValue = 95;
    FastCarValue = 1800;
    WeaponSizeValue = 1.000f;
    SpinPlayerValue = 25;
    FlyCarValue = 1500;
    FlyCarMode = 0;
    SlowMotionValue = 0.450f;
    FlyPlayerValue = -0.500f;
    PlayerSizeValue = 1.000f;
    TextBorder = true;
}
