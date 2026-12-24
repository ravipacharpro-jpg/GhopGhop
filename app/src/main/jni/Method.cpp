#include "VOIDAdmin/Includes.h"

#ifndef SettingX
#define SettingX

bool PlayerLine = true;
bool PlayerSkeleton = true;
bool PlayerHealth = true;
bool PlayerDistance = true;
bool ChickenSkeleton = true;
bool PlayerName = true;
bool PlayerTeamID = true;
bool TotalEnemy = true;
bool HideESP = false;
int g_IslandEnemies = 0;
int g_IslandBots = 0;
SDK::ASTExtraPlayerCharacter *g_IslandLocalPlayer = nullptr;
float g_IslandAnchorX = 0.0f;
float g_IslandAnchorY = 54.0f;
bool PlayerBox = true;
bool BoxVisibilty = true;
bool EnemyisAimingAtYou = true;
bool EnemyAiming = true;
bool EnemyWeapon = true;
bool BulletPosition = false;
bool Alert360 = true;
bool GameInfo = false;
bool WinMessageBox = true;
bool RedzoneESP = false;
bool SafezoneESP = false;
bool CrateBoxESP = false;
bool CrateItemsESP = false;
bool ItemsESP = false;
bool VehicleESP = false;
bool WeaponLine = false;
bool GrenadeWarningESP = false;
bool PlayerID = false;
bool PlayerArmor = true;
bool PlayerSpectator = true;
bool BulletTrajectory = true;
int UpdateTickValue = 100;
int language = 0;
int CountStyle = 1;
int HealthStyle = 0;
bool onetimes;
// Aim
bool AimEnable;
int AimMode = 0;
int AimPozMode = 1;
bool FromCenterAimLine;
bool AimPrediction;
int DistanceLimit = 50.f;
int AimFovValue;
bool BulletTrackEnable;
bool SafeSilentAimEnable;
bool AimbotEnable;
bool AimFov;
bool AutoFire;
bool AutoFireModules;
bool VisCheck;
bool AimDistance;
bool BypassFovLimit;
bool FixFakeDamage;
bool IgnoreKnocked;
bool IgnoreBot;
bool SilentAimFix;
bool MethodAimLine = false;
bool TargetTrainingDummies = true;
// Aim Value
int MethodAimPostitionZ = 0.f;
float CameraAimSmooth = 4.5f;
float CameraAimFov = 16.0f;
int CameraAimBoneMode = 0;
bool AutoHeal = false;
int AutoHealThreshold = 45;
// Sgv
bool AutoSilentGodViewFake;
bool AutoSilentGodView;
// Memory
bool MagicBullet;
bool InstantHit;
bool FastParachute;
bool XEffect;
bool AutoSpeedFlash;
bool RgbXEffect;
bool RgbCross;
bool ShowDamage;
bool PlayerFlash;
bool LongJump;
bool PeekGod;
bool FlashCamel;
bool IpadView = false;
bool FastSwich;
bool FastRun = false;
bool FlashV1 = false;
float FlashV1Value = 0.085f;
bool GodView;
bool NoRecoil;
bool FastShoot;
bool NoFog;
bool NoGrass;
bool NoSmoke = false;
bool BlackSky;
bool PlayerGodView;
bool PlayerSize;
bool CrossController;
bool SmallCrosshair = false;
bool OverlayCrosshair = false;
bool FastCar;
bool AutoVehicleRecovery = true;
bool FlyCar;
bool FlyPlayer;
bool WeaponSize;
bool FastScope;
bool ScopeFov;
bool NoSpread;
bool SpinPlayer;
bool TeleportBool;
bool ServerFixStucks;
bool SlowMotion;
bool ManuelSlow;
int TeleportValue;

// Memory Value
bool HeadRandom = true;
bool BodyRandom = true;
bool XEffectSpin;
bool HoloCamo = false;
bool SmartLoot = false;
bool GrenadeAim = false;
bool Unlock120FPS = false;
bool RGBCrosshair;
float XEffectSpeed = 1.f;
float testfuckencolor[4] = {1.0f, 0.0f, 0.0f, 1.0f};
float testfuckencolor2[4] = {1.0f, 1.0f, 1.0f, 1.0f};
float testfuckencolor3[4] = {1.0f, 1.0f, 1.0f, 1.0f};
float HeadColorsDamage[4] = {1.0f, 0.0f, 0.0f, 1.0f};
float BodyColorsDamage[4] = {1.0f, 1.0f, 1.0f, 1.0f};
int MagicValue = 50;
float SlowMotionValue = 0.450f;
int SlowMode = 0;
int InstantHitValue = 3000;
int IpadViewValue = 115;
int XEffectSizez = 60;
int XEffectStyle = 0; // 0=Wave RGB, 1=Fire Flame, 2=Lightning, 3=Ice Shatter (Glacier), 4=Brutal Blood Splat
int CrosshairStyle = 0; // 0=Tactical Cross, 1=Cyber Diamond, 2=T-Bracket, 3=Halo Dot
int FastShootValue = 35;
int FastRunMode = 0;
float FastRunValue = 1.500f;
int FppViewValue = 103;
int ScopeFovValue = 95;
int FastCarValue = 1800;
float WeaponSizeValue = 1.000f;
int SpinPlayerValue = 25;
int FlyCarValue = 1500;
int FlyCarMode = 0;
float FlyPlayerValue = -0.500f;
int DanceValue;
int DancerValue;
float PlayerSizeValue = 1.000f;
bool recoil_compensation;
float recoil_compensation_value = 0.850f;
float baseFireSpeed = 0.098f;
float CalcFireSpeed = 1.00;
float BaseCalc;
float IsSilentVisibleValueZ = 0;
float IsSilentVisibleValueY = 0;
float IsSilentVisibleValueX = 0;

struct sPatches
{
    MemoryPatch
    flash;
};
sPatches Patches;

// Settings
bool ClearLog;
bool MyKill;

// Bypass
bool IslandBypass = true;

// Panel / Login toggle: 0 = Off (direct access), 1 = On (show key login screen)
#define ENABLE_PANEL_LOGIN 0

// Login
#if ENABLE_PANEL_LOGIN
bool gayonan = false;
bool CheckAccess = false;
int CheckAccess2 = 0;
#else
bool gayonan = true;
bool CheckAccess = true;
int CheckAccess2 = 1;
#endif
bool HideKey;
bool CheckAccess3;

// Menu
bool ShowMenu;
int screenWidth = -1, glWidth, screenHeight = -1, glHeight;
float density = -1;
bool DrawMenu = true;
static char savegey[64];
bool bValid = false;
bool initImGui = false;
bool opened;
bool ColorActive;
bool HideRecoild = false;
int tab = 1;
int ESPtab = 0;
int Maintab = 0;
int Aimtab = 0;
int Settingstab = 0;
int Debugtab = 0;
bool load1 = true;
static float blinkTimer = 0.0f;
static bool blinkState = false;
static float BulletLoadTime = 0.0f;
static bool BulletColorState = false;
static bool FirstGame;
ImU32 WarnColor;
ImU32 Alert360Color;
ImVec4 GameInfoCircleColor;
float countcolor;
bool TextBorder = true;
bool UnloadNotification = false;
bool LoadNotification = false;
bool LoadLobbyNotification = false;
bool SaveNotification = false;

//god view
struct sGod {
    bool GodTouch;
    bool Up;
    bool Left;
    bool Right;
    bool Down;
    bool Front;
};
sGod God {0};

bool godview = false;
bool godview1 = false;
bool godview2 = false;
bool godview3 = false;
bool godview4 = false;
bool godview5 = false;


namespace Settings
{

	namespace ESP
	{
        extern int HealthBarMode;
        extern int BoxTypeMode;

		namespace Color
		{
			extern int SkeletonColorMode;
			extern int LineColorMode;
			extern int BoxColorMode;
			//extern int HealthBarMode;
			//extern int BoxTypeMode;
			extern float BotName[4];
			extern float PlayerName[4];
			extern float Line[4];
			extern float NoVisBox[4];
			extern float Invincible[4];
			extern float Skeleton[4];
			extern float Fov[4];
			extern float Distance[4];
			extern float Health1[4];
			extern float Health2[4];
			extern float Health3[4];
			extern float NoVisKnock[4];
			extern float PlayerID[4];
			extern float VisKnock[4];
			extern float Box[4];
			extern float BoxVis[4];
			extern float TextHealth[4];
			extern float Items[4];
			extern float EnemyWeapon[4];
			extern float Vehicle[4];
			extern float Aiming[4];
			extern float SilentView[4];
			extern float Aimline[4];
			extern float Visible[4];
			extern float NoVisible[4];
			extern float Count[4];
			extern float Bot[4];
			extern float VisibleBot[4];
			extern float TeamID[4];
			
		}
		namespace Size
		{
			extern float BotName;
			extern float PlayerName;
			extern float Line;
			extern float Skeleton;
			extern float Distance;
			extern float Health;
			extern float Box;
			extern float DotSize;
			extern float Fov;
			extern float Aimline;
			extern float Aiming;
			extern float TextHealth;
			extern float PlayerID;
			extern float Items;
			extern float EnemyWeapon;
			extern float Vehicle;
            extern float TeamID;
		}
		
		namespace Item
		{
			extern bool M416;
			extern bool Scarl;
			extern bool M16A4;
			extern bool AugA3;
			extern bool QBZ;
			extern bool G36C;
			extern bool Mini14;
			extern bool QBU;
			extern bool MK12;
			extern bool M249;

			extern bool AKM;
			extern bool M762;
			extern bool Mk47Mutant;
			extern bool Groza;
			extern bool Kar98k;
			extern bool M24;
			extern bool SKS;
			extern bool Mk14;
			extern bool SLR;
			extern bool DP28;

			extern bool Win94;
			extern bool UMP45;
			extern bool ThompsonSMG;
			extern bool P1911;
			extern bool R45;
			extern bool DesertEagle;

			extern bool VSS;
			extern bool Uzi;
			extern bool PP19Bizon;
			extern bool MP5K;
			extern bool P92;
			extern bool P18C;
			extern bool Skorpion;
			extern bool ModSkin;

			extern bool S686;
			extern bool S1897;
			extern bool S12K;
			extern bool DBS;

			extern bool Machete;
			extern bool Crowbar;
			extern bool Sickle;
			extern bool Pan;

			extern bool AWM;
			extern bool M24;
			extern bool Kar98k;

			extern bool Grenade;
			extern bool Smoke;
			extern bool Molotov;

			extern bool PainKiller;
			extern bool EnergyDrink;
			extern bool Adrenaline;
			extern bool Medkit;
			extern bool FirstAidKid;

			extern bool BackPack1;
			extern bool BackPack2;
			extern bool BackPack3;

			extern bool Helmet1;
			extern bool Helmet2;
			extern bool Helmet3;

			extern bool Armor1;
			extern bool Armor2;
			extern bool Armor3;

			extern bool Ammo772;
			extern bool Ammo556;
			extern bool Ammo9mm;
			extern bool Ammo45acp;
			extern bool AmmoAWM;

			extern bool Holo;
			extern bool Scope2x;
			extern bool Scope3x;
			extern bool Scope4x;
			extern bool Scope6x;
			extern bool Scope8x;

			extern bool RedDot;
			extern bool CantedSight;
			extern bool CompensatorAR;
			extern bool SuppressorAR;
			extern bool CompensatorSnipers;
			extern bool FlashHiderSnipers;
			extern bool SuppressorSnipers;
			extern bool VerticalForegrip;
			extern bool LightGrip;
			extern bool HalfGrip;
			extern bool ThumbGrip;
			extern bool ExtendedQuickDrawMagSnipers;
			extern bool TackStockM416Vector;
			extern bool BulletLoops;
			extern bool CheekPadSnipers;
			extern bool ExtendedQuickDrawMagAR;
			extern bool ExtendedQuickDrawMagSMGPistol;
			extern bool QuickDrawMagSMGPistol;
			extern bool ExtendedMagSMGPistol;
			extern bool SuppressorSMGPistol;
			extern bool CompensatorSMG;
			extern bool FlashHiderSMG;
			extern bool Treasure;
			extern bool Pan;
			extern bool FlareGun;
			extern bool FlareAmmo;
			extern bool CrateBox;
			extern bool Airdrop;
			extern bool Gascan;
		}
		
		namespace ItemColor
		{
			extern float M416[4];
			extern float Scarl[4];
			extern float M16A4[4];
			extern float AugA3[4];
			extern float QBZ[4];
			extern float G36C[4];
			extern float Mini14[4];
			extern float QBU[4];
			extern float MK12[4];
			extern float M249[4];

			extern float AKM[4];
			extern float M762[4];
			extern float Mk47Mutant[4];
			extern float Groza[4];
			extern float Kar98k[4];
			extern float M24[4];
			extern float SKS[4];
			extern float Mk14[4];
			extern float SLR[4];
			extern float DP28[4];

			extern float Win94[4];
			extern float UMP45[4];
			extern float ThompsonSMG[4];
			extern float P1911[4];
			extern float R45[4];
			extern float DesertEagle[4];

			extern float VSS[4];
			extern float Uzi[4];
			extern float PP19Bizon[4];
			extern float MP5K[4];
			extern float P92[4];
			extern float P18C[4];
			extern float Skorpion[4];
			extern float Vector[4];

			extern float S686[4];
			extern float S1897[4];
			extern float S12K[4];
			extern float DBS[4];

			extern float Machete[4];
			extern float Crowbar[4];
			extern float Sickle[4];
			extern float Pan[4];

			extern float AWM[4];
			extern float M24[4];
			extern float Kar98k[4];

			extern float Grenade[4];
			extern float Smoke[4];
			extern float Molotov[4];

			extern float PainKiller[4];
			extern float EnergyDrink[4];
			extern float Adrenaline[4];
			extern float Medkit[4];
			extern float FirstAidKid[4];

			extern float BackPack1[4];
			extern float BackPack2[4];
			extern float BackPack3[4];

			extern float Helmet1[4];
			extern float Helmet2[4];
			extern float Helmet3[4];

			extern float Armor1[4];
			extern float Armor2[4];
			extern float Armor3[4];

			extern float Ammo772[4];
			extern float Ammo556[4];
			extern float Ammo9mm[4];
			extern float Ammo45acp[4];
			extern float AmmoAWM[4];

			extern float Holo[4];
			extern float Scope2x[4];
			extern float Scope3x[4];
			extern float Scope4x[4];
			extern float Scope6x[4];
			extern float Scope8x[4];

			extern float RedDot[4];
			extern float CantedSight[4];
			extern float CompensatorAR[4];
			extern float SuppressorAR[4];
			extern float CompensatorSnipers[4];
			extern float FlashHiderSnipers[4];
			extern float SuppressorSnipers[4];
			extern float VerticalForegrip[4];
			extern float LightGrip[4];
			extern float HalfGrip[4];
			extern float ThumbGrip[4];
			extern float ExtendedQuickDrawMagSnipers[4];
			extern float TackStockM416Vector[4];
			extern float BulletLoops[4];
			extern float CheekPadSnipers[4];
			extern float ExtendedQuickDrawMagAR[4];
			extern float ExtendedQuickDrawMagSMGPistol[4];
			extern float QuickDrawMagSMGPistol[4];
			extern float ExtendedMagSMGPistol[4];
			extern float SuppressorSMGPistol[4];
			extern float CompensatorSMG[4];
			extern float FlashHiderSMG[4];

			extern float Pan[4];
			extern float FlareGun[4];
			extern float FlareAmmo[4];
			extern float CrateBox[4];
			extern float Airdrop[4];
			extern float Gascan[4];

		}
		
		namespace ItemSize
		{
			extern float M416;
			extern float Scarl;
			extern float M16A4;
			extern float AugA3;
			extern float QBZ;
			extern float G36C;
			extern float Mini14;
			extern float QBU;
			extern float MK12;
			extern float M249;

			extern float AKM;
			extern float M762;
			extern float Mk47Mutant;
			extern float Groza;
			extern float Kar98k;
			extern float M24;
			extern float SKS;
			extern float Mk14;
			extern float SLR;
			extern float DP28;

			extern float Win94;
			extern float UMP45;
			extern float ThompsonSMG;
			extern float P1911;
			extern float R45;
			extern float DesertEagle;

			extern float VSS;
			extern float Uzi;
			extern float PP19Bizon;
			extern float MP5K;
			extern float P92;
			extern float P18C;
			extern float Skorpion;
			extern float Vector;

			extern float S686;
			extern float S1897;
			extern float S12K;
			extern float DBS;

			extern float Machete;
			extern float Crowbar;
			extern float Sickle;
			extern float Pan;

			extern float AWM;
			extern float M24;
			extern float Kar98k;

			

			extern float Grenade;
			extern float Smoke;
			extern float Molotov;

			extern float PainKiller;
			extern float EnergyDrink;
			extern float Adrenaline;
			extern float Medkit;
			extern float FirstAidKid;

			extern float BackPack1;
			extern float BackPack2;
			extern float BackPack3;

			extern float Helmet1;
			extern float Helmet2;
			extern float Helmet3;

			extern float Armor1;
			extern float Armor2;
			extern float Armor3;

			extern float Ammo772;
			extern float Ammo556;
			extern float Ammo9mm;
			extern float Ammo45acp;
			extern float AmmoAWM;

			extern float Holo;
			extern float Scope2x;
			extern float Scope3x;
			extern float Scope4x;
			extern float Scope6x;
			extern float Scope8x;			
			extern float RedDot;
			extern float CantedSight;
			extern float CompensatorAR;
			extern float SuppressorAR;
			extern float CompensatorSnipers;
			extern float FlashHiderSnipers;
			extern float SuppressorSnipers;
			extern float VerticalForegrip;
			extern float LightGrip;
			extern float HalfGrip;
			extern float ThumbGrip;
			extern float ExtendedQuickDrawMagSnipers;
			extern float TackStockM416Vector;
			extern float BulletLoops;
			extern float CheekPadSnipers;
			extern float ExtendedQuickDrawMagAR;
			extern float ExtendedQuickDrawMagSMGPistol;
			extern float QuickDrawMagSMGPistol;
			extern float ExtendedMagSMGPistol;
			extern float SuppressorSMGPistol;
			extern float CompensatorSMG;
			extern float FlashHiderSMG;

			extern float Pan;
			extern float FlareGun;
			extern float FlareAmmo;
			extern float CrateBox;
			extern float Airdrop;
			extern float Gascan;



		}
		
	}
}

#endif

int Settings::ESP::Color::SkeletonColorMode = 1;
int Settings::ESP::Color::LineColorMode = 1;
int Settings::ESP::HealthBarMode = 0;
int Settings::ESP::BoxTypeMode = 0;

float Settings::ESP::Color::NoVisBox[4] = { 1.00f, 1.00f, 1.00f, 1.0f };

float Settings::ESP::Size::TextHealth = 15.0f;
float Settings::ESP::Color::TextHealth[4] = { 0.00f, 1.00f, 0.00f, 1.0f };

float Settings::ESP::Size::BotName = 15.0f;
float Settings::ESP::Color::BotName[4] = { 0.00f, 0.70f, 1.00f, 1.0f };

float Settings::ESP::Size::TeamID = 14.0f;
float Settings::ESP::Color::TeamID[4] = { 1.00f, 1.00f, 1.00f, 1.0f };

float Settings::ESP::Size::PlayerID = 14.0f;
float Settings::ESP::Color::PlayerID[4] = { 1.00f, 1.00f, 0.00f, 1.0f };

float Settings::ESP::Size::DotSize = 45.0f;
float Settings::ESP::Size::PlayerName = 14.0f;
float Settings::ESP::Color::PlayerName[4] = { 1.00f, 1.00f, 0.00f, 1.0f };

float Settings::ESP::Size::Line = 1.0f;
float Settings::ESP::Color::Line[4] = { 1.00f, 1.00f, 1.00f, 1.0f };

float Settings::ESP::Size::Skeleton = 1.0f;
float Settings::ESP::Color::Skeleton[4] = { 1.00f, 1.00f, 1.00f, 1.0f };


float Settings::ESP::Size::Aiming = 15.0f;


float Settings::ESP::Size::Distance = 15.0f;
float Settings::ESP::Color::Distance[4] = { 1.0f, 1.0f, 1.0f, 1.0f };

float Settings::ESP::Size::Box = 0.100f;
float Settings::ESP::Color::Box[4] = { 1.0f, 1.0f, 1.0f, 1.0f };

float Settings::ESP::Size::EnemyWeapon = 13.0f;
float Settings::ESP::Color::EnemyWeapon[4] = { 1.0f, 1.0f, 0.00f, 1.0f };

float Settings::ESP::Color::Health1[4] = { 0.0f, 1.0f, 0.0f, 1.0f };
float Settings::ESP::Color::Health2[4] = { 1.0f, 1.0f, 0.00f, 1.0f };
float Settings::ESP::Color::Health3[4] = { 1.0f, 0.0f, 0.00f, 1.0f };

float Settings::ESP::Color::NoVisKnock[4] = { 0.6f, 0.6f, 0.6f, 1.0f };
float Settings::ESP::Color::VisKnock[4] = { 1.0f, 1.0f, 1.0f, 1.0f };


float Settings::ESP::Size::Vehicle = 15.0f;
float Settings::ESP::Color::Vehicle[4] = { 1.0f, 1.0f, 0.00f, 1.0f };


float Settings::ESP::Color::Bot[4] = { 1.00f, 0.00f, 1.00f, 1.0f };
float Settings::ESP::Color::VisibleBot[4] = { 0.00f, 1.00f, 0.50f, 1.0f };
float Settings::ESP::Color::Count[4] = { 0.00f, 1.00f, 0.00f, 1.0f };
float Settings::ESP::Color::Aiming[4] = { 1.00f, 0.00f, 0.00f, 1.0f };
float Settings::ESP::Color::SilentView[4] = { 0.00f, 1.00f, 1.00f, 1.0f };
float Settings::ESP::Color::NoVisible[4] = { 1.00f, 0.00f, 0.00f, 1.0f };
float Settings::ESP::Color::Visible[4] = { 0.00f, 1.00f, 0.00f, 1.0f };
float Settings::ESP::Color::Invincible[4] = { 1.00f, 1.00f, 0.00f, 1.0f };
float Settings::ESP::Size::Aimline = 1.0f;
float Settings::ESP::Color::Aimline[4] = { 1.00f, 1.00f, 1.00f, 1.0f };
float Settings::ESP::Size::Fov = 1.0f;
float Settings::ESP::Color::Fov[4] = { 1.00f, 1.00f, 1.00f, 1.0f };

bool Settings::ESP::Item::M416 = true;
bool Settings::ESP::Item::Scarl = true;
bool Settings::ESP::Item::M16A4 = true;
bool Settings::ESP::Item::AugA3 = true;
bool Settings::ESP::Item::QBZ = true;
bool Settings::ESP::Item::G36C = true;
bool Settings::ESP::Item::Mini14 = true;
bool Settings::ESP::Item::QBU = true;
bool Settings::ESP::Item::MK12 = true;
bool Settings::ESP::Item::M249 = true;

bool Settings::ESP::Item::AKM = true;
bool Settings::ESP::Item::M762 = true;
bool Settings::ESP::Item::Mk47Mutant = true;
bool Settings::ESP::Item::Groza = true;
bool Settings::ESP::Item::Kar98k = true;
bool Settings::ESP::Item::M24 = true;
bool Settings::ESP::Item::SKS = true;
bool Settings::ESP::Item::Mk14 = true;
bool Settings::ESP::Item::SLR = true;
bool Settings::ESP::Item::DP28 = true;

bool Settings::ESP::Item::Win94 = true;
bool Settings::ESP::Item::UMP45 = true;
bool Settings::ESP::Item::ThompsonSMG = true;
bool Settings::ESP::Item::P1911 = true;
bool Settings::ESP::Item::R45 = true;
bool Settings::ESP::Item::DesertEagle = true;

bool Settings::ESP::Item::VSS = true;
bool Settings::ESP::Item::Uzi = true;
bool Settings::ESP::Item::PP19Bizon = true;
bool Settings::ESP::Item::MP5K = true;
bool Settings::ESP::Item::P92 = true;
bool Settings::ESP::Item::P18C = true;
bool Settings::ESP::Item::Skorpion = true;
bool Settings::ESP::Item::ModSkin = true;

bool Settings::ESP::Item::S686 = true;
bool Settings::ESP::Item::S1897 = true;
bool Settings::ESP::Item::S12K = true;
bool Settings::ESP::Item::DBS = true;

bool Settings::ESP::Item::AWM = true;

bool Settings::ESP::Item::Grenade = true;
bool Settings::ESP::Item::Smoke = true;
bool Settings::ESP::Item::Molotov = true;

bool Settings::ESP::Item::PainKiller = true;
bool Settings::ESP::Item::EnergyDrink = true;
bool Settings::ESP::Item::Adrenaline = true;
bool Settings::ESP::Item::Medkit = true;
bool Settings::ESP::Item::FirstAidKid = true;

bool Settings::ESP::Item::BackPack1 = false;
bool Settings::ESP::Item::BackPack2 = true;
bool Settings::ESP::Item::BackPack3 = true;

bool Settings::ESP::Item::Helmet1 = false;
bool Settings::ESP::Item::Helmet2 = true;
bool Settings::ESP::Item::Helmet3 = true;

bool Settings::ESP::Item::Armor1 = false;
bool Settings::ESP::Item::Armor2 = true;
bool Settings::ESP::Item::Armor3 = true;

bool Settings::ESP::Item::Ammo772 = true;
bool Settings::ESP::Item::Ammo556 = true;
bool Settings::ESP::Item::Ammo45acp = false;
bool Settings::ESP::Item::Ammo9mm = false;
bool Settings::ESP::Item::AmmoAWM = false;
bool Settings::ESP::Item::FlareGun = true;

bool Settings::ESP::Item::Holo = true;
bool Settings::ESP::Item::Scope2x = true;
bool Settings::ESP::Item::Scope3x = true;
bool Settings::ESP::Item::Scope4x = true;
bool Settings::ESP::Item::Scope6x = true;
bool Settings::ESP::Item::Scope8x = true;

bool Settings::ESP::Item::RedDot = true;
bool Settings::ESP::Item::CantedSight = true;
bool Settings::ESP::Item::CompensatorAR = true;
bool Settings::ESP::Item::SuppressorAR = true;
bool Settings::ESP::Item::CompensatorSnipers = true;
bool Settings::ESP::Item::FlashHiderSnipers = true;
bool Settings::ESP::Item::SuppressorSnipers = true;
bool Settings::ESP::Item::VerticalForegrip = true;
bool Settings::ESP::Item::LightGrip = true;
bool Settings::ESP::Item::HalfGrip = true;
bool Settings::ESP::Item::ThumbGrip = true;
bool Settings::ESP::Item::ExtendedQuickDrawMagSnipers = true;
bool Settings::ESP::Item::TackStockM416Vector = true;
bool Settings::ESP::Item::BulletLoops = true;
bool Settings::ESP::Item::CheekPadSnipers = true;
bool Settings::ESP::Item::ExtendedQuickDrawMagAR = true;
bool Settings::ESP::Item::ExtendedQuickDrawMagSMGPistol = true;
bool Settings::ESP::Item::QuickDrawMagSMGPistol = true;
bool Settings::ESP::Item::ExtendedMagSMGPistol = true;
bool Settings::ESP::Item::SuppressorSMGPistol = true;
bool Settings::ESP::Item::CompensatorSMG = true;
bool Settings::ESP::Item::FlashHiderSMG = true;
bool Settings::ESP::Item::Treasure = true;
bool Settings::ESP::Item::Pan = true;
bool Settings::ESP::Item::FlareAmmo = true;
bool Settings::ESP::Item::CrateBox = true;
bool Settings::ESP::Item::Airdrop = true;
bool Settings::ESP::Item::Gascan = true;

float Settings::ESP::ItemSize::M416 = 15.0f;
float Settings::ESP::ItemSize::Scarl = 15.0f;
float Settings::ESP::ItemSize::M16A4 = 15.0f;
float Settings::ESP::ItemSize::AugA3 = 15.0f;
float Settings::ESP::ItemSize::QBZ = 15.0f;
float Settings::ESP::ItemSize::G36C = 15.0f;
float Settings::ESP::ItemSize::Mini14 = 15.0f;
float Settings::ESP::ItemSize::QBU = 15.0f;
float Settings::ESP::ItemSize::MK12 = 15.0f;
float Settings::ESP::ItemSize::M249 = 15.0f;
float Settings::ESP::ItemSize::AKM = 15.0f;
float Settings::ESP::ItemSize::M762 = 15.0f;
float Settings::ESP::ItemSize::Mk47Mutant = 15.0f;
float Settings::ESP::ItemSize::Groza = 15.0f;
float Settings::ESP::ItemSize::Kar98k = 15.0f;
float Settings::ESP::ItemSize::M24 = 15.0f;
float Settings::ESP::ItemSize::SKS = 15.0f;
float Settings::ESP::ItemSize::Mk14 = 15.0f;
float Settings::ESP::ItemSize::SLR = 15.0f;
float Settings::ESP::ItemSize::DP28 = 15.0f;
float Settings::ESP::ItemSize::AWM = 15.0f;
float Settings::ESP::ItemSize::Uzi = 15.0f;
float Settings::ESP::ItemSize::UMP45 = 15.0f;
float Settings::ESP::ItemSize::Vector = 15.0f;
float Settings::ESP::ItemSize::ThompsonSMG = 15.0f;
float Settings::ESP::ItemSize::PP19Bizon = 15.0f;
float Settings::ESP::ItemSize::MP5K = 15.0f;
float Settings::ESP::ItemSize::Grenade = 15.0f;
float Settings::ESP::ItemSize::Smoke = 15.0f;
float Settings::ESP::ItemSize::Molotov = 15.0f;
float Settings::ESP::ItemSize::PainKiller = 15.0f;
float Settings::ESP::ItemSize::EnergyDrink = 15.0f;
float Settings::ESP::ItemSize::Adrenaline = 15.0f;
float Settings::ESP::ItemSize::Medkit = 15.0f;
float Settings::ESP::ItemSize::FirstAidKid = 15.0f;
float Settings::ESP::ItemSize::BackPack1 = 15.0f;
float Settings::ESP::ItemSize::BackPack2 = 15.0f;
float Settings::ESP::ItemSize::BackPack3 = 15.0f;
float Settings::ESP::ItemSize::Helmet1 = 15.0f;
float Settings::ESP::ItemSize::Helmet2 = 15.0f;
float Settings::ESP::ItemSize::Helmet3 = 15.0f;
float Settings::ESP::ItemSize::Armor1 = 15.0f;
float Settings::ESP::ItemSize::Armor2 = 15.0f;
float Settings::ESP::ItemSize::Armor3 = 15.0f;
float Settings::ESP::ItemSize::Ammo772 = 15.0f;
float Settings::ESP::ItemSize::Ammo556 = 15.0f;
float Settings::ESP::ItemSize::Ammo9mm = 15.0f;
float Settings::ESP::ItemSize::AmmoAWM = 15.0f;
float Settings::ESP::ItemSize::Ammo45acp = 15.0f;
float Settings::ESP::ItemSize::Holo = 15.0f;
float Settings::ESP::ItemSize::Scope2x = 15.0f;
float Settings::ESP::ItemSize::Scope3x = 15.0f;
float Settings::ESP::ItemSize::Scope4x = 15.0f;
float Settings::ESP::ItemSize::Scope6x = 15.0f;
float Settings::ESP::ItemSize::Scope8x = 15.0f;

float Settings::ESP::ItemSize::RedDot = 15.0f;
float Settings::ESP::ItemSize::CantedSight = 15.0f;
float Settings::ESP::ItemSize::CompensatorAR = 15.0f;
float Settings::ESP::ItemSize::SuppressorAR = 15.0f;
float Settings::ESP::ItemSize::CompensatorSnipers = 15.0f;
float Settings::ESP::ItemSize::FlashHiderSnipers = 15.0f;
float Settings::ESP::ItemSize::SuppressorSnipers = 15.0f;
float Settings::ESP::ItemSize::VerticalForegrip = 15.0f;
float Settings::ESP::ItemSize::LightGrip = 15.0f;
float Settings::ESP::ItemSize::HalfGrip = 15.0f;
float Settings::ESP::ItemSize::ThumbGrip = 15.0f;
float Settings::ESP::ItemSize::ExtendedQuickDrawMagSnipers = 15.0f;
float Settings::ESP::ItemSize::TackStockM416Vector = 15.0f;
float Settings::ESP::ItemSize::BulletLoops = 15.0f;
float Settings::ESP::ItemSize::CheekPadSnipers = 15.0f;
float Settings::ESP::ItemSize::ExtendedQuickDrawMagAR = 15.0f;
float Settings::ESP::ItemSize::ExtendedQuickDrawMagSMGPistol = 15.0f;
float Settings::ESP::ItemSize::QuickDrawMagSMGPistol = 15.0f;
float Settings::ESP::ItemSize::ExtendedMagSMGPistol = 15.0f;
float Settings::ESP::ItemSize::SuppressorSMGPistol = 15.0f;
float Settings::ESP::ItemSize::CompensatorSMG = 15.0f;
float Settings::ESP::ItemSize::FlashHiderSMG = 15.0f;

float Settings::ESP::ItemSize::Pan = 15.0f;
float Settings::ESP::ItemSize::FlareGun = 15.0f;
float Settings::ESP::ItemSize::FlareAmmo = 15.0f;
float Settings::ESP::ItemSize::CrateBox = 15.0f;
float Settings::ESP::ItemSize::Airdrop = 15.0f;
float Settings::ESP::ItemSize::Gascan = 15.0f;


float Settings::ESP::ItemColor::M416[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::Scarl[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::M16A4[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::AugA3[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::QBZ[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::G36C[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::Mini14[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::QBU[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::MK12[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::M249[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::AKM[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::M762[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::Mk47Mutant[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::Groza[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::Kar98k[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::M24[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::SKS[4] = { 0.55f, 0.10f, 0.94f, 1.0f };
float Settings::ESP::ItemColor::Mk14[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::SLR[4] = { 0.55f, 0.10f, 0.94f, 1.0f };
float Settings::ESP::ItemColor::DP28[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::AWM[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::Uzi[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::UMP45[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::Vector[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::ThompsonSMG[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::PP19Bizon[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::MP5K[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::Grenade[4] = { 1.0f, 1.0f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::Smoke[4] = { 1.0f, 1.0f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::Molotov[4] = { 1.0f, 1.0f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::PainKiller[4] = { 1.00f, 0.75f, 0.80f, 1.0f };
float Settings::ESP::ItemColor::EnergyDrink[4] = { 1.00f, 0.75f, 0.80f, 1.0f };
float Settings::ESP::ItemColor::Adrenaline[4] = { 1.00f, 0.75f, 0.80f, 1.0f };
float Settings::ESP::ItemColor::Medkit[4] = { 1.00f, 0.75f, 0.80f, 1.0f };
float Settings::ESP::ItemColor::FirstAidKid[4] = { 1.00f, 0.75f, 0.80f, 1.0f };
float Settings::ESP::ItemColor::BackPack1[4] = { 0.00f, 0.68f, 1.00f, 1.0f };
float Settings::ESP::ItemColor::BackPack2[4] = { 0.63f, 0.10f, 0.94f, 1.0f };
float Settings::ESP::ItemColor::BackPack3[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::Helmet1[4] = { 0.00f, 0.68f, 1.00f, 1.0f };
float Settings::ESP::ItemColor::Helmet2[4] = { 0.63f, 0.10f, 0.94f, 1.0f };
float Settings::ESP::ItemColor::Helmet3[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::Armor1[4] = { 0.00f, 0.68f, 1.00f, 1.0f };
float Settings::ESP::ItemColor::Armor2[4] = { 0.63f, 0.10f, 0.94f, 1.0f };
float Settings::ESP::ItemColor::Armor3[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::Ammo772[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::Ammo556[4] = { 0.00f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::Ammo9mm[4] = { 1.00f, 0.00f, 0.34f, 1.0f };
float Settings::ESP::ItemColor::AmmoAWM[4] = { 1.00f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::Ammo45acp[4] = { 1.00f, 1.00f, 1.00f, 1.0f };
float Settings::ESP::ItemColor::Holo[4] = { 0.0f, 0.68f, 1.0f, 1.0f };
float Settings::ESP::ItemColor::Scope2x[4] = { 0.0f, 0.68f, 1.0f, 1.0f };
float Settings::ESP::ItemColor::Scope3x[4] = { 0.0f, 0.68f, 1.0f, 1.0f };
float Settings::ESP::ItemColor::Scope4x[4] = { 0.0f, 0.68f, 1.0f, 1.0f };
float Settings::ESP::ItemColor::Scope6x[4] = { 1.0f, 0.0f, 0.0f, 1.0f };
float Settings::ESP::ItemColor::Scope8x[4] = { 1.0f, 0.0f, 0.0f, 1.0f };

float Settings::ESP::ItemColor::RedDot[4] = { 0.0f, 0.68f, 1.0f, 1.0f };
float Settings::ESP::ItemColor::CantedSight[4] = { 0.0f, 0.68f, 1.0f, 1.0f };
float Settings::ESP::ItemColor::CompensatorAR[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::SuppressorAR[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::CompensatorSnipers[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::FlashHiderSnipers[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::SuppressorSnipers[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::VerticalForegrip[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::LightGrip[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::HalfGrip[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::ThumbGrip[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::ExtendedQuickDrawMagSnipers[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::TackStockM416Vector[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::BulletLoops[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::CheekPadSnipers[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::ExtendedQuickDrawMagAR[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::ExtendedQuickDrawMagSMGPistol[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::QuickDrawMagSMGPistol[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::ExtendedMagSMGPistol[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::SuppressorSMGPistol[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::CompensatorSMG[4] = { 0.0f, 1.0f, 0.32f, 1.0f };
float Settings::ESP::ItemColor::FlashHiderSMG[4] = { 0.0f, 1.0f, 0.32f, 1.0f };

float Settings::ESP::ItemColor::Pan[4] = { 1.0f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::FlareGun[4] = { 1.0f, 0.0f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::FlareAmmo[4] = { 1.0f, 0.0f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::CrateBox[4] = { 1.0f, 1.0f, 1.00f, 1.0f };
float Settings::ESP::ItemColor::Airdrop[4] = { 1.0f, 0.65f, 0.00f, 1.0f };
float Settings::ESP::ItemColor::Gascan[4] = { 1.0f, 0.0f, 0.00f, 1.0f };
