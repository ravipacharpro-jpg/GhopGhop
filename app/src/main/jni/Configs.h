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
    ini.SetBoolValue("ESP", "Show enemy box", PlayerBox);
    ini.SetBoolValue("ESP", "Box Visibilty", BoxVisibilty);
    ini.SetBoolValue("ESP", "Show enemy count", TotalEnemy);
    ini.SetBoolValue("ESP", "Draw enemy warning", EnemyisAimingAtYou);
    ini.SetBoolValue("ESP", "Show enemy aiming", EnemyAiming);
    ini.SetBoolValue("ESP", "Show bullet position", BulletPosition);
    ini.SetBoolValue("ESP", "Draw enemy alert", Alert360);
    ini.SetBoolValue("ESP", "Game Information", GameInfo);
    ini.SetBoolValue("ESP", "Text Border", TextBorder);
    ini.SetBoolValue("ESP", "Show redzone", RedzoneESP);
    ini.SetBoolValue("ESP", "Show deadbox", CrateBoxESP);
    ini.SetBoolValue("ESP", "Show safezone", SafezoneESP);
    ini.SetBoolValue("ESP", "Show items", ItemsESP);
    ini.SetBoolValue("ESP", "Show vehicle", VehicleESP);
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
 
    ini.SetDoubleValue("ESP", "Count Style", CountStyle);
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
    ini.SetBoolValue("Aim", "Bullet Track", BulletTrackEnable);
    ini.SetBoolValue("Aim", "Safe Silent", SafeSilentAimEnable);
    ini.SetBoolValue("Aim", "Aimbot", AimbotEnable);
    ini.SetBoolValue("Aim", "Auto Fire", AutoFire);
    ini.SetBoolValue("Aim", "Vis Check", VisCheck);
    ini.SetBoolValue("Aim", "Ignore Knocked", IgnoreKnocked);
    ini.SetBoolValue("Aim", "Ignore Bot", IgnoreBot);
    ini.SetBoolValue("Aim", "Target Training Dummies", TargetTrainingDummies);
    ini.SetBoolValue("Aim", "Silent Fake Fix", SilentAimFix);
    ini.SetBoolValue("Aim", "Aim Enable", AimEnable);
    ini.SetBoolValue("Aim", "From Center Aim Line", FromCenterAimLine);
    ini.SetBoolValue("Aim", "Fix Fake Damage", FixFakeDamage);
    ini.SetBoolValue("Aim", "Bypass Fov Limit", BypassFovLimit);
    ini.SetBoolValue("Aim", "Aim Line", MethodAimLine);
    ini.SetDoubleValue("Aim", "Aim Z Postition", MethodAimPostitionZ);
    ini.SetDoubleValue("Aim", "Aim Mode", AimMode);
    ini.SetDoubleValue("Aim", "Camera Aim Smooth", CameraAimSmooth);
    ini.SetBoolValue("Memory", "FTF", AutoSilentGodViewFake);
    ini.SetBoolValue("Memory", "Silent God View", AutoSilentGodView);
    ini.SetBoolValue("Memory", "Mod Skins", ModSkin);
    ini.SetBoolValue("Memory", "Magic Bullet", MagicBullet);
    ini.SetBoolValue("Memory", "Instant Hit", InstantHit);
    ini.SetBoolValue("Memory", "Fast Parachute", FastParachute);
    ini.SetBoolValue("Memory", "X Effect", XEffect);
    ini.SetBoolValue("Memory", "Rgb X Effect", RgbXEffect);
    ini.SetBoolValue("Memory", "Rgb Cross", RgbCross);
    ini.SetBoolValue("Memory", "Show Damage", ShowDamage);
    ini.SetBoolValue("Memory", "Peek God", PeekGod);
    ini.SetBoolValue("Memory", "Touch God View", God.GodTouch);
    ini.SetBoolValue("Memory", "Ipad View", IpadView);
    ini.SetBoolValue("Memory", "Fast Swich", FastSwich);
    ini.SetBoolValue("Memory", "Fast Run", KnockSpeed);
    ini.SetBoolValue("Memory", "Fast Run V2", FastRunV2);
    ini.SetBoolValue("Memory", "Fast Run V3", FastRunV3);
    ini.SetBoolValue("Memory", "Fast Run V4", FastRunV4);
    ini.SetBoolValue("Memory", "Fast Run V5", FastRunV5);   
    ini.SetBoolValue("Memory", "God View", GodView);
    ini.SetBoolValue("Memory", "No Recoil", NoRecoil);
    ini.SetBoolValue("Memory", "Fast Shoot", FastShoot);
    ini.SetBoolValue("Memory", "Player God View", PlayerGodView);
    ini.SetBoolValue("Memory", "Fast Scope", FastScope);
    ini.SetBoolValue("Memory", "Fast Car", FastCar);
    ini.SetBoolValue("Memory", "Fly Car", FlyCar);
    ini.SetBoolValue("Memory", "Crosshair Controller", CrossController);
    ini.SetBoolValue("Memory", "Weapon Size", WeaponSize);
    ini.SetBoolValue("Memory", "Player Size", PlayerSize);
    ini.SetBoolValue("Memory", "Fly Player", FlyPlayer);
    ini.SetBoolValue("Memory", "Scope Fov", ScopeFov);
    ini.SetBoolValue("Memory", "No Spread", NoSpread);
    ini.SetBoolValue("Memory", "No Fog", NoFog);
    ini.SetBoolValue("Memory", "No Grass", NoGrass);
    ini.SetBoolValue("Memory", "Black Sky", BlackSky);
    ini.SetBoolValue("Memory", "Spin Player", SpinPlayer);   
    ini.SetBoolValue("Memory", "Slow Motion", SlowMotion);   
    ini.SetBoolValue("Memory", "Disable Memory Checks", DisableMemoryChecks);
    ini.SetDoubleValue("Memory", "Fpp View Value", FppViewValue);
    ini.SetDoubleValue("Memory", "Fast Car Value", FastCarValue);
    ini.SetDoubleValue("Memory", "Scope Fov Value", ScopeFovValue);
    ini.SetDoubleValue("Memory", "Weapon Size Value", WeaponSizeValue);
    ini.SetDoubleValue("Memory", "Fast Shoot Value", FastShootValue);
    ini.SetDoubleValue("Memory", "Fast Run V5 Value", FastRunV5Value);
    ini.SetDoubleValue("Memory", "Fast Run V5 Value 2", FastRunV5Value2);
    ini.SetDoubleValue("Memory", "Fast Run V3 Value", FastRunV3Value);   
    ini.SetDoubleValue("Memory", "Fast Run V2 Mode", FastRunV2Mode);   
    ini.SetDoubleValue("Memory", "Fast Run V3 Mode", FastRunV3Mode);  
    ini.SetDoubleValue("Memory", "Fast Run V5 Mode", FastRunV5Mode);  
    ini.SetDoubleValue("Memory", "Fast Run V4 Value", FastRunV4Value);   
    ini.SetDoubleValue("Memory", "Fast Run V4 Value 2", FastRunV4Value2);
    ini.SetDoubleValue("Memory", "Fast Run Value", KnockSpeedValue);
    ini.SetDoubleValue("Memory", "X Effect Value", XEffectSizez);
    ini.SetDoubleValue("Memory", "Slow Mode", SlowMode);
    ini.SetDoubleValue("Memory", "Ipad View Value", IpadViewValue);
    ini.SetDoubleValue("Memory", "Instant Hit Value", InstantHitValue);
    ini.SetDoubleValue("Memory", "Fly Car Value", FlyPlayerValue);
    ini.SetDoubleValue("Memory", "Magic Bullet Value", MagicValue);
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
    PlayerBox = ini.GetBoolValue("ESP", "Show enemy box", true);
    BoxVisibilty = ini.GetBoolValue("ESP", "Box Visibilty", true);
    TotalEnemy = ini.GetBoolValue("ESP", "Show enemy count", true);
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
    SafezoneESP = ini.GetBoolValue("ESP", "Show safezone", false);
    RedzoneESP = ini.GetBoolValue("ESP", "Show redzone", false);
    ItemsESP = ini.GetBoolValue("ESP", "Show items", false);
    VehicleESP = ini.GetBoolValue("ESP", "Show vehicle", false);
    GrenadeWarningESP = ini.GetBoolValue("ESP", "Show grande location", false);
    CountStyle = ini.GetDoubleValue("ESP", "Count Style", 1);
    HealthStyle = ini.GetDoubleValue("ESP", "Health Style", 1);
    BulletTrackEnable = ini.GetBoolValue("Aim", "Bullet Track", false);
    SafeSilentAimEnable = ini.GetBoolValue("Aim", "Safe Silent", false);
    AimbotEnable = ini.GetBoolValue("Aim", "Aimbot", false);
    AutoFire = ini.GetBoolValue("Aim", "Auto Fire", false);
    VisCheck = ini.GetBoolValue("Aim", "Vis Check", false);
    IgnoreKnocked = ini.GetBoolValue("Aim", "Ignore Knocked", false);
    IgnoreBot = ini.GetBoolValue("Aim", "Ignore Bot", false);
    TargetTrainingDummies = ini.GetBoolValue("Aim", "Target Training Dummies", true);
    SilentAimFix = ini.GetBoolValue("Aim", "Silent Fake Fix", false);
    MethodAimLine = ini.GetBoolValue("Aim", "Aim Line", false);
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
    Settings::ESP::Size::Box = ini.GetDoubleValue("ESP", "Box size", 0.005f);
    Settings::ESP::Size::Aiming = ini.GetDoubleValue("ESP", "Aiming size", 15.0f);
    Settings::ESP::Size::Distance = ini.GetDoubleValue("ESP", "Distance size", 15.0f);
    Settings::ESP::Size::Skeleton = ini.GetDoubleValue("ESP", "Skeleton size", 1.0f);
    Settings::ESP::Size::Line = ini.GetDoubleValue("ESP", "Line size", 1.0f);
    Settings::ESP::Size::PlayerName = ini.GetDoubleValue("ESP", "Player name size", 14.0f);
    Settings::ESP::Size::BotName = ini.GetDoubleValue("ESP", "Bot name size", 15.0f);
    MethodAimPostitionZ = ini.GetDoubleValue("Aim", "Aim Z Postition", 0.f);
    CameraAimSmooth = (float)ini.GetDoubleValue("Aim", "Camera Aim Smooth", 3.0f);
    AutoSilentGodViewFake = ini.GetBoolValue("Memory", "FTF", false);
    AutoSilentGodView = ini.GetBoolValue("Memory", "Silent God View", false);
    PlayerGodView = ini.GetBoolValue("Memory", "Player God View", false);
    ModSkin = ini.GetBoolValue("Memory", "Mod Skins", false);
    FastShoot = ini.GetBoolValue("Memory", "Fast Shoot", false);
    NoRecoil = ini.GetBoolValue("Memory", "No Recoil", false);
    GodView = ini.GetBoolValue("Memory", "God View", false);
    God.GodTouch = ini.GetBoolValue("Memory", "Touch God View", false);
    FastRunV2 = ini.GetBoolValue("Memory", "Fast Run V2", false);
    FastRunV3 = ini.GetBoolValue("Memory", "Fast Run V3", false);
    FastRunV4 = ini.GetBoolValue("Memory", "Fast Run V4", false);
    FastRunV5 = ini.GetBoolValue("Memory", "Fast Run V5", false);
    KnockSpeed = ini.GetBoolValue("Memory", "Fast Run", false);
    FastSwich = ini.GetBoolValue("Memory", "Fast Swich", false);
    IpadView = ini.GetBoolValue("Memory", "Ipad View", false);
    PeekGod = ini.GetBoolValue("Memory", "Peek God", false);
    ShowDamage = ini.GetBoolValue("Memory", "Show Damage", false);
    RgbCross = ini.GetBoolValue("Memory", "Rgb Cross", false);
    RgbXEffect = ini.GetBoolValue("Memory", "Rgb X Effect", false);
    XEffect = ini.GetBoolValue("Memory", "X Effect", false);
    FastParachute = ini.GetBoolValue("Memory", "Fast Parachute", false);
    InstantHit = ini.GetBoolValue("Memory", "Instant Hit", false);
    MagicBullet = ini.GetBoolValue("Memory", "Magic Bullet", false);
    CrossController = ini.GetBoolValue("Memory", "Crosshair Controller", false);
    FlyCar = ini.GetBoolValue("Memory", "Fly Car", false);
    FastCar = ini.GetBoolValue("Memory", "Fast Car", false);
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
    DisableMemoryChecks = ini.GetBoolValue("Memory", "Disable Memory Checks", false);
    SpinPlayer = ini.GetBoolValue("Memory", "Spin Player", false);
    SpinPlayerValue = ini.GetDoubleValue("Memory", "Spin Player Value", 360.f);
    SlowMotionValue = ini.GetDoubleValue("Memory", "Slow Motion Value", 1.000f);
    FastRunV5Value = ini.GetDoubleValue("Memory", "Fast Run V5 Value", 0.00f);
    FastRunV5Value2 = ini.GetDoubleValue("Memory", "Fast Run V5 Value 2", 25.725f);
    FastRunV3Value = ini.GetDoubleValue("Memory", "Fast Run V3 Value", 1.000f);
    SlowMode = ini.GetDoubleValue("Memory", "Slow Mode", 1);
    FastRunV4Value = ini.GetDoubleValue("Memory", "Fast Run V4 Value", 0.100f);
    FastRunV4Value2 = ini.GetDoubleValue("Memory", "Fast Run V4 Value 2", 23.100f);
    FastRunV2Mode = ini.GetDoubleValue("Memory", "Fast Run V2 Mode", 1);
    FastRunV3Mode = ini.GetDoubleValue("Memory", "Fast Run V3 Mode", 1);
    FastRunV5Mode = ini.GetDoubleValue("Memory", "Fast Run V5 Mode", 1);
    KnockSpeedValue = ini.GetDoubleValue("Memory", "Fast Run Value", 1.f);
    XEffectSizez = ini.GetDoubleValue("Memory", "X Effect Value", 1.f);
    IpadViewValue = ini.GetDoubleValue("Memory", "Ipad View Value", 90.f);
    InstantHitValue = ini.GetDoubleValue("Memory", "Instant Hit Value", 1.f);
    MagicValue = ini.GetDoubleValue("Memory", "Magic Bullet Value", 50.f);
    FppViewValue = ini.GetDoubleValue("Memory", "Fpp View Value", 103.f);
    FastShootValue = ini.GetDoubleValue("Memory", "Fast Shoot Value", 0.f);
    FastCarValue = ini.GetDoubleValue("Memory", "Fast Car Value", 1.f);
    ScopeFovValue = ini.GetDoubleValue("Memory", "Scope Fov Value", 40.f);
    WeaponSizeValue = ini.GetDoubleValue("Memory", "Weapon Size Value", 1.000f);
    PlayerSizeValue = ini.GetDoubleValue("Memory", "Player Size Value", 1.000f);
    FlyPlayerValue = ini.GetDoubleValue("Memory", "Fly Player Value", 1.f);
    FlyCarValue = ini.GetDoubleValue("Memory", "Fly Car Value", 1.f);
   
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
    PlayerBox = true;
    BoxVisibilty = true;
    EnemyisAimingAtYou = true;
    EnemyAiming = true;
    EnemyWeapon = true;
    BulletPosition = false;
    Alert360 = true;
    GameInfo = false;
    CrateBoxESP = false;
    RedzoneESP = false;
    VehicleESP = false;
    GrenadeWarningESP = false;
    PlayerID = false;
    SafezoneESP = false;
    ItemsESP = false;
    BulletTrackEnable = false;
    SafeSilentAimEnable = false;
    AimEnable = false;
    AimbotEnable = false;
    AutoFire = false;
    VisCheck = false;
    IgnoreKnocked = false;
    IgnoreBot = false;
    TargetTrainingDummies = true;
    SilentAimFix = false;
    MethodAimLine = false;
    BypassFovLimit = false;
    FixFakeDamage = false;
    WeaponLine = false;
    FromCenterAimLine = false;
    CountStyle = 1;
    MethodAimPostitionZ = 0.f;
    CameraAimSmooth = 3.0f;
    AimMode = 0.f;
    AutoSilentGodViewFake = false;
    AutoSilentGodView = false;
    MagicBullet = false;
    InstantHit = false;
    FastParachute = false;
    XEffect = false;
    RgbXEffect = false;
    RgbCross = false;
    ShowDamage = false;
    PlayerFlash = false;
    PeekGod = false;
    God.GodTouch= false;
    FlashCamel = false;
    IpadView = false;
    FastSwich = false;
    KnockSpeed = false;
    FastRunV2 = false;
    FastRunV3 = false;
    FastRunV4 = false;
    FastRunV5 = false;
    GodView = false;
    BlackSky = false;
    NoGrass = false;
    NoFog = false;
    SlowMotion = false;
    NoRecoil = false;
    FastShoot = false;
    PlayerGodView = false;
    PlayerSize = false;
    CrossController = false;
    FastCar = false;
    FlyCar = false;
    FlyPlayer = false;
    DisableMemoryChecks = false;
    WeaponSize = false;
    FastScope = false;
    ScopeFov = false;
    NoSpread = false;
    SpinPlayer = false;
    MagicValue = 50.f;
    InstantHitValue = 1.f;
    IpadViewValue = 90.f;
    XEffectSizez = 1.f;
    KnockSpeedValue = 1.f;
    FastRunV2Mode = 1;
    FastRunV3Mode = 1;
    FastRunV5Mode = 1;
    FastRunV5Value = 0.000f;
    FastRunV5Value2 = 25.725f;
    FastShootValue = 0.100f;
    FastRunV4Value = 0.100f;
    FastRunV4Value2 = 23.100f;
    FastRunV2Value;
    FastRunV3Value = 1.000f;
    FppViewValue = 103.f;
    ScopeFovValue = 40.f;
    FastCarValue = 100.f;
    WeaponSizeValue = 1.000f;
    SpinPlayerValue = 360.f;
    FlyCarValue = 1.f;
    SlowMotionValue = 1.000f;
    FlyPlayerValue = 1.f;
    PlayerSizeValue = 1.000f;
    ModSkin = false;
    TextBorder = true;
}
