#include <stdio.h>
#include <string.h>
#include <cmath> 
#include <cstdlib>
#include <ctime>
#include <cstdio>
#include <random>
#include "VOIDAdmin/Vector3.hpp"
#include "VOIDAdmin/Vector2.hpp"
#include "VOIDAdmin/Includes.h"
#include "VOIDAdmin/Tools.h"
#include "VOIDAdmin/fake_dlfcn.h"
#include "ImGui/imgui_internal.h"
#include "ImGui/imgui_impl_android.h"
#include "ImGui/imgui_impl_opengl3.h"
#include "AImGui/AImGui.hpp"
#include "VOIDAdmin/plthook.h"
#include "VOIDAdmin/obfuscate.h"
#include "VOIDAdmin/json.hpp"
#include "VOIDAdmin/fontAwesome.hpp"
#include "VOIDAdmin/font_awesome.h"
#include "VOIDAdmin/Font.h"
#include "VOIDAdmin/CustomFont.h"
#include "VOIDAdmin/font_awesome_5.h"
#include "SDK.hpp"
#include "base64/base64.h"
#include "VOIDAdmin/Utils.h"
#include "VOIDAdmin/KittyMemory/MemoryPatch.h"
#include "VOIDAdmin/Macros.h"
#include "VOIDAdmin/voidfont.h"
#include "VOIDAdmin/oxorany.h"
#include "VOIDAdmin/oxorany.cpp"
#include "VOIDAdmin/SimpleIni.h"
#include "Method.cpp"
#include "Module.h"
#include "VOIDAdmin/imgui_notify.h"
#include "curl/curl-android-arm64-v8a/include/curl/curl.h"

#include "Auth.h"
#include "Configs.h"
#include "BanFix.h"
#include "GuestLogin.h"

#define GNames_Offset 0x8D84FE8
#define GEngine_Offset 0xF382E70 // UEngine (ULocal: 0xF35CE70)
#define GUObject_Offset 0xF0C0A70
#define GetActorArray_Offset 0xAB4DA68
#define Canvas_Map_Offset 0xF35CE70
#define ProcessEvent_Offset 0xA689C00 // Main (Child: 0x8FFAC40)
#define GNativeAndroidApp_Offset 0xEDDBCA8
#define KillMessage_Offset 0x659E148
#define LaunchBP_Offsets 0x77BCF5C // LaunchBP
#define UpdateVolley 0x70FE548 // UpdateVolley
#define ShootBulletInner_Offset 0x70A5F50
#define PostRender_Offset 0xAA54650
#define MessageBoxExt 0x8BAECB8
#define FakeDamage_Fix_Offset 0x82E0530
#define No_Grass_Tree_Offset 0x8CA3E2C
#define Unlock_120_Fps_Offset 0x6B88E00
#define Fix_Stuck_Offset 0xA82E5D8
#define Ping_Fix_Offset 0xCB8D1A0
#define Termination_Fix_Offset 0x613896C
#define Termination_Fix_Offset2 0x70152CC
#define Actors_Offset 0xA0
#define GetMuzzleTransform_Offset 0x70C09D4

ASTExtraPlayerCharacter *g_PlayerCharacter = 0;
ASTExtraPlayerController *g_PlayerController = 0;

SDK::UWorld *GetWorld() {
static SDK::UBackendHUD *Instance = nullptr;
if (!Instance)
Instance = SDK::UGameBackendHUD::GetInstance();
if (Instance && Instance->Engine && Instance->Engine->GameViewport)
return Instance->Engine->GameViewport->World;
return nullptr;
}

SDK::UEngine *GetEngineSafe() {
static SDK::UBackendHUD *Instance = nullptr;
if (!Instance)
Instance = SDK::UGameBackendHUD::GetInstance();
if (Instance && Tools::IsPtrValid(Instance->Engine))
return Instance->Engine;
return nullptr;
}

// Fast TBI-aware user-space pointer sanity check without per-actor /dev/random write() syscalls.
inline bool IsFastPtrSane(const void *p) {
    uintptr_t u = reinterpret_cast<uintptr_t>(p) & 0x00FFFFFFFFFFFFFFULL;
    return u >= 0x10000000ULL && u <= 0x0000FFFFFFFFFFFFULL && (u & 3ULL) == 0ULL;
}

std::vector<SDK::AActor*> GetActors() {
    // Fix #48: pointer + bounds validation for lobby streaming / TArray access.
    std::vector<SDK::AActor*> Actors;
    auto World = GetWorld();
    if (!Tools::IsPtrValid(World)) return Actors;
    auto Level = World->PersistentLevel;
    if (!Tools::IsPtrValid(Level)) return Actors;
    auto ActorArray = (SDK::TArray<SDK::AActor*> *)((uintptr_t)Level + Actors_Offset);
    if (!Tools::IsPtrValid(ActorArray)) return Actors;
    int num = ActorArray->Num();
    if (num <= 0 || num > 20000) return Actors;   // guard against mid-realloc garbage count
    auto *Data = &(*ActorArray)[0];
    if (!Tools::IsPtrValid(Data)) return Actors;
    Actors.reserve(std::min(num, 4096));
    for (int i = 0; i < num; i++) {
        SDK::AActor *Actor = Data[i];
        if (IsFastPtrSane(Actor)) Actors.push_back(Actor);
    }
    return Actors;
}

static uint64_t g_FrameActorEpoch = 1;
const std::vector<SDK::AActor*> &GetFrameActors() {
    static uint64_t s_cachedEpoch = 0;
    static std::vector<SDK::AActor*> s_cachedActors;
    if (s_cachedEpoch != g_FrameActorEpoch) {
        s_cachedEpoch = g_FrameActorEpoch;
        s_cachedActors = GetActors();
    }
    return s_cachedActors;
}

SDK::TNameEntryArray * GetGNames() {
return ((SDK::TNameEntryArray * ( *)())(UE4 + GNames_Offset))();
}

SDK::FUObjectArray* GetGUObjectArray() {
return (SDK::FUObjectArray*)(UE4 + GUObject_Offset);
}

struct sRegion
{
    uintptr_t start, end;
};

std::vector<sRegion> trapRegions;

bool isObjectInvalid(UObject *obj)
{
    if (!IsFastPtrSane(obj))
    {
        return true;
    }

    if (!IsFastPtrSane(obj->ClassPrivate))
    {
        return true;
    }

    if (obj->InternalIndex <= 0)
    {
        return true;
    }

    if (obj->NamePrivate.ComparisonIndex <= 0)
    {
        return true;
    }

    if ((uintptr_t)(obj) % sizeof(uintptr_t) != 0x0 && (uintptr_t)(obj) % sizeof(uintptr_t) != 0x4)
    {
        return true;
    }

    if (std::any_of(trapRegions.begin(), trapRegions.end(), [obj](sRegion region)
                    { return ((uintptr_t)obj) >= region.start && ((uintptr_t)obj) <= region.end; }) ||
        std::any_of(trapRegions.begin(), trapRegions.end(), [obj](sRegion region)
                    { return ((uintptr_t)obj->ClassPrivate) >= region.start && ((uintptr_t)obj->ClassPrivate) <= region.end; }))
    {
        return true;
    }

    return false;
}

std::string getObjectPath(UObject *Object)
{
    std::string s;
    for (auto super = Object->ClassPrivate; super; super = (UClass *)super->SuperStruct)
    {
        if (!s.empty())
            s += ".";
        s += super->NamePrivate.GetName();
    }
    return s;
}

template <class T>
void GetAllActors(std::vector<T *> &Actors)
{
    UGameplayStatics *gGameplayStatics = (UGameplayStatics *)UGameplayStatics::StaticClass();
    auto GWorld = GetWorld();
    if (!isObjectInvalid(GWorld) && gGameplayStatics)
    {
        TArray<AActor *> Actors2;
        gGameplayStatics->GetAllActorsOfClass((UObject *)GWorld, T::StaticClass(), &Actors2);
        int n = Actors2.Num();
        if (n > 0 && n < 32768 && Tools::IsPtrValid(&Actors2[0]))
        {
            for (int i = 0; i < n; i++)
            {
                if (!isObjectInvalid(Actors2[i]))
                    Actors.push_back((T *)Actors2[i]);
            }
        }
    }
}

class FPSCounter
{
protected:
    unsigned int m_fps;
    unsigned int m_fpscount;
    long m_fpsinterval;

public:
    FPSCounter() : m_fps(0), m_fpscount(0), m_fpsinterval(0)
    {
    }
    void update()
    {
        m_fpscount++;
        if (m_fpsinterval < time(0))
        {
            m_fps = m_fpscount;
            m_fpscount = 0;
            m_fpsinterval = time(0) + 1;
        }
    }
    unsigned int get() const
    {
        return m_fps;
    }
};
FPSCounter fps;

// Original shoot hook targets (inline + per-weapon vtable fallback + UpdateVolley native hook for BGMI 4.7.0)
void (*oShootBulletInner)(USTExtraShootWeaponComponent *ShootComponent, FVector BulletStart, FRotator BulletRotations, ASTExtraShootWeapon *Weapons, int Unknown) = nullptr;
void (*oShootBulletInner_VTable)(USTExtraShootWeaponComponent *ShootComponent, FVector BulletStart, FRotator BulletRotations, ASTExtraShootWeapon *Weapons, int Unknown) = nullptr;
void (*oUpdateVolley)(USTExtraShootWeaponComponent *ShootComponent, const FVector &TargetLoc, FVector *StartLoc, FRotator *BulletRot, FVector *BulletDir) = nullptr;

// Helper: calculate aim position (head + Z offset + velocity lead) for target
static bool ComputeTargetAimPos(ASTExtraPlayerCharacter *Target, float BulletFireSpeed, FVector &OutPos)
{
    if (isObjectInvalid(Target) || isObjectInvalid(g_PlayerCharacter))
        return false;
    // Fix #68 (live-log verified): silent/BT locks at 107-300m caused server
    // ShootPoint / bullet-travel validation anomalies. Bound lock distance.
    if (SilentAimMaxDistM > 0 &&
        (g_PlayerCharacter->GetDistanceTo(Target) / 100.f) > (float)SilentAimMaxDistM)
        return false;
    OutPos = Target->GetBonePos("Head", {});
    if (!IsValidVector(OutPos) || (OutPos.X == 0.f && OutPos.Y == 0.f && OutPos.Z == 0.f))
    {
        if (AimMode == 2)
            OutPos = Target->GetBonePos("neck_01", {});
        if (!IsValidVector(OutPos) || (OutPos.X == 0.f && OutPos.Y == 0.f && OutPos.Z == 0.f))
        {
            if (!Tools::IsPtrValid(Target->RootComponent))
                return false;
            OutPos = Target->K2_GetActorLocation();
            OutPos.Z += 60.f;
        }
    }
    // ONECORE BT uses +3.5f neck/head vertical adjustment alongside Z-Position slider
    OutPos.Z += (float)MethodAimPostitionZ + ((AimMode == 2) ? 3.5f : 0.f);
    if (BulletFireSpeed <= 100.f)
        BulletFireSpeed = 88000.f;

    ASTExtraVehicleBase *CurrentVehicle = Target->CurrentVehicle;
    FVector CurrentPlayerVelocity = (!isObjectInvalid(CurrentVehicle))
        ? CurrentVehicle->ReplicatedMovement.LinearVelocity
        : Target->GetVelocity();

    float Distance = g_PlayerCharacter->GetDistanceTo(Target);
    // ONECORE BT uses 0.9x early prediction for server sync; Silent Aim uses 1.0x
    float leadScale = AimPrediction ? ((AimMode == 2) ? 0.9f : 1.0f) : 0.0f;
    float TimeToTravel = (Distance / BulletFireSpeed) * leadScale;
    OutPos = AddVectors(OutPos, MultiplyVectorFloat(CurrentPlayerVelocity, TimeToTravel));
    return true;
}

// Fix #60: Safe Mode (Trust Recovery) suppresses 360-degree angle bypass
inline bool Allow360() { return BypassFovLimit && !SafeMode; }

// Fix #55: Aim Humanization — tiny head-box jitter + bounded per-shot direction
// change so silent/BT aim does not snap with identical machine-precise angles.
// Only active for AimMode 1/2/3; never touches camera/ControlRotation.
static void ApplyAimHumanize(FVector &Origin, FVector &Target)
{
    if (!AimEnable || !AimHumanize || (AimMode != 1 && AimMode != 2 && AimMode != 3))
        return;
    double t = GhopOverlay::GetMonotonicSeconds();
    Target.X += sinf((float)(t * 7.3)) * 1.5f;
    Target.Y += cosf((float)(t * 5.9)) * 1.5f;
    FVector d = Target - Origin;
    float len = sqrtf(d.X * d.X + d.Y * d.Y + d.Z * d.Z);
    if (len < 0.001f) return;
    d = {d.X / len, d.Y / len, d.Z / len};

    static FVector s_lastDir{0.f, 0.f, 0.f};
    static double s_lastT = 0.0;
    if (t - s_lastT > 0.5f) s_lastDir = {0.f, 0.f, 0.f}; // fresh burst
    if (s_lastDir.X != 0.f || s_lastDir.Y != 0.f || s_lastDir.Z != 0.f)
    {
        float dot = d.X * s_lastDir.X + d.Y * s_lastDir.Y + d.Z * s_lastDir.Z;
        if (dot < 0.951f) // >18 deg instant snap -> smooth 55% toward new direction
        {
            FVector blend{ s_lastDir.X * 0.45f + d.X * 0.55f,
                           s_lastDir.Y * 0.45f + d.Y * 0.55f,
                           s_lastDir.Z * 0.45f + d.Z * 0.55f };
            float bl = sqrtf(blend.X * blend.X + blend.Y * blend.Y + blend.Z * blend.Z);
            if (bl > 0.001f) {
                d = {blend.X / bl, blend.Y / bl, blend.Z / bl};
                Target = Origin + d * len;
            }
        }
    }
    // Fix #62: bound client->server BulletDir vs camera ControlRotation mismatch.
    // Server ShootPoint/BulletDir validation compares the fired direction against
    // the replicated camera rotation; clamping prevents off-camera direction leaks.
    if (!isObjectInvalid(g_PlayerController)) {
        const FRotator &cr = g_PlayerController->ControlRotation;
        float rp = DEG2RAD(cr.Pitch), ry = DEG2RAD(cr.Yaw);
        FVector cam{ std::cos(rp) * std::cos(ry), std::cos(rp) * std::sin(ry), std::sin(rp) };
        float maxRad = DEG2RAD((float)std::max(3, std::min(45, AimDirClampDeg)));
        float cosMax = std::cos(maxRad), sinMax = std::sin(maxRad);
        float dot = d.X * cam.X + d.Y * cam.Y + d.Z * cam.Z;
        if (dot < cosMax) {
            FVector perp{ d.X - dot * cam.X, d.Y - dot * cam.Y, d.Z - dot * cam.Z };
            float pl = sqrtf(perp.X * perp.X + perp.Y * perp.Y + perp.Z * perp.Z);
            if (pl > 0.0001f) {
                d = { cam.X * cosMax + (perp.X / pl) * sinMax,
                      cam.Y * cosMax + (perp.Y / pl) * sinMax,
                      cam.Z * cosMax + (perp.Z / pl) * sinMax };
                Target = Origin + d * len;
            }
        }
    }
    s_lastDir = d;
    s_lastT = t;
}

ASTExtraPlayerCharacter *GetBestLineTarget()
{
    IsSilentVisibleValueX = 0;
    IsSilentVisibleValueY = 0;
    IsSilentVisibleValueZ = 0;

    ASTExtraPlayerCharacter *Target = nullptr;
    float bestScore = std::numeric_limits<float>::infinity();
    FVector bestSilentOffset{0.f, 0.f, 0.f};

    auto localPlayer = g_PlayerCharacter;
    auto localController = g_PlayerController;
    if (isObjectInvalid(localPlayer) || isObjectInvalid(localController) || !Tools::IsPtrValid(localPlayer->RootComponent))
        return nullptr;

    bool useFovCone = false;
    FVector camLoc{};
    FVector camFwd{1.f, 0.f, 0.f};
    if (!Allow360() && Tools::IsPtrValid(localController->PlayerCameraManager))
    {
        const auto &pov = localController->PlayerCameraManager->CameraCache.POV;
        camLoc = pov.Location;
        float radP = DEG2RAD(pov.Rotation.Pitch);
        float radY = DEG2RAD(pov.Rotation.Yaw);
        camFwd.X = std::cos(radP) * std::cos(radY);
        camFwd.Y = std::cos(radP) * std::sin(radY);
        camFwd.Z = std::sin(radP);
        useFovCone = true;
    }

    FVector originalMuzzlePosition{};
    bool hasVisOrigin = false;
    if (VisCheck)
    {
        auto WeaponMgr = localPlayer->WeaponManagerComponent;
        if (Tools::IsPtrValid(WeaponMgr))
        {
            auto CurrentWeaponReplicated = (ASTExtraShootWeapon *)WeaponMgr->CurrentWeaponReplicated;
            if (!isObjectInvalid(CurrentWeaponReplicated) && Tools::IsPtrValid(CurrentWeaponReplicated->RootComponent))
            {
                FVector weaponLocation = CurrentWeaponReplicated->K2_GetActorLocation();
                FRotator weaponRotation = CurrentWeaponReplicated->K2_GetActorRotation();
                float weaponBodyLength = CurrentWeaponReplicated->GetWeaponBodyLength();
                originalMuzzlePosition = CalculateWeaponMuzzlePosition(weaponLocation, weaponRotation, weaponBodyLength / 1.5);
                hasVisOrigin = true;
            }
        }
        if (!hasVisOrigin && Tools::IsPtrValid(localController->PlayerCameraManager))
        {
            originalMuzzlePosition = localController->PlayerCameraManager->CameraCache.POV.Location;
            hasVisOrigin = true;
        }
    }

    const auto &Actors = GetFrameActors();
    for (auto Actor : Actors)
    {
        if (isObjectInvalid(Actor) || !Actor->IsA(ASTExtraPlayerCharacter::StaticClass()))
            continue;

        auto m_Player = static_cast<ASTExtraPlayerCharacter *>(Actor);
        if (m_Player == localPlayer || m_Player->TeamID == localPlayer->TeamID ||
            !Tools::IsPtrValid(m_Player->RootComponent) || m_Player->bDead || m_Player->IsInvincible)
            continue;

        if (!TargetTrainingDummies)
        {
            std::string SkipModel = m_Player->PlayerName.ToString();
            if (SkipModel == "ModelTarget")
                continue;
        }

        if (IgnoreBot && m_Player->bEnsure)
            continue;

        if (IgnoreKnocked && m_Player->Health <= 0.00f)
            continue;

        float distance = localPlayer->GetDistanceTo(m_Player);
        float candidateScore = distance;

        if (useFovCone)
        {
            FVector toEnemy = m_Player->K2_GetActorLocation() - camLoc;
            toEnemy.Z += 45.f;
            float len = std::sqrt(toEnemy.X * toEnemy.X + toEnemy.Y * toEnemy.Y + toEnemy.Z * toEnemy.Z);
            if (len <= 1.f)
                continue;
            float proj = toEnemy.X * camFwd.X + toEnemy.Y * camFwd.Y + toEnemy.Z * camFwd.Z;
            float dot = proj / len;
            // Require target within ~49 deg half-angle in front of camera when 360 Bullet is OFF
            if (dot < 0.65f)
                continue;
            if (AimMode == 2)
            {
                // ONECORE BT: score by perpendicular distance from camera forward ray
                float perpX = toEnemy.X - proj * camFwd.X;
                float perpY = toEnemy.Y - proj * camFwd.Y;
                float perpZ = toEnemy.Z - proj * camFwd.Z;
                candidateScore = std::sqrt(perpX * perpX + perpY * perpY + perpZ * perpZ);
            }
            else
            {
                candidateScore = (1.0f - dot) * 50000.f + distance;
            }
        }

        FVector candidateOffset{0.f, 0.f, 0.f};
        if (VisCheck)
        {
            if (!hasVisOrigin)
                continue;

            bool isVisible = false;
            if (localController->LineOfSightTo(m_Player, originalMuzzlePosition, true))
            {
                isVisible = true;
            }
            else if (AutoSilentGodView)
            {
                std::vector<FVector> offsets;
                if (AutoSilentGodViewFake)
                {
                    offsets = {
                        {0, 0, 50}, {0, 0, 100}, {0, 0, 120},
                        {50, 0, 0}, {-50, 0, 0}, {100, 0, 0}, {-100, 0, 0},
                        {0, 50, 0}, {0, -50, 0}, {0, 100, 0}, {0, -100, 0}
                    };
                }
                else
                {
                    offsets = {
                        {0, 0, 120}, {0, 100, 0}, {0, -100, 0}, {100, 0, 0}, {-100, 0, 0}
                    };
                }

                for (const auto &offset : offsets)
                {
                    if (localController->LineOfSightTo(m_Player, originalMuzzlePosition + offset, true))
                    {
                        isVisible = true;
                        candidateOffset = offset;
                        break;
                    }
                }
            }

            if (!isVisible)
                continue;
        }

        if (candidateScore < bestScore)
        {
            bestScore = candidateScore;
            Target = m_Player;
            bestSilentOffset = candidateOffset;
        }
    }

    if (Target)
    {
        IsSilentVisibleValueX = bestSilentOffset.X;
        IsSilentVisibleValueY = bestSilentOffset.Y;
        IsSilentVisibleValueZ = bestSilentOffset.Z;
    }

    return Target;
}


void hShootBulletInner_Impl(USTExtraShootWeaponComponent *ShootComponent, FVector BulletStart, FRotator BulletRotations, ASTExtraShootWeapon *Weapons, int Unknown, decltype(oShootBulletInner) origFn)
{
    static thread_local bool s_inShootHook = false;
    if (s_inShootHook || !origFn)
    {
        if (origFn)
            origFn(ShootComponent, BulletStart, BulletRotations, Weapons, Unknown);
        return;
    }
    s_inShootHook = true;

    if (!isObjectInvalid(g_PlayerController) && !isObjectInvalid(g_PlayerCharacter) && Tools::IsPtrValid(ShootComponent))
    {
        if ((AimEnable && (AimMode == 1 || AimMode == 2 || AimMode == 3)) || FixFakeDamage)
        {
            ASTExtraPlayerCharacter *Target = GetBestLineTarget();
            if (!isObjectInvalid(Target))
            {
                auto WeaponMgr = g_PlayerCharacter->WeaponManagerComponent;
                auto CurrentWeaponReplicated = Tools::IsPtrValid(WeaponMgr) ? (ASTExtraShootWeapon *)WeaponMgr->CurrentWeaponReplicated : nullptr;
                if (!isObjectInvalid(CurrentWeaponReplicated))
                {
                    float BulletFireSpeed = CurrentWeaponReplicated->GetBulletFireSpeedFromEntity();
                    FVector TargetAimPosition{};
                    if (ComputeTargetAimPos(Target, BulletFireSpeed, TargetAimPosition))
                    {
                        // Keep BulletStart at weapon muzzle & leave CameraCache untouched to avoid server ShootPoint termination
                        bool allowShotLock = true;
                        if (FixFakeDamage && !VisCheck && !AutoSilentGodView)
                        {
                            allowShotLock = g_PlayerController->LineOfSightTo(Target, BulletStart, true);
                        }
                        if (allowShotLock)
                        {
                            ApplyAimHumanize(BulletStart, TargetAimPosition); // Fix #55
                            FVector ShootDirection = TargetAimPosition - BulletStart;
                            float shootLenSq = ShootDirection.X * ShootDirection.X + ShootDirection.Y * ShootDirection.Y + ShootDirection.Z * ShootDirection.Z;
                            if (shootLenSq > 0.0001f)
                            {
                                FRotator RotDirection = MakeRotFromX(ShootDirection);
                                BulletRotations = RotDirection;
                            }
                        }

                        static long long s_lastAim23LogMs = 0;
                        long long nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
                        if (nowMs - s_lastAim23LogMs >= 1000)
                        {
                            s_lastAim23LogMs = nowMs;
                            __android_log_print(ANDROID_LOG_INFO, "GhopGhop", "[Aim%d] ShootBulletInner rot-locked dist=%.1fm", AimMode, g_PlayerCharacter->GetDistanceTo(Target) / 100.f);
                        }
                    }
                }
            }
        }
    }

    origFn(ShootComponent, BulletStart, BulletRotations, Weapons, Unknown);
    s_inShootHook = false;
}

void hUpdateVolley(USTExtraShootWeaponComponent *ShootComponent, const FVector &TargetLoc, FVector *StartLoc, FRotator *BulletRot, FVector *BulletDir)
{
    FVector patchedTarget = TargetLoc;
    bool hasTarget = false;
    FVector targetAimPos{};
    float lockedDistM = 0.f;

    if (!isObjectInvalid(g_PlayerController) && !isObjectInvalid(g_PlayerCharacter) && Tools::IsPtrValid(ShootComponent))
    {
        if (AimEnable && (AimMode == 1 || AimMode == 3))
        {
            ASTExtraPlayerCharacter *Target = GetBestLineTarget();
            if (!isObjectInvalid(Target))
            {
                auto WeaponMgr = g_PlayerCharacter->WeaponManagerComponent;
                auto CurrentWeaponReplicated = Tools::IsPtrValid(WeaponMgr) ? (ASTExtraShootWeapon *)WeaponMgr->CurrentWeaponReplicated : nullptr;
                if (!isObjectInvalid(CurrentWeaponReplicated))
                {
                    float BulletFireSpeed = CurrentWeaponReplicated->GetBulletFireSpeedFromEntity();
                    if (ComputeTargetAimPos(Target, BulletFireSpeed, targetAimPos))
                    {
                        bool allowShotLock = true;
                        if (FixFakeDamage && !VisCheck && !AutoSilentGodView)
                        {
                            FVector losOrigin = Tools::IsPtrValid(StartLoc) ? *StartLoc : FVector{};
                            if (losOrigin.X == 0.f && losOrigin.Y == 0.f && losOrigin.Z == 0.f && Tools::IsPtrValid(g_PlayerController->PlayerCameraManager))
                                losOrigin = g_PlayerController->PlayerCameraManager->CameraCache.POV.Location;
                            allowShotLock = g_PlayerController->LineOfSightTo(Target, losOrigin, true);
                        }
                        if (allowShotLock)
                        {
                            FVector volleyOrigin = Tools::IsPtrValid(StartLoc) ? *StartLoc : FVector{};
                            if (volleyOrigin.X == 0.f && volleyOrigin.Y == 0.f && volleyOrigin.Z == 0.f &&
                                Tools::IsPtrValid(g_PlayerController->PlayerCameraManager))
                                volleyOrigin = g_PlayerController->PlayerCameraManager->CameraCache.POV.Location;
                            ApplyAimHumanize(volleyOrigin, targetAimPos); // Fix #55
                            patchedTarget = targetAimPos;
                            hasTarget = true;
                            lockedDistM = g_PlayerCharacter->GetDistanceTo(Target) / 100.f;
                        }
                    }
                }
            }
        }
    }

    if (oUpdateVolley)
        oUpdateVolley(ShootComponent, patchedTarget, StartLoc, BulletRot, BulletDir);

    if (hasTarget && Tools::IsPtrValid(BulletRot) && Tools::IsPtrValid(BulletDir))
    {
        FVector origin{};
        if (Tools::IsPtrValid(StartLoc))
            origin = *StartLoc;
        if (origin.X == 0.f && origin.Y == 0.f && origin.Z == 0.f && Tools::IsPtrValid(g_PlayerController->PlayerCameraManager))
            origin = g_PlayerController->PlayerCameraManager->CameraCache.POV.Location;

        FVector dir = targetAimPos - origin;
        float len = std::sqrt(dir.X * dir.X + dir.Y * dir.Y + dir.Z * dir.Z);
        if (len > 0.001f)
        {
            dir.X /= len;
            dir.Y /= len;
            dir.Z /= len;
            *BulletDir = dir;
            *BulletRot = MakeRotFromX(dir);

            static long long s_lastNativeAim1LogMs = 0;
            long long nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
            if (nowMs - s_lastNativeAim1LogMs >= 1000)
            {
                s_lastNativeAim1LogMs = nowMs;
                __android_log_print(ANDROID_LOG_INFO, "GhopGhop", "[Aim%d] Native UpdateVolley locked dist=%.1fm", AimMode, lockedDistM);
            }
        }
    }
}

void hShootBulletInner(USTExtraShootWeaponComponent *ShootComponent, FVector BulletStart, FRotator BulletRotations, ASTExtraShootWeapon *Weapons, int Unknown)
{
    hShootBulletInner_Impl(ShootComponent, BulletStart, BulletRotations, Weapons, Unknown, oShootBulletInner);
}

void hShootBulletInner_VTable(USTExtraShootWeaponComponent *ShootComponent, FVector BulletStart, FRotator BulletRotations, ASTExtraShootWeapon *Weapons, int Unknown)
{
    hShootBulletInner_Impl(ShootComponent, BulletStart, BulletRotations, Weapons, Unknown, oShootBulletInner_VTable);
}


void RunMemoryFeatures();
void GhopPublishEspOnGameThread(int ScreenWidth, int ScreenHeight);

void ProcessEventModule(AHUD *HUD, int ScreenWidth, int ScreenHeight)
{
    g_FrameActorEpoch++;
    auto GWorld = GetWorld();
    if (!isObjectInvalid(GWorld))
    {
        ASTExtraPlayerController *foundController = nullptr;
        UNetDriver *NetDriver = GWorld->NetDriver;
        if (Tools::IsPtrValid(NetDriver))
        {
            UNetConnection *ServerConnection = NetDriver->ServerConnection;
            if (Tools::IsPtrValid(ServerConnection))
            {
                // Fix #47: verify actual UObject class before casting to ASTExtraPlayerController.
                // In lobby, ServerConnection->PlayerController can be a different APlayerController
                // subclass; reading match-only offsets (e.g. SpectatorComponent @0xDC8) crashes MainThread-UE4.
                UObject *pcObj = ServerConnection->PlayerController;
                if (!isObjectInvalid(pcObj) && pcObj->IsA(ASTExtraPlayerController::StaticClass()))
                    foundController = (ASTExtraPlayerController *)pcObj;
            }
        }
        g_PlayerController = foundController;

        ASTExtraPlayerCharacter *foundCharacter = nullptr;
        if (!isObjectInvalid(g_PlayerController))
        {
            APawn *ackPawn = g_PlayerController->AcknowledgedPawn;
            if (!isObjectInvalid(ackPawn) && ackPawn->IsA(ASTExtraPlayerCharacter::StaticClass()) &&
                ((ASTExtraPlayerCharacter *)ackPawn)->PlayerKey == g_PlayerController->PlayerKey)
            {
                foundCharacter = (ASTExtraPlayerCharacter *)ackPawn;
            }
            else
            {
                std::vector<ASTExtraPlayerCharacter *> PlayerCharacter;
                GetAllActors(PlayerCharacter);
                for (auto Actor : PlayerCharacter)
                {
                    if (isObjectInvalid(Actor) || !Actor->IsA(ASTExtraPlayerCharacter::StaticClass()))
                        continue;
                    if (Actor->PlayerKey == g_PlayerController->PlayerKey)
                    {
                        foundCharacter = Actor;
                        break;
                    }
                }
            }
        }
        g_PlayerCharacter = foundCharacter;

        if (!isObjectInvalid(g_PlayerCharacter) && !isObjectInvalid(g_PlayerController))
        {
            // Execute all memory/weapon/camera features safely on GameThread (eliminates background pthread UAF)
            RunMemoryFeatures();

            bool wantAutoFireHold = false;
            if (AutoFire && Tools::IsPtrValid(g_PlayerCharacter->RootComponent))
            {
                ASTExtraPlayerCharacter *Target = GetBestLineTarget();
                auto WeaponManagerComponent = g_PlayerCharacter->WeaponManagerComponent;
                if (Tools::IsPtrValid(WeaponManagerComponent))
                {
                    auto propSlot = WeaponManagerComponent->GetCurrentUsingPropSlot();
                    if ((int)propSlot.GetValue() >= 1 && (int)propSlot.GetValue() <= 3)
                    {
                        auto CurrentWeaponReplicated = (ASTExtraShootWeapon *)WeaponManagerComponent->CurrentWeaponReplicated;
                        auto ShootWeaponComponent = (!isObjectInvalid(CurrentWeaponReplicated)) ? CurrentWeaponReplicated->ShootWeaponComponent : nullptr;
                        if (!isObjectInvalid(CurrentWeaponReplicated) && !isObjectInvalid(ShootWeaponComponent))
                        {
                            bool canFire = !isObjectInvalid(Target) && Tools::IsPtrValid(Target->RootComponent) && !Target->IsInvincible;
                            if (canFire && !VisCheck && Tools::IsPtrValid(g_PlayerController->PlayerCameraManager))
                            {
                                FVector camLoc = g_PlayerController->PlayerCameraManager->CameraCache.POV.Location;
                                canFire = g_PlayerController->LineOfSightTo(Target, camLoc, true);
                            }

                            // Fix #56: Smart Fire-Macro Burst Limiter — human tap-fire
                            // cadence (release fire for a short pause every N rounds)
                            static int s_burstRounds = 0;
                            static double s_burstPauseUntil = 0.0;
                            double nowBurst = GhopOverlay::GetMonotonicSeconds();
                            bool burstPause = (AutoFireBurst && nowBurst < s_burstPauseUntil);
                            if (canFire && !burstPause)
                            {
                                wantAutoFireHold = true;
                                g_PlayerController->bIsPressingFireBtn = true;
                                g_PlayerController->OnPressFire();
                                AutoFireModules = false;
                                if (AutoFireBurst)
                                {
                                    int rounds = std::max(1, AutoFireBurstRounds);
                                    if (++s_burstRounds >= rounds)
                                    {
                                        s_burstRounds = 0;
                                        s_burstPauseUntil = nowBurst + std::max(0.05f, AutoFireBurstPause);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (!wantAutoFireHold && !AutoFireModules)
            {
                g_PlayerController->bIsPressingFireBtn = false;
                g_PlayerController->OnReleaseFire();
                AutoFireModules = true;
            }
        }
    }
    else
    {
        g_PlayerController = nullptr;
        g_PlayerCharacter = nullptr;
    }
    GhopPublishEspOnGameThread(ScreenWidth, ScreenHeight);
}


#include "DrawESP.hpp"

static bool g_TouchDidDragScroll = false;

// Thumb-friendly swipe scroll inside scrollable child panels
static void GhopApplyTouchScroll()
{
    ImGuiWindow *win = ImGui::GetCurrentWindow();
    if (!win || win->ScrollMax.y <= 0.0f)
        return;

    static ImGuiID s_scrollWinId = 0;
    static float s_touchStartX = 0.0f;
    static float s_touchStartY = 0.0f;
    static float s_scrollStartY = 0.0f;
    static bool s_touchTracking = false;

    ImGuiIO &io = ImGui::GetIO();
    float sbW = ImGui::GetStyle().ScrollbarSize;
    ImVec2 wMin = win->Pos;
    ImVec2 wMax(win->Pos.x + win->Size.x - sbW, win->Pos.y + win->Size.y);
    bool inBody = (io.MousePos.x >= wMin.x && io.MousePos.x <= wMax.x &&
                   io.MousePos.y >= wMin.y && io.MousePos.y <= wMax.y);

    if (ImGui::IsMouseClicked(0) && inBody &&
        ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem))
    {
        s_scrollWinId = win->ID;
        s_touchTracking = true;
        g_TouchDidDragScroll = false;
        s_touchStartX = io.MousePos.x;
        s_touchStartY = io.MousePos.y;
        s_scrollStartY = win->Scroll.y;
    }

    if (s_touchTracking && s_scrollWinId == win->ID)
    {
        if (ImGui::IsMouseDown(0))
        {
            float dy = io.MousePos.y - s_touchStartY;
            float dx = io.MousePos.x - s_touchStartX;
            if (!g_TouchDidDragScroll && fabsf(dy) > 10.0f && fabsf(dy) > fabsf(dx) * 1.25f)
            {
                g_TouchDidDragScroll = true;
                ImGui::ClearActiveID();
            }
            if (g_TouchDidDragScroll)
            {
                float nextScroll = s_scrollStartY - dy;
                if (nextScroll < 0.0f) nextScroll = 0.0f;
                if (nextScroll > win->ScrollMax.y) nextScroll = win->ScrollMax.y;
                ImGui::SetScrollY(nextScroll);
            }
        }
        else if (!ImGui::IsMouseReleased(0))
        {
            s_touchTracking = false;
            g_TouchDidDragScroll = false;
            s_scrollWinId = 0;
        }
    }
}

// Modern Slate-Glass toggle switch with optional SAFE (1) / RISK (2) badge
static bool GhopToggle(const char *label, bool *v, int safetyLevel = 0)
{
    ImGui::PushID(label);
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList *dl = ImGui::GetWindowDrawList();
    float h = 18.0f;
    float w = 34.0f;
    float r = h * 0.5f;

    bool clicked = ImGui::InvisibleButton("##sw", ImVec2(w, h));
    if (clicked && !g_TouchDidDragScroll)
        *v = !*v;

    ImU32 bgCol = *v ? IM_COL32(0, 229, 255, 255) : IM_COL32(37, 48, 66, 255);
    ImU32 borderCol = *v ? IM_COL32(56, 238, 255, 255) : IM_COL32(54, 70, 96, 255);
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), bgCol, r);
    dl->AddRect(p, ImVec2(p.x + w, p.y + h), borderCol, r, 0, 1.0f);

    float kx = *v ? (p.x + w - r) : (p.x + r);
    dl->AddCircleFilled(ImVec2(kx, p.y + r), r - 2.5f, *v ? IM_COL32(255, 255, 255, 255) : IM_COL32(150, 165, 188, 255));

    ImGui::SameLine(0.0f, 8.0f);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);

    if (safetyLevel != 0)
    {
        float availMaxX = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
        ImU32 dotCol = (safetyLevel == 1) ? IM_COL32(25, 216, 117, 255) : IM_COL32(255, 46, 84, 255);
        ImU32 txtU32 = (safetyLevel == 1) ? IM_COL32(25, 216, 117, 255) : IM_COL32(255, 62, 98, 255);
        const char *tag = (safetyLevel == 1) ? "SAFE" : "RISK";
        float tagW = ImGui::CalcTextSize(tag).x + 14.0f;
        float tagX = availMaxX - tagW - 2.0f;
        if (tagX > ImGui::GetItemRectMax().x + 4.0f)
        {
            dl->AddCircleFilled(ImVec2(tagX + 4.0f, p.y + r), 3.2f, dotCol);
            dl->AddText(ImVec2(tagX + 11.0f, p.y + 1.0f), txtU32, tag);
        }
    }

    ImGui::PopID();
    return clicked;
}

static void GhopApplyImGuiStyleAndFonts()
{
    ImGuiStyle &style = ImGui::GetStyle();

    style.ScrollbarSize = 22.0f;
    style.ScrollbarRounding = 10.0f;
    style.ScaleAllSizes(1.0f);
    style.WindowPadding = ImVec2(12, 12);
    style.WindowRounding = 12.0f;
    style.WindowBorderSize = 1.0f;
    style.FramePadding = ImVec2(8, 5);
    style.ItemSpacing = ImVec2(8, 7);
    style.DisplayWindowPadding = ImVec2(22, 22);
    style.DisplaySafeAreaPadding = ImVec2(4, 4);
    style.AntiAliasedLines = true;
    style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
    style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
    style.ChildBorderSize = 1.0f;
    style.ChildRounding = 10.0f;
    style.FrameRounding = 6.0f;
    style.GrabRounding = 6.0f;
    style.GrabMinSize = 14.0f;
    style.PopupRounding = 8.0f;

    // 2027 Slate-Glass + Crimson/Cyan Theme
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.043f, 0.055f, 0.078f, 0.92f);
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.075f, 0.098f, 0.141f, 0.92f);
    style.Colors[ImGuiCol_PopupBg] = ImVec4(0.065f, 0.085f, 0.125f, 0.96f);
    style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.055f, 0.075f, 0.110f, 0.72f);
    style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.000f, 0.720f, 0.880f, 0.75f);
    style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.000f, 0.898f, 1.000f, 0.92f);
    style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(1.000f, 0.180f, 0.329f, 1.00f);
    style.Colors[ImGuiCol_Border] = ImVec4(0.149f, 0.196f, 0.282f, 0.90f);
    style.Colors[ImGuiCol_Separator] = ImVec4(0.137f, 0.184f, 0.267f, 0.85f);

    style.Colors[ImGuiCol_TitleBg] = ImVec4(0.055f, 0.070f, 0.102f, 1.00f);
    style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.055f, 0.070f, 0.102f, 1.00f);

    style.Colors[ImGuiCol_Text] = ImVec4(0.929f, 0.949f, 0.969f, 1.00f);
    style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.424f, 0.478f, 0.576f, 1.00f);

    style.Colors[ImGuiCol_CheckMark] = ImVec4(0.000f, 0.898f, 1.000f, 1.00f);
    style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.000f, 0.898f, 1.000f, 0.90f);
    style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.220f, 0.933f, 1.000f, 1.00f);

    style.Colors[ImGuiCol_Button] = ImVec4(0.094f, 0.129f, 0.188f, 1.00f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.137f, 0.188f, 0.275f, 1.00f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(1.000f, 0.180f, 0.329f, 1.00f);

    style.Colors[ImGuiCol_Header] = ImVec4(0.106f, 0.149f, 0.220f, 0.95f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.141f, 0.200f, 0.294f, 1.00f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.180f, 0.250f, 0.360f, 1.00f);

    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.098f, 0.133f, 0.192f, 1.00f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.133f, 0.180f, 0.259f, 1.00f);
    style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.157f, 0.216f, 0.306f, 1.00f);

    style.Colors[ImGuiCol_Tab] = ImVec4(0.086f, 0.118f, 0.173f, 0.85f);
    style.Colors[ImGuiCol_TabHovered] = ImVec4(0.850f, 0.145f, 0.275f, 0.85f);
    style.Colors[ImGuiCol_TabActive] = ImVec4(1.000f, 0.180f, 0.329f, 0.95f);
    style.Colors[ImGuiCol_TabUnfocused] = ImVec4(0.086f, 0.118f, 0.173f, 0.70f);
    style.Colors[ImGuiCol_TabUnfocusedActive] = ImVec4(1.000f, 0.180f, 0.329f, 0.85f);

    ImGuiIO &io = ImGui::GetIO();
    static const ImWchar icons_ranges[] = {ICON_MIN_FA, ICON_MAX_FA, 0};

    ImFontConfig base_cfg;
    base_cfg.FontDataOwnedByAtlas = false;

    ImFontConfig font_cfg;
    font_cfg.FontDataOwnedByAtlas = false;

    ImFontConfig icons_config;
    icons_config.MergeMode = true;
    icons_config.PixelSnapH = true;
    icons_config.OversampleH = 2;
    icons_config.OversampleV = 2;
    icons_config.FontDataOwnedByAtlas = false;

    ImFont *mainFnt = io.Fonts->AddFontFromMemoryTTF((void *)Custom_data, Custom_size, 20.0f, &base_cfg, io.Fonts->GetGlyphRangesDefault());
    io.Fonts->AddFontFromMemoryTTF((void *)fontAwesome, sizeof(fontAwesome), 18.0f, &icons_config, icons_ranges);
    if (mainFnt)
        io.FontDefault = mainFnt;

    font2 = io.Fonts->AddFontFromMemoryTTF((void *)voidespfont, sizeof(voidespfont), 10.0f, &font_cfg);

    ImFontConfig cfg;
    float effDensity = (density > 0) ? (float)density : 420.0f;
    cfg.SizePixels = std::max(13.0f, effDensity / 20.0f);
    io.Fonts->AddFontDefault(&cfg);
}

static void DrawSafeStatusHUD(int w, int h);

// Bounding boxes (in view pixel space) of active ImGui interactive UI so touches on the
// menu or Dynamic Island toggle are consumed and never click through to game buttons behind.
static std::atomic<bool> g_UiBlockIslandActive{false};
static std::atomic<bool> g_UiBlockMenuActive{false};
static float g_UiBlockIslandRect[4] = {0.f, 0.f, 0.f, 0.f};
static float g_UiBlockMenuRect[4] = {0.f, 0.f, 0.f, 0.f};
static std::mutex g_UiBlockMutex;

static bool GhopPointInUiBlock(float tx, float ty)
{
    bool hasIsland = g_UiBlockIslandActive.load(std::memory_order_acquire);
    bool hasMenu = g_UiBlockMenuActive.load(std::memory_order_acquire);
    if (!hasIsland && !hasMenu)
        return false;
    std::lock_guard<std::mutex> lock(g_UiBlockMutex);
    if (hasIsland &&
        tx >= g_UiBlockIslandRect[0] && tx <= g_UiBlockIslandRect[2] &&
        ty >= g_UiBlockIslandRect[1] && ty <= g_UiBlockIslandRect[3])
        return true;
    if (hasMenu &&
        tx >= g_UiBlockMenuRect[0] && tx <= g_UiBlockMenuRect[2] &&
        ty >= g_UiBlockMenuRect[1] && ty <= g_UiBlockMenuRect[3])
        return true;
    return false;
}

static void GhopRenderMenuAndHUD(int viewW, int viewH, const GhopIslandSnapshot &islandSnap,
                                 const GhopGameInfoSnapshot &giSnap, bool streamMode,
                                 float invScaleX, float invScaleY)
{
    g_UiBlockIslandActive.store(false, std::memory_order_release);
    g_UiBlockMenuActive.store(false, std::memory_order_release);

    RenderGameInformationUI(giSnap, streamMode || !HideESP);
    if (streamMode || !HideESP)
        DrawSafeStatusHUD(viewW, viewH);

    ImGuiIO &Io = ImGui::GetIO();
    if (!Io.MouseDown[0] && !Io.MouseReleased[0])
        g_TouchDidDragScroll = false;

    if (DrawMenu)
{
    if (!gayonan)
    {
        static char s[64];
        std::string Status;
        bool accesss = false;
    
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 1.0f)); // Koyu gri, %50 opak                                                      // FramePadding'i değiştirme
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(5, 5));
        static auto activekey = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysAutoResize;
        ImGui::SetNextWindowPos(ImVec2(Io.DisplaySize.x * 0.5f, Io.DisplaySize.y * 0.5f), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));

        if (ImGui::Begin(OBFUSCATE("Active hack"), &gayonan, activekey))
        {
            {
                ImVec2 wp = ImGui::GetWindowPos();
                ImVec2 ws = ImGui::GetWindowSize();
                std::lock_guard<std::mutex> lock(g_UiBlockMutex);
                g_UiBlockMenuRect[0] = wp.x;
                g_UiBlockMenuRect[1] = wp.y;
                g_UiBlockMenuRect[2] = wp.x + ws.x;
                g_UiBlockMenuRect[3] = wp.y + ws.y;
                g_UiBlockMenuActive.store(true, std::memory_order_release);
            }
            ImGui::Spacing();
            ImGui::Text(OBFUSCATE("Key:")); 
            ImGui::SameLine();
            HelpMarkerMultiply("Enter your VIP key here");
            ImGui::SameLine();
             
            ImGui::PushItemWidth(322);
            if (HideKey)
                ImGui::InputText(OBFUSCATE("##KeyLogin"), s, sizeof s);
            else
                ImGui::InputTextWithHint(OBFUSCATE("##HideKeyLogin"), (OBFUSCATE("Enter your key...")), s, IM_ARRAYSIZE(s), ImGuiInputTextFlags_Password);

            ImGui::SameLine();
            if (ImGui::Button(OBFUSCATE(ICON_FA_EYE), ImVec2(30, 29)))
                HideKey = !HideKey;

            ImGui::Spacing();
            ImGui::Spacing();

          if (ImGui::Button(OBFUSCATE("Paste"), {206.f, 31.f}))
{
    auto key = getClipboardText();
    strncpy(s, key.c_str(), sizeof s);
}

ImGui::SameLine();
if (ImGui::Button(OBFUSCATE("Login"), {206.f, 31.f}))
{               
    std::string Access = s;
    std::string lisans = AddEmulatorID(Access.c_str(), Access.c_str());

    CheckAccess = Auth::check(Access.c_str(), lisans.c_str());
    CheckAccess2 = Auth::license(Access.c_str());

    if (!Auth::ServerConnection())
    {
        if (CheckAccess && CheckAccess2 == 1)
        {
            gayonan = 1;
        }
        else
        {
            gayonan = 0;
            accesss = true;
        }
    }
    else
    {
        CustomMessageBox(8, oxorany("Warning"), oxorany("Server connection error. \nPlease restart Game"));
        DrawMenu = false;
        gayonan = 0;
        accesss = true;
    }
}
            ImGui::Spacing();
            if (ImGui::Button(OBFUSCATE("Get Key"), {419, 31.f}))
            {
                OpenURL(OBFUSCATE("https://t.me/ByHAXBEY"));
            }
             ImGui::Spacing();
            ImGui::PopItemWidth();
            ImGui::End();
        }
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
    }
    else
    {    

        if (!opened)
        {
            opened = true;
            ShowMenu = false;
        }

        static float s_menuAnim = 0.0f;
        static float s_islandRipple = 0.0f;
        float dtAnim = std::min(Io.DeltaTime, 0.05f);
        const float animSpeed = 6.2f;
        s_menuAnim = ShowMenu
            ? std::min(s_menuAnim + dtAnim * animSpeed, 1.0f)
            : std::max(s_menuAnim - dtAnim * animSpeed, 0.0f);
        if (s_islandRipple > 0.0f)
            s_islandRipple = std::max(0.0f, s_islandRipple - dtAnim * 2.6f);

        float menuEase = 1.0f - powf(1.0f - s_menuAnim, 3.0f);
        float t1 = s_menuAnim - 1.0f;
        float menuSpring = ShowMenu
            ? (1.0f + 1.45f * t1 * t1 * t1 + 0.45f * t1 * t1)
            : menuEase;

        ImDrawList *fgDraw = ImGui::GetForegroundDrawList();
        DynamicIslandRect islandGeo = DrawDynamicIslandCounter(
            fgDraw,
            viewW,
            islandSnap,
            ShowMenu || (s_menuAnim > 0.01f),
            TotalEnemy,
            HideESP,
            streamMode,
            invScaleX,
            invScaleY);

        if (islandGeo.width > 0.0f && islandGeo.height > 0.0f)
        {
            if (s_islandRipple > 0.01f && fgDraw)
            {
                float rp = 1.0f - s_islandRipple;
                float rExpand1 = rp * 26.0f;
                float rExpand2 = rp * 42.0f;
                int a1 = (int)(s_islandRipple * 185.0f);
                int a2 = (int)(s_islandRipple * 110.0f);
                float hw = islandGeo.width * 0.5f;
                float hh = islandGeo.height * 0.5f;
                float baseR = hh;
                fgDraw->AddRect(
                    ImVec2(islandGeo.center.x - hw - rExpand1, islandGeo.center.y - hh - rExpand1 * 0.55f),
                    ImVec2(islandGeo.center.x + hw + rExpand1, islandGeo.center.y + hh + rExpand1 * 0.55f),
                    IM_COL32(0, 229, 255, a1), baseR + rExpand1 * 0.55f, 0, 2.0f);
                fgDraw->AddRect(
                    ImVec2(islandGeo.center.x - hw - rExpand2, islandGeo.center.y - hh - rExpand2 * 0.55f),
                    ImVec2(islandGeo.center.x + hw + rExpand2, islandGeo.center.y + hh + rExpand2 * 0.55f),
                    IM_COL32(255, 46, 84, a2), baseR + rExpand2 * 0.55f, 0, 1.5f);
            }

            float hitW = islandGeo.width + 18.0f;
            float hitH = islandGeo.height + 16.0f;
            float islX = islandGeo.center.x - hitW * 0.5f;
            float islY = islandGeo.center.y - hitH * 0.5f;
            {
                std::lock_guard<std::mutex> lock(g_UiBlockMutex);
                g_UiBlockIslandRect[0] = islX;
                g_UiBlockIslandRect[1] = islY;
                g_UiBlockIslandRect[2] = islX + hitW;
                g_UiBlockIslandRect[3] = islY + hitH;
                g_UiBlockIslandActive.store(true, std::memory_order_release);
            }
            ImGui::SetNextWindowPos(ImVec2(islX, islY), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(hitW, hitH), ImGuiCond_Always);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
            if (ImGui::Begin(OBFUSCATE("##DynamicIslandMenu"), nullptr,
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse |
                ImGuiWindowFlags_NoBackground))
            {
                if (ImGui::InvisibleButton(OBFUSCATE("##IslandToggle"), ImVec2(hitW, hitH)))
                {
                    ShowMenu = !ShowMenu;
                    s_islandRipple = 1.0f;
                }
            }
            ImGui::End();
            ImGui::PopStyleVar(2);
        }

        if (ShowMenu || s_menuAnim > 0.01f)
        {
            float startW = (islandGeo.width > 0.0f) ? islandGeo.width : 200.0f;
            float startH = (islandGeo.height > 0.0f) ? islandGeo.height : 32.0f;
            float startX = (islandGeo.width > 0.0f) ? (islandGeo.center.x - startW * 0.5f) : (viewW * 0.5f - 100.0f);
            float startY = (islandGeo.height > 0.0f) ? (islandGeo.center.y - startH * 0.5f) : 26.0f;
            float islandClearY = (islandGeo.bottomY > 0.0f) ? (islandGeo.bottomY + 10.0f) : 68.0f;

            float targetW = std::min(860.0f, (float)viewW * 0.92f);
            float targetH = std::min(620.0f, std::max(360.0f, (float)viewH - islandClearY - 6.0f));
            float targetX = viewW * 0.5f - targetW * 0.5f;
            float targetY = std::max(islandClearY, (viewH - targetH) * 0.5f);
            if (targetY + targetH > (float)viewH - 6.0f)
                targetY = std::max(islandClearY, (float)viewH - targetH - 6.0f);

            float curMenuW = std::max(startW, startW + (targetW - startW) * menuSpring);
            float curMenuH = std::max(startH, startH + (targetH - startH) * menuSpring);
            float curMenuX = startX + (targetX - startX) * menuEase - (curMenuW - (startW + (targetW - startW) * menuEase)) * 0.5f;
            float curMenuY = startY + (targetY - startY) * menuEase;
            float menuAlpha = std::max(0.05f, std::min(1.0f, menuEase * 1.15f));

            if (s_menuAnim < 0.99f && fgDraw)
            {
                float fxAlpha = sinf(menuEase * 3.14159f);
                int beamA = (int)(fxAlpha * 170.0f);
                int glowA = (int)(fxAlpha * 145.0f);
                if (islandGeo.bottomY > 0.0f && curMenuY > islandGeo.bottomY)
                {
                    fgDraw->AddLine(
                        ImVec2(islandGeo.center.x, islandGeo.bottomY),
                        ImVec2(curMenuX + curMenuW * 0.5f, curMenuY),
                        IM_COL32(0, 229, 255, beamA), 2.5f);
                }
                fgDraw->AddRect(
                    ImVec2(curMenuX - 3.0f, curMenuY - 3.0f),
                    ImVec2(curMenuX + curMenuW + 3.0f, curMenuY + curMenuH + 3.0f),
                    IM_COL32(255, 46, 84, glowA), 14.0f, 0, 2.2f);
            }

            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(7, 4));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12.0f + std::max(0.0f, 1.0f - menuEase) * 8.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, menuAlpha);

            auto MenuFlags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove;
            if (!ShowMenu)
                MenuFlags |= ImGuiWindowFlags_NoInputs;

            static ImVec4 active = ImVec4(1.000f, 0.180f, 0.329f, 1.00f);
            static ImVec4 inactive = ImVec4(0.075f, 0.098f, 0.141f, 0.65f);
            ImVec4 slateCardBg = ImVec4(0.075f, 0.098f, 0.141f, 0.92f);

            ImGui::SetNextWindowSize(ImVec2(curMenuW, curMenuH), ImGuiCond_Always);
            ImGui::SetNextWindowPos(ImVec2(curMenuX, curMenuY), ImGuiCond_Always);
            if (ShowMenu)
            {
                std::lock_guard<std::mutex> lock(g_UiBlockMutex);
                g_UiBlockMenuRect[0] = curMenuX;
                g_UiBlockMenuRect[1] = curMenuY;
                g_UiBlockMenuRect[2] = curMenuX + curMenuW;
                g_UiBlockMenuRect[3] = curMenuY + curMenuH;
                g_UiBlockMenuActive.store(true, std::memory_order_release);
            }

            if (ImGui::Begin(OBFUSCATE("#####GhopGhopBegin"), &opened, MenuFlags))
            {
                if (CheckAccess && CheckAccess2 == 1 && menuEase > 0.22f)
                {
                    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
                    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
                    ImGui::BeginChild(OBFUSCATE("###AllLeft"), ImVec2(162, 0), false);
                    {
                        // Top Crimson Brand Badge
                        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(1.000f, 0.180f, 0.329f, 0.95f));
                        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
                        ImGui::BeginChild(OBFUSCATE("###Title"), ImVec2(158, 46), true);
                        {
                            ImGui::SetCursorPos(ImVec2(14, 13));
                            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), OBFUSCATE(ICON_FA_SKULL "  GhopGhop 4.7"));
                        }
                        ImGui::EndChild();
                        ImGui::PopStyleColor();
                        ImGui::PopStyleVar();

                        ImGui::Spacing();

                        ImGui::PushStyleColor(ImGuiCol_ChildBg, slateCardBg);
                        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
                        ImGui::BeginChild(OBFUSCATE("###Buttons"), ImVec2(158, 368), true);
                        {
                            GhopApplyTouchScroll();
                            ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.08f, 0.5f));
                            ImGui::PushStyleColor(ImGuiCol_Button, tab == 0 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE(ICON_FA_NEWSPAPER "  Main"), ImVec2(138, 33)))
                                tab = 0;

                            ImGui::PushStyleColor(ImGuiCol_Button, tab == 1 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE(ICON_FA_EYE "  Visuals"), ImVec2(138, 33)))
                                tab = 1;

                            ImGui::PushStyleColor(ImGuiCol_Button, tab == 2 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE(ICON_FA_CROSSHAIRS "  Aimbot"), ImVec2(138, 33)))
                                tab = 2;

                            ImGui::PushStyleColor(ImGuiCol_Button, tab == 3 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE(ICON_FA_SKULL "  Memory"), ImVec2(138, 33)))
                                tab = 3;

                            ImGui::PushStyleColor(ImGuiCol_Button, tab == 4 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE(ICON_FA_COG "  Settings"), ImVec2(138, 33)))
                                tab = 4;

                            ImGui::PushStyleColor(ImGuiCol_Button, tab == 5 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE(ICON_FA_FILE_CODE "  Configs"), ImVec2(138, 33)))
                                tab = 5;

                            ImGui::PushStyleColor(ImGuiCol_Button, tab == 6 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE(ICON_FA_BUG "  Debug"), ImVec2(138, 33)))
                                tab = 6;

                            ImGui::PushStyleColor(ImGuiCol_Button, tab == 7 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE(ICON_FA_USER "  Guest"), ImVec2(138, 33)))
                                tab = 7;

                            ImGui::PopStyleColor(8);
                            ImGui::PopStyleVar();
                        }
                        ImGui::EndChild();

                        ImGui::Spacing();

                        ImGui::BeginChild(OBFUSCATE("###KeyInfo"), ImVec2(158, 0), true);
                        {
                            bool inMatch = (!isObjectInvalid(g_PlayerCharacter) && !isObjectInvalid(g_PlayerController));
                            ImDrawList *kdl = ImGui::GetWindowDrawList();
                            ImVec2 kp = ImGui::GetCursorScreenPos();
                            kdl->AddCircleFilled(ImVec2(kp.x + 6.0f, kp.y + 9.0f), 4.0f,
                                inMatch ? IM_COL32(25, 216, 117, 255) : IM_COL32(0, 229, 255, 255));
                            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 14.0f);
                            ImGui::TextUnformatted(OBFUSCATE("BGMI 4.7"));
                            ImGui::TextColored(ImVec4(0.424f, 0.478f, 0.576f, 1.0f),
                                inMatch ? OBFUSCATE("ARM64 | In Match") : OBFUSCATE("ARM64 | Connected"));

                            ImGui::Spacing();
                            ImVec4 linkBtn = ImVec4(0.098f, 0.133f, 0.192f, 1.0f);
                            ImGui::PushStyleColor(ImGuiCol_Button, ColorActive ? active : linkBtn);
                            if (ImGui::Button(OBFUSCATE("Telegram"), ImVec2(72, 26)) && ColorActive)
                                OpenURL((OBFUSCATE("https://t.me/VoidCommunty")));
                            ImGui::SameLine(0.0f, 4.0f);
                            ImGui::PushStyleColor(ImGuiCol_Button, ColorActive ? active : linkBtn);
                            if (ImGui::Button(OBFUSCATE("Admin"), ImVec2(60, 26)) && ColorActive)
                                OpenURL((OBFUSCATE("https://t.me/ByHAXBEY")));
                            ImGui::PopStyleColor(2);
                        }
                        ImGui::EndChild();
                        ImGui::PopStyleColor();
                        ImGui::PopStyleVar();
                    }
                    ImGui::EndChild();
                    ImGui::PopStyleColor();
                    ImGui::PopStyleVar();

                    ImGui::SetCursorPos({180, 12});

                    ImGui::PushStyleColor(ImGuiCol_ChildBg, slateCardBg);
                    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);

                    if (tab == 0)
                    {
                        ImGui::BeginChild(OBFUSCATE("###MainButtons"), ImVec2(668, 46), true);
                        {
                            ImGui::SetCursorPos({14, 7});
                            ImGui::PushStyleColor(ImGuiCol_Button, Maintab == 0 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE("News & Status"), ImVec2(170, 32)))
                                Maintab = 0;
                            ImGui::SameLine();
                            ImGui::PushStyleColor(ImGuiCol_Button, Maintab == 1 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE("Build Info"), ImVec2(170, 32)))
                                Maintab = 1;
                        }
                        ImGui::EndChild();
                        ImGui::PopStyleColor(2);

                        ImGui::SetCursorPos({180, 66});

                        ImGui::BeginChild(OBFUSCATE("###Main"), ImVec2(668, 542), true);
                        {
                            if (Maintab == 0)
                            {
                                ImGui::TextColored(ImVec4(0.000f, 0.898f, 1.000f, 1.0f), OBFUSCATE("Change Logs"));
                                ImGui::Separator();
                                ImGui::TextUnformatted(OBFUSCATE("  - Support BGMI 4.7.0 (64-bit ARM64)"));
                                ImGui::TextUnformatted(OBFUSCATE("  - Slate-Glass 2027 UI & Safe/Risk Badges"));
                                ImGui::TextUnformatted(OBFUSCATE("  - Verified BanFix & Live Debug Tab"));
                                ImGui::TextUnformatted(OBFUSCATE("  - Fixed Memory Features (Fast Run, Fly/Fast Car, iPad View, Crosshair)"));
                                ImGui::TextUnformatted(OBFUSCATE("  - Fixed SafeZone & Nearest AR ESP"));
                                ImGui::Spacing();
                                ImGui::Separator();
                                ImGui::TextColored(ImVec4(1.000f, 0.780f, 0.220f, 1.0f), OBFUSCATE("Note: Avoid high-risk features on main accounts. Check Debug tab for hook status."));
                            }

                            if (Maintab == 1)
                            {
                                ImGui::TextColored(ImVec4(0.000f, 0.898f, 1.000f, 1.0f), OBFUSCATE("Target & Build"));
                                ImGui::Separator();
                                ImGui::Text(OBFUSCATE("  - Game Version:   BGMI v4.7.0"));
                                ImGui::Text(OBFUSCATE("  - Architecture:   Android ARM64-v8a"));
                                ImGui::Text(OBFUSCATE("  - Menu Theme:     Slate-Glass v2.0 (Crimson / Cyan)"));
                            }

                            ImGui::EndChild();
                        }
                    }

if (tab == 1)
{
    ImGui::BeginChild(OBFUSCATE("###EspButtons"), ImVec2(668, 46), true);
    {
        ImGui::SetCursorPos({14, 7});
        ImGui::PushStyleColor(ImGuiCol_Button, ESPtab == 0 ? active : inactive);
        if (ImGui::Button(OBFUSCATE("ESP"), ImVec2(150, 32)))
            ESPtab = 0;
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button, ESPtab == 1 ? active : inactive);
        if (ImGui::Button(OBFUSCATE("Items"), ImVec2(150, 32)))
            ESPtab = 1;
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button, ESPtab == 2 ? active : inactive);
        if (ImGui::Button(OBFUSCATE("Vehicles"), ImVec2(150, 32)))
            ESPtab = 2;
    }
    ImGui::EndChild();
    ImGui::PopStyleColor(3);

    ImGui::SetCursorPos({180, 66});

    ImGui::BeginChild(OBFUSCATE("###AllEsp"), ImVec2(668, 542), true);
    {
        GhopApplyTouchScroll();
        if (ESPtab == 0)
        {
            ImGui::BeginChild(OBFUSCATE("###Esp"), ImVec2(226, 518), true);
            {
                GhopApplyTouchScroll();
                GhopToggle(OBFUSCATE("Hide ESP (Stream Mode)"), &HideESP);
                ImGui::Separator();
                GhopToggle(OBFUSCATE("Enemy Line"), &PlayerLine);
                GhopToggle(OBFUSCATE("Enemy Name"), &PlayerName);
                GhopToggle(OBFUSCATE("Show Armor / Helmet"), &PlayerArmor);
                GhopToggle(OBFUSCATE("Enemy Skeleton"), &PlayerSkeleton);
                GhopToggle(OBFUSCATE("Enemy Health"), &PlayerHealth);
                GhopToggle(OBFUSCATE("Enemy Distance"), &PlayerDistance);
                GhopToggle(OBFUSCATE("Enemy Weapon"), &EnemyWeapon);
                GhopToggle(OBFUSCATE("Enemy Weapon Icon"), &EnemyWeaponIcon);
                GhopToggle(OBFUSCATE("Enemy Team"), &PlayerTeamID); 
                GhopToggle(OBFUSCATE("Enemy ID"), &PlayerID); 
                GhopToggle(OBFUSCATE("Enemy Box"), &PlayerBox);
                GhopToggle(OBFUSCATE("Enemy Aiming"), &EnemyAiming);
                GhopToggle(OBFUSCATE("Enemy Warning"), &EnemyisAimingAtYou);
                GhopToggle(OBFUSCATE("Enemy Alert 360"), &Alert360);
                GhopToggle(OBFUSCATE("Bullet Position"), &BulletPosition);
                GhopToggle(OBFUSCATE("Bullet Trajectory (ADS)"), &BulletTrajectory);
                GhopToggle(OBFUSCATE("Show Items"), &ItemsESP);
                GhopToggle(OBFUSCATE("Show Deadbox"), &CrateBoxESP);
                GhopToggle(OBFUSCATE("Deadbox Loot Items"), &CrateItemsESP);
                GhopToggle(OBFUSCATE("Show Grenade Warning"), &GrenadeWarningESP);
                GhopToggle(OBFUSCATE("Show Vehicle"), &VehicleESP);
                GhopToggle(OBFUSCATE("Show Redzone"), &RedzoneESP);
                GhopToggle(OBFUSCATE("Show Safe Zone"), &SafezoneESP);
                GhopToggle(OBFUSCATE("Dynamic Island Counter"), &TotalEnemy);
                GhopToggle(OBFUSCATE("Spectator Warning"), &PlayerSpectator);
            }
            ImGui::EndChild();

            ImGui::SameLine();
            
           ImGui::BeginChild(OBFUSCATE("###Espsettings"), ImVec2(410, 518), true);
{
    GhopApplyTouchScroll();
    if (ImGui::BeginTabBar(OBFUSCATE("###ESP_Tabs")))
    {
        // Player Tab - Main tab
        if (ImGui::BeginTabItem(OBFUSCATE("Player")))
        {
            // Player sub-tabs
            if (ImGui::BeginTabBar(OBFUSCATE("###Player_Tabs")))
            {
            
                  // Player Tab - Main tab
        if (ImGui::BeginTabItem(OBFUSCATE("Show")))
        {
                    // Player sub-tabs
            if (ImGui::BeginTabBar(OBFUSCATE("###ShowTabs")))
            {


                // Name Settings
                if (PlayerName && ImGui::BeginTabItem(OBFUSCATE("Name")))
                {
                    ImGui::Text(OBFUSCATE("Player name color "));
                    ImGui::SameLine();
                    ImGui::ColorEdit4(OBFUSCATE("Player color"), (float*)&Settings::ESP::Color::PlayerName, ImGuiColorEditFlags_NoLabel);

                    ImGui::Text(OBFUSCATE("Player name size "));
                    ImGui::SameLine();
                    ImGui::SliderFloat(OBFUSCATE("###playernamesize"), &Settings::ESP::Size::PlayerName, 10, 20);

                    ImGui::Text(OBFUSCATE("Bot name color "));
                    ImGui::SameLine();
                    ImGui::ColorEdit4(OBFUSCATE("Bot color"), (float*)&Settings::ESP::Color::BotName, ImGuiColorEditFlags_NoLabel);

                    ImGui::Text(OBFUSCATE("Bot name size "));
                    ImGui::SameLine();
                    ImGui::SliderFloat(OBFUSCATE("###botnamesize"), &Settings::ESP::Size::BotName, 10, 20);

                    ImGui::EndTabItem();
                }

                // Skeleton Settings
                if (PlayerSkeleton && ImGui::BeginTabItem(OBFUSCATE("Skeleton")))
                {
           //         ImGui::Checkbox(OBFUSCATE("Show Chicken Skeleyon"), &ChickenSkeleton); 

                    ImGui::Text(OBFUSCATE("Skeleton size "));
                    ImGui::SameLine();
                    ImGui::SliderFloat(OBFUSCATE("###Bonesize"), &Settings::ESP::Size::Skeleton, 0.100f, 4.00f);
                    ImGui::EndTabItem();
                }

                // Distance Settings
                if (PlayerDistance && ImGui::BeginTabItem(OBFUSCATE("Distance")))
                {
                    ImGui::Text(OBFUSCATE("Distance color "));
                    ImGui::SameLine();
                    ImGui::ColorEdit4(OBFUSCATE("###Playersjsjdjj color"), (float*)&Settings::ESP::Color::Distance, ImGuiColorEditFlags_NoLabel);
                    ImGui::Text(OBFUSCATE("Distance size "));
                    ImGui::SameLine();
                    ImGui::SliderFloat(OBFUSCATE("###playerdisancwsize"), &Settings::ESP::Size::Distance, 10, 20);

                    ImGui::EndTabItem();
                }
                
                            if (PlayerHealth && ImGui::BeginTabItem(OBFUSCATE("Health")))
                {
                ImGui::Text(OBFUSCATE("Health style "));
                    ImGui::SameLine();
                const char *healthstyle[] = {oxorany("Left Bar"),  oxorany("Head Bar"), oxorany("Text")};
                ImGui::Combo(OBFUSCATE("###HealthStylw"), &HealthStyle, healthstyle, IM_ARRAYSIZE(healthstyle));
                            
                if (HealthStyle == 2)
                {
                    ImGui::Text(OBFUSCATE("Health color "));
                    ImGui::SameLine();
                    ImGui::ColorEdit4(OBFUSCATE("###Playersjsjdjjsjjscolor"), (float*)&Settings::ESP::Color::TextHealth, ImGuiColorEditFlags_NoLabel);
                    ImGui::Text(OBFUSCATE("Health size "));
                    ImGui::SameLine();
                    ImGui::SliderFloat(OBFUSCATE("###playerhpsize"), &Settings::ESP::Size::TextHealth, 10, 20);
                    }
                  

                    ImGui::EndTabItem();
                }

                // Weapon Settings
                if ((EnemyWeapon || EnemyWeaponIcon) && ImGui::BeginTabItem(OBFUSCATE("Weapon")))
                {
                    ImGui::Text(OBFUSCATE("Weapon color "));
                    ImGui::SameLine();
                    ImGui::ColorEdit4(OBFUSCATE("##ahbsndndnnd"), (float*)&Settings::ESP::Color::EnemyWeapon, ImGuiColorEditFlags_NoLabel);

                    ImGui::Text(OBFUSCATE("Weapon size "));
                    ImGui::SameLine();
                    ImGui::SliderFloat(OBFUSCATE("###Weapon size"), &Settings::ESP::Size::EnemyWeapon, 10, 20);

                    ImGui::EndTabItem();
                }
                
                
                  if (PlayerTeamID && ImGui::BeginTabItem(OBFUSCATE("Team")))
                {
                    ImGui::Text(OBFUSCATE("Team ID color "));
                    ImGui::SameLine();
                    ImGui::ColorEdit4(OBFUSCATE("##TeamIDColor"), (float*)&Settings::ESP::Color::TeamID, ImGuiColorEditFlags_NoLabel);

                    ImGui::Text(OBFUSCATE("Team ID size "));
                    ImGui::SameLine();
                    ImGui::SliderFloat(OBFUSCATE("###TeamID size"), &Settings::ESP::Size::TeamID, 10, 20);

                    ImGui::EndTabItem();
                }
                
                
                    if (PlayerID && ImGui::BeginTabItem(OBFUSCATE("ID")))
                {
                    ImGui::Text(OBFUSCATE("Player ID color "));
                    ImGui::SameLine();
                    ImGui::ColorEdit4(OBFUSCATE("##PlayerIDColor"), (float*)&Settings::ESP::Color::PlayerID, ImGuiColorEditFlags_NoLabel);

                    ImGui::Text(OBFUSCATE("Player ID size "));
                    ImGui::SameLine();
                    ImGui::SliderFloat(OBFUSCATE("###PlayerID size"), &Settings::ESP::Size::PlayerID, 10, 20);

                    ImGui::EndTabItem();
                }

                // Aiming Settings
                if (EnemyAiming && ImGui::BeginTabItem(OBFUSCATE("Aiming")))
                {
                    ImGui::Text(OBFUSCATE("Aiming color "));
                    ImGui::SameLine();
                    ImGui::ColorEdit4(OBFUSCATE("##ahbsnndndjdnd€nnd"), (float*)&Settings::ESP::Color::Aiming, ImGuiColorEditFlags_NoLabel);

                    ImGui::Text(OBFUSCATE("Aiming size "));
                    ImGui::SameLine();
                    ImGui::SliderFloat(OBFUSCATE("###Aiming size"), &Settings::ESP::Size::Aiming, 10, 20);

                    ImGui::EndTabItem();
                }

                ImGui::EndTabBar(); // End of Player_Tabs
            }
            ImGui::EndTabItem(); // End of Player tab
        }
        
                // Player Tab - Main tab
        if (ImGui::BeginTabItem(OBFUSCATE("Draw")))
        {        
                    // Player sub-tabs
            if (ImGui::BeginTabBar(OBFUSCATE("###Show_Tabs")))
            {
                        // Line Settings
                if (PlayerLine && ImGui::BeginTabItem(OBFUSCATE("Line")))
                {
                    ImGui::Text(OBFUSCATE("Line size "));
                    ImGui::SameLine();
                    ImGui::SliderFloat(OBFUSCATE("###Linesize"), &Settings::ESP::Size::Line, 0.100f, 4.00f);
                    ImGui::EndTabItem();
                }
                
                                // Box Settings
                if (PlayerBox && ImGui::BeginTabItem(OBFUSCATE("Box")))
                {
                    ImGui::Checkbox(OBFUSCATE("Box Visibilty"), &BoxVisibilty);
                    if (!BoxVisibilty)
                    {
                        ImGui::Text(OBFUSCATE("Player box color "));
                        ImGui::SameLine();
                        ImGui::ColorEdit4(OBFUSCATE("###Player box color"), (float*)&Settings::ESP::Color::NoVisBox, ImGuiColorEditFlags_NoLabel);
                    }
                    ImGui::Text(OBFUSCATE("Box size "));
                    ImGui::SameLine();
                    ImGui::SliderFloat(OBFUSCATE("###boxdize"), &Settings::ESP::Size::Box, 0.100f, 4.00f);
                    ImGui::EndTabItem();
                }


                    ImGui::EndTabBar(); // End of Player_Tabs
            }
            ImGui::EndTabItem(); // End of Player tab
        }
                    ImGui::EndTabBar(); // End of Player_Tabs
            }
            ImGui::EndTabItem(); // End of Player tab
        }

        // Colors Tab
        if ((PlayerLine || PlayerBox || PlayerSkeleton) && ImGui::BeginTabItem(OBFUSCATE("Colors")))
        {
            if (AutoSilentGodView)
            {
                ImGui::Text(OBFUSCATE("Silent color "));
                ImGui::SameLine();
                ImGui::ColorEdit4(OBFUSCATE(" ##color1xjfgsxs"), (float*)&Settings::ESP::Color::SilentView, ImGuiColorEditFlags_NoLabel);
            }

            ImGui::Text(OBFUSCATE("Visible color "));
            ImGui::SameLine();
            ImGui::ColorEdit4(OBFUSCATE(" ##color1xjfgkkrjjsxs"), (float*)&Settings::ESP::Color::NoVisible, ImGuiColorEditFlags_NoLabel);

            ImGui::Text(OBFUSCATE("No vis color "));
            ImGui::SameLine();
            ImGui::ColorEdit4(OBFUSCATE(" ##color1xjfgjdjsxs"), (float*)&Settings::ESP::Color::Visible, ImGuiColorEditFlags_NoLabel);

            ImGui::Text(OBFUSCATE("Invincible color "));
            ImGui::SameLine();
            ImGui::ColorEdit4(OBFUSCATE(" ##color1xjfgjdjhjjgsxs"), (float*)&Settings::ESP::Color::Invincible, ImGuiColorEditFlags_NoLabel);

            ImGui::Text(OBFUSCATE("Visible bot color "));
            ImGui::SameLine();
            ImGui::ColorEdit4(OBFUSCATE(" ##colojxkdxnr1xjfgjdjsxs"), (float*)&Settings::ESP::Color::VisibleBot, ImGuiColorEditFlags_NoLabel);

            ImGui::Text(OBFUSCATE("No vis bot color "));
            ImGui::SameLine();
            ImGui::ColorEdit4(OBFUSCATE(" ##color1xjfgjsksdnjdjhjjgsxs"), (float*)&Settings::ESP::Color::Bot, ImGuiColorEditFlags_NoLabel);
            ImGui::EndTabItem();
        }

        // Dynamic Island Tab
        if (ImGui::BeginTabItem(OBFUSCATE("Dynamic Island")))
        {
            ImGui::TextColored(ImVec4(0.000f, 0.898f, 1.000f, 1.0f), OBFUSCATE("Animated Dynamic Island HUD"));
            ImGui::TextDisabled(OBFUSCATE("Always-on Menu Trigger + In-Match Threat Counter"));
            ImGui::Separator();
            ImGui::Text(OBFUSCATE("Glow Accent Color "));
            ImGui::SameLine();
            ImGui::ColorEdit4(OBFUSCATE("##IslandAccentCol"), (float*)&Settings::ESP::Color::Count, ImGuiColorEditFlags_NoLabel);
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar(); // End of ESP_Tabs
    }
 }
ImGui::EndChild();
}

                            if (ESPtab == 1)
                            {
                           
                                        if (ImGui::BeginTabBar(OBFUSCATE("###ghopghop")))
                                        {
                                            if (ImGui::BeginTabItem(OBFUSCATE("Weapon")))
                                            {
                                                    AddItem(OBFUSCATE("M416"), &Settings::ESP::Item::M416, &Settings::ESP::ItemSize::M416, (float *)&Settings::ESP::ItemColor::M416);
                                                    AddItem(OBFUSCATE("AKM"), &Settings::ESP::Item::AKM, &Settings::ESP::ItemSize::AKM, (float *)&Settings::ESP::ItemColor::AKM);
                                                    AddItem(OBFUSCATE("SCAR-L"), &Settings::ESP::Item::Scarl, &Settings::ESP::ItemSize::Scarl, (float *)&Settings::ESP::ItemColor::Scarl);
                                                    AddItem(OBFUSCATE("M16A4"), &Settings::ESP::Item::M16A4, &Settings::ESP::ItemSize::M16A4, (float *)&Settings::ESP::ItemColor::M16A4);
                                                    AddItem(OBFUSCATE("M762"), &Settings::ESP::Item::M762, &Settings::ESP::ItemSize::M762, (float *)&Settings::ESP::ItemColor::M762);
                                                    AddItem(OBFUSCATE("DP28"), &Settings::ESP::Item::DP28, &Settings::ESP::ItemSize::DP28, (float *)&Settings::ESP::ItemColor::DP28);
                                                    AddItem(OBFUSCATE("AWM"), &Settings::ESP::Item::AWM, &Settings::ESP::ItemSize::AWM, (float *)&Settings::ESP::ItemColor::AWM);
                                                    AddItem(OBFUSCATE("M24"), &Settings::ESP::Item::M24, &Settings::ESP::ItemSize::M24, (float *)&Settings::ESP::ItemColor::M24);
                                                    AddItem(OBFUSCATE("Kar98k"), &Settings::ESP::Item::Kar98k, &Settings::ESP::ItemSize::Kar98k, (float *)&Settings::ESP::ItemColor::Kar98k);
                                                    AddItem(OBFUSCATE("G36C"), &Settings::ESP::Item::G36C, &Settings::ESP::ItemSize::G36C, (float *)&Settings::ESP::ItemColor::G36C);
                                                    AddItem(OBFUSCATE("QBZ"), &Settings::ESP::Item::QBZ, &Settings::ESP::ItemSize::QBZ, (float *)&Settings::ESP::ItemColor::QBZ);
                                                    AddItem(OBFUSCATE("QBU"), &Settings::ESP::Item::QBU, &Settings::ESP::ItemSize::QBU, (float *)&Settings::ESP::ItemColor::QBU);
                                                    AddItem(OBFUSCATE("SLR"), &Settings::ESP::Item::SLR, &Settings::ESP::ItemSize::SLR, (float *)&Settings::ESP::ItemColor::SLR);
                                                    AddItem(OBFUSCATE("SKS"), &Settings::ESP::Item::SKS, &Settings::ESP::ItemSize::SKS, (float *)&Settings::ESP::ItemColor::SKS);
                                                    AddItem(OBFUSCATE("Mini14"), &Settings::ESP::Item::Mini14, &Settings::ESP::ItemSize::Mini14, (float *)&Settings::ESP::ItemColor::Mini14);
                                                    AddItem(OBFUSCATE("PP19"), &Settings::ESP::Item::PP19Bizon, &Settings::ESP::ItemSize::PP19Bizon, (float *)&Settings::ESP::ItemColor::PP19Bizon);
                                                    AddItem(OBFUSCATE("Tommy Gun"), &Settings::ESP::Item::ThompsonSMG, &Settings::ESP::ItemSize::ThompsonSMG, (float *)&Settings::ESP::ItemColor::ThompsonSMG);
                                                    AddItem(OBFUSCATE("MP5K"), &Settings::ESP::Item::MP5K, &Settings::ESP::ItemSize::MP5K, (float *)&Settings::ESP::ItemColor::MP5K);
                                                    AddItem(OBFUSCATE("UMP45"), &Settings::ESP::Item::UMP45, &Settings::ESP::ItemSize::UMP45, (float *)&Settings::ESP::ItemColor::UMP45);
                                                    AddItem(OBFUSCATE("Uzi"), &Settings::ESP::Item::Uzi, &Settings::ESP::ItemSize::Uzi, (float *)&Settings::ESP::ItemColor::Uzi);
                                                    AddItem(OBFUSCATE("Mutant"), &Settings::ESP::Item::Mk47Mutant, &Settings::ESP::ItemSize::Mk47Mutant, (float *)&Settings::ESP::ItemColor::Mk47Mutant);
                                                ImGui::EndTabItem();
                                            }
                                            if (ImGui::BeginTabItem(OBFUSCATE("Grenade")))
                                            {

                                                AddItem(OBFUSCATE("Frag"), &Settings::ESP::Item::Grenade, &Settings::ESP::ItemSize::Grenade, (float *)&Settings::ESP::ItemColor::Grenade);
                                                AddItem(OBFUSCATE("Smoke"), &Settings::ESP::Item::Smoke, &Settings::ESP::ItemSize::Smoke, (float *)&Settings::ESP::ItemColor::Smoke);
                                                AddItem(OBFUSCATE("Molotov"), &Settings::ESP::Item::Molotov, &Settings::ESP::ItemSize::Molotov, (float *)&Settings::ESP::ItemColor::Molotov);

                                                ImGui::EndTabItem();
                                            }
                                            if (ImGui::BeginTabItem(OBFUSCATE("Health")))
                                            {
                                                AddItem(OBFUSCATE("Med Kit"), &Settings::ESP::Item::Medkit, &Settings::ESP::ItemSize::Medkit, (float *)&Settings::ESP::ItemColor::Medkit);
                                                AddItem(OBFUSCATE("First Aid Kit"), &Settings::ESP::Item::FirstAidKid, &Settings::ESP::ItemSize::FirstAidKid, (float *)&Settings::ESP::ItemColor::FirstAidKid);
                                                AddItem(OBFUSCATE("Painkiller"), &Settings::ESP::Item::PainKiller, &Settings::ESP::ItemSize::PainKiller, (float *)&Settings::ESP::ItemColor::PainKiller);
                                                AddItem(OBFUSCATE("Energy Drink"), &Settings::ESP::Item::EnergyDrink, &Settings::ESP::ItemSize::EnergyDrink, (float *)&Settings::ESP::ItemColor::EnergyDrink);
                                                AddItem(OBFUSCATE("Adrenaline Syringe"), &Settings::ESP::Item::Adrenaline, &Settings::ESP::ItemSize::Adrenaline, (float *)&Settings::ESP::ItemColor::Adrenaline);

                                                ImGui::EndTabItem();
                                            }
                                            if (ImGui::BeginTabItem(OBFUSCATE("Bagpack")))
                                            {

                                                AddItem(OBFUSCATE("Bagback lv.1"), &Settings::ESP::Item::BackPack1, &Settings::ESP::ItemSize::BackPack1, (float *)&Settings::ESP::ItemColor::BackPack1);
                                                AddItem(OBFUSCATE("Bagback lv.2"), &Settings::ESP::Item::BackPack2, &Settings::ESP::ItemSize::BackPack2, (float *)&Settings::ESP::ItemColor::BackPack2);
                                                AddItem(OBFUSCATE("Bagback lv.3"), &Settings::ESP::Item::BackPack3, &Settings::ESP::ItemSize::BackPack3, (float *)&Settings::ESP::ItemColor::BackPack3);

                                                ImGui::EndTabItem();
                                            }
                                            if (ImGui::BeginTabItem(OBFUSCATE("Helmet")))
                                            {

                                                AddItem(OBFUSCATE("Helmet 1"), &Settings::ESP::Item::Helmet1, &Settings::ESP::ItemSize::Helmet1, (float *)&Settings::ESP::ItemColor::Helmet1);
                                                AddItem(OBFUSCATE("Helmet 2"), &Settings::ESP::Item::Helmet2, &Settings::ESP::ItemSize::Helmet2, (float *)&Settings::ESP::ItemColor::Helmet2);
                                                AddItem(OBFUSCATE("Helmet 3"), &Settings::ESP::Item::Helmet3, &Settings::ESP::ItemSize::Helmet3, (float *)&Settings::ESP::ItemColor::Helmet3);

                                                ImGui::EndTabItem();
                                            }
                                            if (ImGui::BeginTabItem(OBFUSCATE("Armor")))
                                            {

                                                AddItem(OBFUSCATE("Armor 1"), &Settings::ESP::Item::Armor1, &Settings::ESP::ItemSize::Armor1, (float *)&Settings::ESP::ItemColor::Armor1);
                                                AddItem(OBFUSCATE("Armor 2"), &Settings::ESP::Item::Armor2, &Settings::ESP::ItemSize::Armor2, (float *)&Settings::ESP::ItemColor::Armor2);
                                                AddItem(OBFUSCATE("Armor 3"), &Settings::ESP::Item::Armor3, &Settings::ESP::ItemSize::Armor3, (float *)&Settings::ESP::ItemColor::Armor3);

                                                ImGui::EndTabItem();
                                            }
                                            if (ImGui::BeginTabItem(OBFUSCATE("Ammo")))
                                            {

                                                AddItem(OBFUSCATE("7.62mm"), &Settings::ESP::Item::Ammo772, &Settings::ESP::ItemSize::Ammo772, (float *)&Settings::ESP::ItemColor::Ammo772);
                                                AddItem(OBFUSCATE("5.56m"), &Settings::ESP::Item::Ammo556, &Settings::ESP::ItemSize::Ammo556, (float *)&Settings::ESP::ItemColor::Ammo556);
                                                AddItem(OBFUSCATE("9mm"), &Settings::ESP::Item::Ammo9mm, &Settings::ESP::ItemSize::Ammo9mm, (float *)&Settings::ESP::ItemColor::Ammo9mm);
                                                AddItem(OBFUSCATE("45ACP"), &Settings::ESP::Item::Ammo45acp, &Settings::ESP::ItemSize::Ammo45acp, (float *)&Settings::ESP::ItemColor::Ammo45acp);
                                                AddItem(OBFUSCATE("AWM Ammo"), &Settings::ESP::Item::AmmoAWM, &Settings::ESP::ItemSize::AmmoAWM, (float *)&Settings::ESP::ItemColor::AmmoAWM);

                                                ImGui::EndTabItem();
                                            }
                                            if (ImGui::BeginTabItem(OBFUSCATE("Attachments")))
                                            {

                                                AddItem(OBFUSCATE("8X"), &Settings::ESP::Item::Scope8x, &Settings::ESP::ItemSize::Scope8x, (float *)&Settings::ESP::ItemColor::Scope8x);
                                                AddItem(OBFUSCATE("6X"), &Settings::ESP::Item::Scope6x, &Settings::ESP::ItemSize::Scope6x, (float *)&Settings::ESP::ItemColor::Scope6x);
                                                AddItem(OBFUSCATE("4X"), &Settings::ESP::Item::Scope4x, &Settings::ESP::ItemSize::Scope4x, (float *)&Settings::ESP::ItemColor::Scope4x);
                                                AddItem(OBFUSCATE("3X"), &Settings::ESP::Item::Scope3x, &Settings::ESP::ItemSize::Scope3x, (float *)&Settings::ESP::ItemColor::Scope3x);
                                                AddItem(OBFUSCATE("2X"), &Settings::ESP::Item::Scope2x, &Settings::ESP::ItemSize::Scope2x, (float *)&Settings::ESP::ItemColor::Scope2x);
                                                AddItem(OBFUSCATE("Holo"), &Settings::ESP::Item::Holo, &Settings::ESP::ItemSize::Holo, (float *)&Settings::ESP::ItemColor::Holo);
                                                AddItem(OBFUSCATE("Red dot"), &Settings::ESP::Item::RedDot, &Settings::ESP::ItemSize::RedDot, (float *)&Settings::ESP::ItemColor::RedDot);
                                                AddItem(OBFUSCATE("Canted Sight"), &Settings::ESP::Item::CantedSight, &Settings::ESP::ItemSize::CantedSight, (float *)&Settings::ESP::ItemColor::CantedSight);
                                                AddItem(OBFUSCATE("Compensator (AR)"), &Settings::ESP::Item::CompensatorAR, &Settings::ESP::ItemSize::CompensatorAR, (float *)&Settings::ESP::ItemColor::CompensatorAR);
                                                AddItem(OBFUSCATE("Suppressor (AR)"), &Settings::ESP::Item::SuppressorAR, &Settings::ESP::ItemSize::SuppressorAR, (float *)&Settings::ESP::ItemColor::SuppressorAR);
                                                AddItem(OBFUSCATE("Compensator (Sniper)"), &Settings::ESP::Item::CompensatorSnipers, &Settings::ESP::ItemSize::CompensatorSnipers, (float *)&Settings::ESP::ItemColor::CompensatorSnipers);
                                                AddItem(OBFUSCATE("Flash hider (Snipers)"), &Settings::ESP::Item::FlashHiderSnipers, &Settings::ESP::ItemSize::FlashHiderSnipers, (float *)&Settings::ESP::ItemColor::FlashHiderSnipers);
                                                AddItem(OBFUSCATE("Suppressor (Snipers)"), &Settings::ESP::Item::SuppressorSnipers, &Settings::ESP::ItemSize::SuppressorSnipers, (float *)&Settings::ESP::ItemColor::SuppressorSnipers);
                                                AddItem(OBFUSCATE("Vertical foregrip"), &Settings::ESP::Item::VerticalForegrip, &Settings::ESP::ItemSize::VerticalForegrip, (float *)&Settings::ESP::ItemColor::VerticalForegrip);
                                                AddItem(OBFUSCATE("Light grip"), &Settings::ESP::Item::LightGrip, &Settings::ESP::ItemSize::LightGrip, (float *)&Settings::ESP::ItemColor::LightGrip);
                                                AddItem(OBFUSCATE("Half grip"), &Settings::ESP::Item::HalfGrip, &Settings::ESP::ItemSize::HalfGrip, (float *)&Settings::ESP::ItemColor::HalfGrip);
                                                AddItem(OBFUSCATE("Thumb grip"), &Settings::ESP::Item::ThumbGrip, &Settings::ESP::ItemSize::ThumbGrip, (float *)&Settings::ESP::ItemColor::ThumbGrip);
                                                AddItem(OBFUSCATE("Extended Quickdraw Mag (Snipers)"), &Settings::ESP::Item::ExtendedQuickDrawMagSnipers, &Settings::ESP::ItemSize::ExtendedQuickDrawMagSnipers, (float *)&Settings::ESP::ItemColor::ExtendedQuickDrawMagSnipers);
                                                AddItem(OBFUSCATE("Tack stock for M416, Vector"), &Settings::ESP::Item::TackStockM416Vector, &Settings::ESP::ItemSize::TackStockM416Vector, (float *)&Settings::ESP::ItemColor::TackStockM416Vector);
                                                AddItem(OBFUSCATE("Bullet loops (Kar98, Win94)"), &Settings::ESP::Item::BulletLoops, &Settings::ESP::ItemSize::BulletLoops, (float *)&Settings::ESP::ItemColor::BulletLoops);
                                                AddItem(OBFUSCATE("Cheek pad (Snipers)"), &Settings::ESP::Item::CheekPadSnipers, &Settings::ESP::ItemSize::CheekPadSnipers, (float *)&Settings::ESP::ItemColor::CheekPadSnipers);
                                                AddItem(OBFUSCATE("Extended Quickdraw Mag (AR)"), &Settings::ESP::Item::ExtendedQuickDrawMagAR, &Settings::ESP::ItemSize::ExtendedQuickDrawMagAR, (float *)&Settings::ESP::ItemColor::ExtendedQuickDrawMagAR);
                                                AddItem(OBFUSCATE("Extended Quickdraw Mag (SMG, Pistols)"), &Settings::ESP::Item::ExtendedQuickDrawMagSMGPistol, &Settings::ESP::ItemSize::ExtendedQuickDrawMagSMGPistol, (float *)&Settings::ESP::ItemColor::ExtendedQuickDrawMagSMGPistol);
                                                AddItem(OBFUSCATE("Quickdraw Mag (SMG, Pistols)"), &Settings::ESP::Item::QuickDrawMagSMGPistol, &Settings::ESP::ItemSize::QuickDrawMagSMGPistol, (float *)&Settings::ESP::ItemColor::QuickDrawMagSMGPistol);
                                                AddItem(OBFUSCATE("Extended Mag (SMG, Pistols)"), &Settings::ESP::Item::ExtendedMagSMGPistol, &Settings::ESP::ItemSize::ExtendedMagSMGPistol, (float *)&Settings::ESP::ItemColor::ExtendedMagSMGPistol);
                                                AddItem(OBFUSCATE("Suppressor (SMG, Pistols)"), &Settings::ESP::Item::SuppressorSMGPistol, &Settings::ESP::ItemSize::SuppressorSMGPistol, (float *)&Settings::ESP::ItemColor::SuppressorSMGPistol);
                                                AddItem(OBFUSCATE("Compensator (SMG)"), &Settings::ESP::Item::CompensatorSMG, &Settings::ESP::ItemSize::CompensatorSMG, (float *)&Settings::ESP::ItemColor::CompensatorSMG);
                                                AddItem(OBFUSCATE("Flash Hider (SMG)"), &Settings::ESP::Item::FlashHiderSMG, &Settings::ESP::ItemSize::FlashHiderSMG, (float *)&Settings::ESP::ItemColor::FlashHiderSMG);

                                                ImGui::EndTabItem();
                                            }


                                            if (ImGui::BeginTabItem(OBFUSCATE("Others")))
                                            {

                                                AddItem(OBFUSCATE("Pan"), &Settings::ESP::Item::Pan, &Settings::ESP::ItemSize::Pan, (float *)&Settings::ESP::ItemColor::Pan);
                                                AddItem(OBFUSCATE("Flare gun"), &Settings::ESP::Item::FlareGun, &Settings::ESP::ItemSize::FlareGun, (float *)&Settings::ESP::ItemColor::FlareGun);
                                                AddItem(OBFUSCATE("Flare ammo"), &Settings::ESP::Item::FlareAmmo, &Settings::ESP::ItemSize::FlareAmmo, (float *)&Settings::ESP::ItemColor::FlareAmmo);
                                                AddItem(OBFUSCATE("Crate box"), &Settings::ESP::Item::CrateBox, &Settings::ESP::ItemSize::CrateBox, (float *)&Settings::ESP::ItemColor::CrateBox);
                                                AddItem(OBFUSCATE("Treasure Chest"), &Settings::ESP::Item::Treasure, &Settings::ESP::ItemSize::CrateBox, (float *)&Settings::ESP::ItemColor::CrateBox);
                                                AddItem(OBFUSCATE("Air drop"), &Settings::ESP::Item::Airdrop, &Settings::ESP::ItemSize::Airdrop, (float *)&Settings::ESP::ItemColor::Airdrop);
                                                AddItem(OBFUSCATE("Gas can"), &Settings::ESP::Item::Gascan, &Settings::ESP::ItemSize::Gascan, (float *)&Settings::ESP::ItemColor::Gascan);

                                                ImGui::EndTabItem();
                                            }
                                        }
                                        ImGui::EndTabBar();
                                    ImGui::EndTabItem();
                                }
                        
                                           
                            if (ESPtab == 2)
                            {
                               ImGui::PushItemWidth(420);
                                ImGui::Text(OBFUSCATE("Text color: "));
                                ImGui::SameLine();
                                ImGui::ColorEdit4(OBFUSCATE("###vehiclecsfsdfsd"), (float *)&Settings::ESP::Color::Vehicle, ImGuiColorEditFlags_NoLabel);
                                ImGui::Text(OBFUSCATE("Text size:   "));
                                ImGui::SameLine();
                                ImGui::SliderFloat(OBFUSCATE("###vehicle size"), &Settings::ESP::Size::Vehicle, 10, 25);
                            }

                        }
                        ImGui::EndChild();
                }


                    if (tab == 2)
                    {
                        ImGui::BeginChild(OBFUSCATE("###AimButtons"), ImVec2(668, 46), true);
                        {
                            ImGui::SetCursorPos({14, 7});
                            ImGui::PushStyleColor(ImGuiCol_Button, Aimtab == 0 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE("Aimbot"), ImVec2(160, 32)))
                                Aimtab = 0;
                            ImGui::SameLine();
                            ImGui::PushStyleColor(ImGuiCol_Button, Aimtab == 1 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE("Macro"), ImVec2(160, 32)))
                                Aimtab = 1;
                            ImGui::SameLine();
                            ImGui::PushStyleColor(ImGuiCol_Button, Aimtab == 2 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE("Silent Aim Config"), ImVec2(180, 32)))
                                Aimtab = 2;
                        }
                        ImGui::EndChild();
                        ImGui::PopStyleColor(3);

                        ImGui::SetCursorPos({180, 66});

                        ImGui::BeginChild(OBFUSCATE("####Aim"), ImVec2(668, 542), true);
                        {
                            GhopApplyTouchScroll();

                            if (Aimtab == 0)
                            {
                                ImGui::PushItemWidth(250);
                                GhopToggle(OBFUSCATE("Enable Aimbot"), &AimEnable, 1);

                                ImGui::Separator();

                                const char *AimModeCombo[] = {oxorany(" Off"), oxorany(" Silent Aim (Rank)"), oxorany(" Bullet Tracking"), oxorany(" Silent Aim v3"), oxorany(" Natural Pro Aim")};
                                ImGui::Combo(OBFUSCATE(" Aimbot Engine"), &AimMode, AimModeCombo, IM_ARRAYSIZE(AimModeCombo));
                                if (AimMode == 4)
                                {
                                    ImGui::SliderFloat(OBFUSCATE("Camera Smooth"), &CameraAimSmooth, 1.5f, 15.0f, "%.1f");
                                    ImGui::SliderFloat(OBFUSCATE("Natural FOV"), &CameraAimFov, 4.0f, 45.0f, "%.0f deg");
                                    const char *BoneFocusCombo[] = {oxorany("Smart (Head+Chest)"), oxorany("Chest / Body"), oxorany("Head Priority")};
                                    ImGui::Combo(OBFUSCATE("Bone Focus"), &CameraAimBoneMode, BoneFocusCombo, IM_ARRAYSIZE(BoneFocusCombo));
                                    GhopToggle(OBFUSCATE("Show Aim FOV Circle"), &AimFov);
                                }
                                ImGui::Separator();

                                ImGui::TextColored(ImVec4(0.000f, 0.898f, 1.000f, 1.00f), (OBFUSCATE("Z-Position Control")));
                                ImGui::SliderInt(OBFUSCATE("Z-Position"), &MethodAimPostitionZ, -20.f, 20.f);
                                ImGui::Separator();

                                ImGui::TextColored(ImVec4(0.000f, 0.898f, 1.000f, 1.00f), (OBFUSCATE("Target Selection")));
                                GhopToggle(OBFUSCATE("Skip Bot"), &IgnoreBot);
                                GhopToggle(OBFUSCATE("Skip Knock"), &IgnoreKnocked);
                                GhopToggle(OBFUSCATE("Skip Invisible"), &VisCheck);
                                GhopToggle(OBFUSCATE("Target Training Dummies"), &TargetTrainingDummies);
                                ImGui::Separator();

                                ImGui::TextColored(ImVec4(0.000f, 0.898f, 1.000f, 1.00f), (OBFUSCATE("Aiming Line")));
                                GhopToggle(OBFUSCATE("Show Line To Target"), &MethodAimLine);
                                GhopToggle(OBFUSCATE("Aim Prediction"), &AimPrediction);
                                GhopToggle(OBFUSCATE("Aim Humanize"), &AimHumanize);
                                if (AimHumanize)
                                    ImGui::SliderInt(OBFUSCATE("Dir Clamp (deg)"), &AimDirClampDeg, 3, 45);
                                ImGui::SliderInt(OBFUSCATE("Silent Max Dist (m)"), &SilentAimMaxDistM, 0, 150);
                                GhopToggle(OBFUSCATE("Risk Auto-Cooldown"), &RiskCooldown);
                                ImGui::SameLine();
                                ImGui::ColorEdit4(OBFUSCATE("###Aimlinexolor"), (float *)&Settings::ESP::Color::Aimline, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
                                ImGui::SameLine();
                                ImGui::SliderFloat(OBFUSCATE("###Aimlinesize"), &Settings::ESP::Size::Aimline, 1.f, 5.f);
                                ImGui::SameLine();
                                ImGui::Checkbox(OBFUSCATE("From Center"), &FromCenterAimLine);
                            }

                            if (Aimtab == 1)
                            {
                                GhopToggle(OBFUSCATE("Fire Macro"), &AutoFire, 2);
                                GhopToggle(OBFUSCATE("Burst Limiter"), &AutoFireBurst);
                                if (AutoFireBurst)
                                {
                                    ImGui::SliderInt(OBFUSCATE("Burst Rounds"), &AutoFireBurstRounds, 4, 16);
                                    ImGui::SliderFloat(OBFUSCATE("Burst Pause (s)"), &AutoFireBurstPause, 0.05f, 0.30f, "%.2f");
                                }
                            }

                            if (Aimtab == 2)
                            {
                                GhopToggle(OBFUSCATE("Bypass Tracking Limit (360 Bullet)"), &BypassFovLimit, 2);
                                GhopToggle(OBFUSCATE("Bypass Tracking Fake Fix (No Fake Damage)"), &FixFakeDamage, 1);
                            }

                            ImGui::EndChild();
                        }
                    }

                    if (tab == 3)
                    {
                        // Top bar with sub-label + Safe/Risk legend matching mockup
                        ImGui::BeginChild(OBFUSCATE("####MemTop"), ImVec2(668, 46), true);
                        {
                            ImGui::SetCursorPos({14, 13});
                            ImGui::TextColored(ImVec4(0.000f, 0.898f, 1.000f, 1.0f), OBFUSCATE("Memory Modifications"));
                            ImGui::SameLine(465.0f);
                            ImDrawList *mdl = ImGui::GetWindowDrawList();
                            ImVec2 mp = ImGui::GetCursorScreenPos();
                            mdl->AddCircleFilled(ImVec2(mp.x, mp.y + 8.0f), 4.0f, IM_COL32(25, 216, 117, 255));
                            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10.0f);
                            ImGui::TextColored(ImVec4(0.10f, 0.85f, 0.46f, 1.0f), OBFUSCATE("SAFE"));
                            ImGui::SameLine(0.0f, 18.0f);
                            ImVec2 mp2 = ImGui::GetCursorScreenPos();
                            mdl->AddCircleFilled(ImVec2(mp2.x, mp2.y + 8.0f), 4.0f, IM_COL32(255, 46, 84, 255));
                            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10.0f);
                            ImGui::TextColored(ImVec4(1.00f, 0.24f, 0.38f, 1.0f), OBFUSCATE("RISK"));
                        }
                        ImGui::EndChild();

                        ImGui::SetCursorPos({180, 66});

                        ImGui::BeginChild(OBFUSCATE("####Memory"), ImVec2(276, 542), true);
                        {
                            GhopApplyTouchScroll();
                            ImGui::TextColored(ImVec4(0.424f, 0.478f, 0.576f, 1.0f), OBFUSCATE("Modifications"));
                            ImGui::Separator();
                            GhopToggle(OBFUSCATE("No Recoil"), &NoRecoil, 1);
                            GhopToggle(OBFUSCATE("Instant Hit"), &InstantHit, 2);
                            GhopToggle(OBFUSCATE("No Spread"), &NoSpread, 1);
                            GhopToggle(OBFUSCATE("Crosshair Controller"), &CrossController, 1);
                            GhopToggle(OBFUSCATE("iPad View"), &IpadView, 1);
                            GhopToggle(OBFUSCATE("Fast Fire"), &FastShoot, 2);
                            GhopToggle(OBFUSCATE("Fast Run"), &FastRun, 1);
                            GhopToggle(OBFUSCATE("Fast Parachute"), &FastParachute, 1);
                            GhopToggle(OBFUSCATE("Fast Gun Switch"), &FastSwich, 1);
                            GhopToggle(OBFUSCATE("Auto-Heal (Cover Safe)"), &AutoHeal, 2);
                            GhopToggle(OBFUSCATE("Fast Scope"), &FastScope, 1);
                            GhopToggle(OBFUSCATE("Scope FOV"), &ScopeFov, 1);
                            GhopToggle(OBFUSCATE("Fast Car"), &FastCar, 2);
                            GhopToggle(OBFUSCATE("Auto Vehicle Recovery"), &AutoVehicleRecovery, 1);
                            GhopToggle(OBFUSCATE("Slow Motion"), &SlowMotion, 2);
                            GhopToggle(OBFUSCATE("Fly Car"), &FlyCar, 2);
                            GhopToggle(OBFUSCATE("Fly Player"), &FlyPlayer, 2);
                            GhopToggle(OBFUSCATE("Spin Player"), &SpinPlayer, 1);
                            GhopToggle(OBFUSCATE("Weapon Size"), &WeaponSize, 1);
                            GhopToggle(OBFUSCATE("Player Size"), &PlayerSize, 1);
                            GhopToggle(OBFUSCATE("No Fog"), &NoFog, 1);
                            GhopToggle(OBFUSCATE("No Grass"), &NoGrass, 1);
                            GhopToggle(OBFUSCATE("No Smoke"), &NoSmoke, 1);
                            GhopToggle(OBFUSCATE("Unlock 120 FPS"), &Unlock120FPS, 1);
                            GhopToggle(OBFUSCATE("X Effect"), &XEffect, 1);
                            GhopToggle(OBFUSCATE("Universal Holo Camo"), &HoloCamo, 1);
                            GhopToggle(OBFUSCATE("Smart Loot"), &SmartLoot, 2);
                            GhopToggle(OBFUSCATE("Sticky / Homing Grenade"), &GrenadeAim, 2);
                            GhopToggle(OBFUSCATE("God View"), &GodView, 1);
                            GhopToggle(OBFUSCATE("Black Sky"), &BlackSky, 1);
                            GhopToggle(OBFUSCATE("Auto Speed Flash"), &AutoSpeedFlash, 1);
                            GhopToggle(OBFUSCATE("Weapon Safe Profile"), &WeaponSafeProfile);
                            GhopToggle(OBFUSCATE("Safe Status HUD"), &SafeStatusHUD);
                            GhopToggle(OBFUSCATE("Safe Mode (Trust Recovery)"), &SafeMode, 0);
                        }
                        ImGui::EndChild();

                        ImGui::SameLine();

                        ImGui::BeginChild(OBFUSCATE("####memoeyset"), ImVec2(384, 542), true);
                        {
                            GhopApplyTouchScroll();
                            ImGui::TextColored(ImVec4(0.424f, 0.478f, 0.576f, 1.0f), OBFUSCATE("Parameters & Fine-Tuning"));
                            ImGui::Separator();
                            ImGui::PushItemWidth(235);
                            if (InstantHit)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("Instant Hit")))
                                {
                                    
                                    ImGui::Text(OBFUSCATE("Value:"));
                                    ImGui::SameLine();
                                    ImGui::SliderInt(OBFUSCATE("##Instanhitvalue"), &InstantHitValue, 500, 10000);
                                    ImGui::TreePop();
                                }
                            }

                            if (AutoHeal)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("Auto-Heal Settings")))
                                {
                                    ImGui::Text(OBFUSCATE("Trigger Below HP:"));
                                    ImGui::SliderInt(OBFUSCATE("##AutoHealHP"), &AutoHealThreshold, 20, 75, "%d HP");
                                    ImGui::TreePop();
                                }
                            }
                            
                            if (CrossController)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("Crosshair Controller")))
                                {
                                    ImGui::Checkbox(OBFUSCATE("Compact / Small Crosshair"), &SmallCrosshair);
                                    ImGui::Checkbox(OBFUSCATE("Overlay Crosshair"), &OverlayCrosshair);
                                    if (OverlayCrosshair)
                                    {
                                        const char *chStyles[] = {
                                            oxorany("Tactical Cross"),
                                            oxorany("Cyber Diamond"),
                                            oxorany("T-Bracket"),
                                            oxorany("Halo Dot")
                                        };
                                        ImGui::Text(OBFUSCATE("Style:"));
                                        ImGui::SameLine();
                                        ImGui::Combo(OBFUSCATE("##CrossStyle"), &CrosshairStyle, chStyles, IM_ARRAYSIZE(chStyles));
                                    }
                                    ImGui::Checkbox(OBFUSCATE("RGB Crosshair"), &RgbCross);
                                    if (RgbCross)
                                    {
                                        ImGui::Text(OBFUSCATE("Speed:"));
                                        ImGui::SameLine();
                                        ImGui::SliderFloat(OBFUSCATE("##SpeedsXX"), &XEffectSpeed, 1, 20, "x%.0f");
                                    }
                                    if (!RgbCross)
                                    {
                                        ImGui::Text(OBFUSCATE("Crosshair color:"));
                                        ImGui::SameLine();
                                        ImGui::ColorEdit4(OBFUSCATE("##crossjair"), testfuckencolor3, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
                                    }
                                    ImGui::TreePop();
                                }
                            }


                            if (IpadView)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("iPad View")))
                                {
                                    ImGui::Text(OBFUSCATE("TPP FOV:"));
                                    ImGui::SameLine();
                                    ImGui::SliderInt(OBFUSCATE("##MemIpadView"), &IpadViewValue, 80, 150);
                                    ImGui::Text(OBFUSCATE("FPP FOV:"));
                                    ImGui::SameLine();
                                    ImGui::SliderInt(OBFUSCATE("##MemFppView"), &FppViewValue, 80, 150);
                                    ImGui::TreePop();
                                }
                            }

                            if (ScopeFov)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("Scope FOV")))
                                {
                                    ImGui::Text(OBFUSCATE("Wide View (Small Scope):"));
                                    ImGui::SliderInt(OBFUSCATE("##scopefov"), &ScopeFovValue, 15, 140, "%d deg");
                                    if (ImGui::Button(OBFUSCATE("Small 95"), ImVec2(95, 24)))
                                        ScopeFovValue = 95;
                                    ImGui::SameLine();
                                    if (ImGui::Button(OBFUSCATE("Wide 120"), ImVec2(95, 24)))
                                        ScopeFovValue = 120;
                                    ImGui::TreePop();
                                }
                            }

                            if (FastShoot)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("Fast Fire")))
                                {
                                    ImGui::Text(OBFUSCATE("Speed:"));
                                    ImGui::SameLine();
                                    ImGui::SliderInt(OBFUSCATE("##Fastsohtcaleu"), &FastShootValue, 5, 95);
                                    ImGui::TreePop();
                                }
                            }

                            if (FastRun)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("Fast Run")))
                                {
                                    ImGui::Text(OBFUSCATE("Mode:"));
                                    ImGui::SameLine();
                                    const char *FastRunModes[] = {oxorany("Auto"), oxorany("Crouch")};
                                    ImGui::Combo(OBFUSCATE(" ###fastrunmode"), &FastRunMode, FastRunModes, IM_ARRAYSIZE(FastRunModes));
                                    ImGui::Text(OBFUSCATE("Speed:"));
                                    ImGui::SameLine();
                                    ImGui::SliderFloat(OBFUSCATE("##fastrunvalue"), &FastRunValue, 1.00f, 3.50f, "%.2fx");
                                    ImGui::TreePop();
                                }
                            }

                            if (FastCar)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("Fast Car")))
                                {
                                    ImGui::Text(OBFUSCATE("Speed:"));
                                    ImGui::SameLine();
                                    ImGui::SliderInt(OBFUSCATE("##fastCar"), &FastCarValue, 500, 4000, "%d cm/s");
                                    ImGui::TreePop();
                                }
                            }
                            
                            if (FlyCar)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("Fly Car")))
                                {
                                    ImGui::Text(OBFUSCATE("Mode:"));
                                    ImGui::SameLine();
                                    const char *FlyCarModes[] = {oxorany("Horn"), oxorany("Always")};
                                    ImGui::Combo(OBFUSCATE(" ###flycarmode"), &FlyCarMode, FlyCarModes, IM_ARRAYSIZE(FlyCarModes));
                                    ImGui::Text(OBFUSCATE("Lift:"));
                                    ImGui::SameLine();
                                    ImGui::SliderInt(OBFUSCATE("##FlyCar"), &FlyCarValue, 300, 5000);
                                    ImGui::TreePop();
                                }
                            }
                            
                            if (FlyPlayer)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("Fly Player")))
                                {
                                    ImGui::Text(OBFUSCATE("Gravity:"));
                                    ImGui::SameLine();
                                    ImGui::SliderFloat(OBFUSCATE("##FlyPlayer"), &FlyPlayerValue, -2.0f, 1.0f, "%.2f");
                                    ImGui::TreePop();
                                }
                            }
                            
                            if (SlowMotion)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("Slow Motion")))
                                {
                                    ImGui::Text(OBFUSCATE("Mode:"));
                                    ImGui::SameLine();
                                    const char *SlowSlider[] = {oxorany("Auto"), oxorany("Crouch")};
                                    ImGui::Combo(OBFUSCATE(" ###sloemo"), &SlowMode, SlowSlider, IM_ARRAYSIZE(SlowSlider));
                                    ImGui::Text(OBFUSCATE("Speed:"));
                                    ImGui::SameLine();
                                    ImGui::SliderFloat(OBFUSCATE("##slowwsped"), &SlowMotionValue, 0.100f, 1.000f, "%.2f");
                                    ImGui::TreePop();
                                }
                            }
                          
                            if (SpinPlayer)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("Spin Player")))
                                {
                                    ImGui::Text(OBFUSCATE("Speed:"));
                                    ImGui::SameLine();
                                    ImGui::SliderInt(OBFUSCATE("##SpinPlayer"), &SpinPlayerValue, 5, 120);
                                    ImGui::TreePop();
                                }
                            }

                            if (WeaponSize)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("Weapon Size")))
                                {
                                    
                                    ImGui::Text(OBFUSCATE("Size:"));
                                    ImGui::SameLine();
                                    ImGui::SliderFloat(OBFUSCATE("##WeaponSize"), &WeaponSizeValue, 0.100f, 3.000f);
                                    ImGui::TreePop();
                                }
                            }

                            if (PlayerSize)
                            {
                                if (ImGui::TreeNode(OBFUSCATE("Player Size")))
                                {
                                    
                                    ImGui::Text(OBFUSCATE("Size:"));
                                    ImGui::SameLine();
                                    ImGui::SliderFloat(OBFUSCATE("#PlayerSize"), &PlayerSizeValue, 0.100f, 3.000f);
                                    ImGui::TreePop();
                                }
                            }

                        if (XEffect)
                        {
                            if (ImGui::TreeNode("X Effect (Hit FX)"))
                            {
                                const char *fxStyles[] = {
                                    oxorany("Wave RGB"),
                                    oxorany("Fire Flame"),
                                    oxorany("Lightning (Electric)"),
                                    oxorany("Ice Shatter (Glacier)"),
                                    oxorany("Brutal Blood Splat")
                                };
                                ImGui::Text("Effect Mode:");
                                ImGui::SameLine();
                                ImGui::Combo("##XFxMode", &XEffectStyle, fxStyles, IM_ARRAYSIZE(fxStyles));

                                ImGui::Text("Size / Power:");
                                ImGui::SameLine();
                                ImGui::SliderInt("##XEfct", &XEffectSizez, 10, 220, "%d");

                                ImGui::Text("Speed:");
                                ImGui::SameLine();
                                ImGui::SliderFloat("##SpeedsXX", &XEffectSpeed, 1, 20, "x%.0f");

                                if (XEffectStyle == 0)
                                {
                                    ImGui::Text("Head color:");
                                    ImGui::SameLine();
                                    ImGui::ColorEdit4("##Head", testfuckencolor, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
                                    ImGui::SameLine();
                                    ImGui::Text("  Wave RGB");
                                    ImGui::SameLine();
                                    ImGui::Checkbox("##Random1", &HeadRandom);

                                    ImGui::Text("Body color:");
                                    ImGui::SameLine();
                                    ImGui::ColorEdit4("##Body", testfuckencolor2, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
                                    ImGui::SameLine();
                                    ImGui::Text("  Wave RGB");
                                    ImGui::SameLine();
                                    ImGui::Checkbox("##Random2", &BodyRandom);
                                }

                                if (ImGui::Button(OBFUSCATE("Test Effect Preview"), ImVec2(220, 28)))
                                {
                                    GhopOverlay::TriggerHitFx(44.0f, false);
                                }
                                ImGui::TreePop();
                            }
                        }
                        
                        }
                        ImGui::EndChild();
                    }

                    if (tab == 4)
                    {
                        if (Settingstab > 1) Settingstab = 0;
                        ImGui::BeginChild(OBFUSCATE("###SetButtons"), ImVec2(668, 46), true);
                        {
                            ImGui::SetCursorPos({14, 7});
                            ImGui::PushStyleColor(ImGuiCol_Button, Settingstab == 0 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE("Main Settings"), ImVec2(180, 32)))
                                Settingstab = 0;
                            ImGui::SameLine();
                            ImGui::PushStyleColor(ImGuiCol_Button, Settingstab == 1 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE("Special Features"), ImVec2(180, 32)))
                                Settingstab = 1;
                        }
                        ImGui::EndChild();
                        ImGui::PopStyleColor(2);

                        ImGui::SetCursorPos({180, 66});

                        ImGui::BeginChild(OBFUSCATE("####SettingsClass"), ImVec2(668, 542), true);
                        {
                            GhopApplyTouchScroll();
                            if (Settingstab == 0)
                            {
                            ImGui::PushItemWidth(248);
                            if (ImGui::Button(OBFUSCATE("Unload Hack"), {644, 42.f}))
                            {
                                UnloadConfig();
                                UnloadNotification = true;
                                ShowMenu = false;
                            }
                            ImGui::Separator();                            
                            ImGui::SliderInt(OBFUSCATE("Update Tick"), &UpdateTickValue, 0.f, 500.f);
                            ImGui::SameLine();
                            const char *menulanguage[] = {oxorany("English")};
                            ImGui::Combo(OBFUSCATE("Language"), &language, menulanguage, IM_ARRAYSIZE(menulanguage));
                            ImGui::Separator();
                            GhopToggle(OBFUSCATE("Outline Text"), &TextBorder);
                            }

                            if (Settingstab == 1)
                            {
                                GhopToggle(OBFUSCATE("Show Damage"), &ShowDamage);
                                GhopToggle(OBFUSCATE("Show Nearest AR"), &WeaponLine);
                                GhopToggle(OBFUSCATE("Show Game Information"), &GameInfo);      
                                GhopToggle(OBFUSCATE("Kill Yourself"), &MyKill);
                                ImGui::Separator();
                                GhopToggle(OBFUSCATE("Fix Stucks"), &ServerFixStucks);
                            }
                            
                    }
                    ImGui::EndChild();
                }

                    if (tab == 5)
                    {
                        ImGui::BeginChild(OBFUSCATE("###CfgButtons"), ImVec2(668, 46), true);
                        {
                            ImGui::SetCursorPos({10, 7});
                            ImGui::PushItemWidth(555);
                            ImGui::InputTextWithHint(OBFUSCATE("##savekey"), (OBFUSCATE(ICON_FA_FILE_CODE " Config Name")), savegey, IM_ARRAYSIZE(savegey));
                            ImGui::SameLine();
                            if (ImGui::Button(OBFUSCATE(" Save "), {80.f, 30.f}))
                            {
                                SaveConfig();
                                SaveNotification = true;
                            }
                            ImGui::EndChild();
                        }

                        ImGui::SetCursorPos({180, 66});

                        ImGui::BeginChild(OBFUSCATE("####Configs"), ImVec2(668, 542), true);
                        {
                            GhopApplyTouchScroll();
                            
                            if (load1)
                            {
                                ImGui::BeginChild(OBFUSCATE("####Load1"), ImVec2(644, 44), true);
                                {
                                    if (LoadNotification == true)
                                    {
                                    ImGui::InsertNotification({ ImGuiToastType_Success, 2000, "Load menu successful.", "" });
                                     LoadNotification = false;
                                    }
                                     if (LoadLobbyNotification == true)
                                    {
                                    ImGui::InsertNotification({ ImGuiToastType_Error, 2000, "You are not in the match.", "" });
                                     LoadLobbyNotification = false;
                                    }
                                    if (UnloadNotification == true)
                                    {
                                    ImGui::InsertNotification({ ImGuiToastType_Success, 2000, "Unload menu successful.", "" });
                                    UnloadNotification = false;
                                    }
                                    if (SaveNotification == true)
                                    {
                                    ImGui::InsertNotification({ ImGuiToastType_Success, 2000, "Save menu successful.", "" });
                                    SaveNotification = false;
                                    }

                                    ImGui::Text(OBFUSCATE(" Load 1 "));
                                    ImGui::SetCursorPos({330, 7});

                                    if (ImGui::Button(OBFUSCATE("Save"), {50.f, 28.f}))
                                    {
                                       SaveConfig();
                                        SaveNotification = true;
                                    }
                                    ImGui::SameLine();
                                    if (ImGui::Button(OBFUSCATE("Load"), {50.f, 28.f}))
                                    {
                                         if (!g_PlayerController && !g_PlayerCharacter)
                                        {
                                        LoadLobbyNotification = true;
                                        }
                                        if (g_PlayerController && g_PlayerCharacter)
                                        {
                                       LoadConfig();
                                        LoadNotification = true;
                                        }
                                    }
                                    ImGui::SameLine();
                                    if (ImGui::Button(OBFUSCATE("Unload"), {80.f, 28.f}))
                                    {                                       
                                        UnloadConfig();
                                        UnloadNotification = true;
                                    }

                                    if (g_PlayerCharacter && g_PlayerController)
                                    {
                                        if (!FirstGame)
                                            FirstGame = 1;
                                    }

                                    if (!g_PlayerCharacter && !g_PlayerController)
                                    {
                                           if (FirstGame)
                                          {
                                             UnloadConfig();
                                             FirstGame = 0; 
                                          }
                                    }

                                    ImGui::SetCursorPos({604, 6});
                                    if (ImGui::Button(OBFUSCATE("x"), {30.f, 28.f}))
                                    {
                                        load1 = false;
                                    }
                                 ImGui::EndChild();
                                }
						}

                            /*
                            if (load2)
                            {
                            ImGui::BeginChild(OBFUSCATE("####Load2"), ImVec2(663, 41), true);
                            {
                            ImGui::Text(OBFUSCATE(" Load 2 "));
                            ImGui::SetCursorPos({350 , 5});

                            if (ImGui::Button(OBFUSCATE("Save"), {50.f,28.f}))
                            {
                            SaveConfig();
                            }
                            ImGui::SameLine();
                            if (ImGui::Button(OBFUSCATE("Load"), {50.f,28.f}))
                            {
                            LoadConfig2();
                            }
                            ImGui::SameLine();
                            if (ImGui::Button(OBFUSCATE("Unload"), {80.f,28.f}))
                            {
                            UnloadConfig();
                            }
                            ImGui::SetCursorPos({ 622, 5 });
                            if (ImGui::Button(OBFUSCATE("x"), {30.f,28.f}))
                            {
                            load2 = false;
                            }
                            }
                            ImGui::EndChild();
                            }


                            if (load3)
                            {
                            ImGui::BeginChild(OBFUSCATE("####Load3"), ImVec2(663, 41), true);
                            {
                            ImGui::Text(OBFUSCATE(" Load 3 "));
                            ImGui::SetCursorPos({350 , 5});

                            if (ImGui::Button(OBFUSCATE("Save"), {50.f,28.f}))
                            {
                            SaveConfig3();
                            }
                            ImGui::SameLine();
                            if (ImGui::Button(OBFUSCATE("Load"), {50.f,28.f}))
                            {
                            LoadConfig3();
                            }
                            ImGui::SameLine();
                            if (ImGui::Button(OBFUSCATE("Unload"), {80.f,28.f}))
                            {
                            UnloadConfig();
                            }
                            ImGui::SetCursorPos({ 622, 5 });
                            if (ImGui::Button(OBFUSCATE("x"), {30.f,28.f}))
                            {
                            load3 = false;
                            }
                            }
                            ImGui::EndChild();
                            }

                            if (load4)
                            {
                            ImGui::BeginChild(OBFUSCATE("####Load4"), ImVec2(663, 41), true);
                            {
                            ImGui::Text(OBFUSCATE(" Load 4 "));
                            ImGui::SetCursorPos({350 , 5});

                            if (ImGui::Button(OBFUSCATE("Save"), {50.f,28.f}))
                            {
                            SaveConfig4();
                            }
                            ImGui::SameLine();
                            if (ImGui::Button(OBFUSCATE("Load"), {50.f,28.f}))
                            {
                            LoadConfig4();
                            }
                            ImGui::SameLine();
                            if (ImGui::Button(OBFUSCATE("Unload"), {80.f,28.f}))
                            {
                            UnloadConfig();
                            }
                            ImGui::SetCursorPos({ 622, 5 });
                            if (ImGui::Button(OBFUSCATE("x"), {30.f,28.f}))
                            {
                            load4 = false;
                            }
                            }
                            ImGui::EndChild();
                            }
                            */
                        }
                        ImGui::EndChild();
                    }
                    
                    if (tab == 6)
                    {
                        ImGui::BeginChild(OBFUSCATE("###DebugButtons"), ImVec2(668, 46), true);
                        {
                            ImGui::SetCursorPos({14, 7});
                            ImGui::PushStyleColor(ImGuiCol_Button, Debugtab == 0 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE("Status & RAM"), ImVec2(180, 32)))
                                Debugtab = 0;
                            ImGui::SameLine();
                            ImGui::PushStyleColor(ImGuiCol_Button, Debugtab == 1 ? active : inactive);
                            if (ImGui::Button(OBFUSCATE("Live Logs"), ImVec2(180, 32)))
                                Debugtab = 1;
                        }
                        ImGui::EndChild();
                        ImGui::PopStyleColor(2);

                        ImGui::SetCursorPos({180, 66});

                        ImGui::BeginChild(OBFUSCATE("####DebugBody"), ImVec2(668, 542), true);
                        {
                            static double s_lastSampleMs = -2000.0;
                            static float s_rssMb = 0.0f, s_vmMb = 0.0f;
                            static float s_memTotalMb = 0.0f, s_memAvailMb = 0.0f;
                            static char s_snapshotStatus[128] = {0};

                            double nowSec = ImGui::GetTime();
                            if (nowSec - s_lastSampleMs >= 1.0)
                            {
                                s_lastSampleMs = nowSec;
                                if (FILE *fs = fopen(OBFUSCATE("/proc/self/status"), "r"))
                                {
                                    char line[256];
                                    while (fgets(line, sizeof(line), fs))
                                    {
                                        unsigned long kb = 0;
                                        if (sscanf(line, "VmRSS: %lu kB", &kb) == 1)
                                            s_rssMb = (float)kb / 1024.0f;
                                        else if (sscanf(line, "VmSize: %lu kB", &kb) == 1)
                                            s_vmMb = (float)kb / 1024.0f;
                                    }
                                    fclose(fs);
                                }
                                if (FILE *fm = fopen(OBFUSCATE("/proc/meminfo"), "r"))
                                {
                                    char line[256];
                                    while (fgets(line, sizeof(line), fm))
                                    {
                                        unsigned long kb = 0;
                                        if (sscanf(line, "MemTotal: %lu kB", &kb) == 1)
                                            s_memTotalMb = (float)kb / 1024.0f;
                                        else if (sscanf(line, "MemAvailable: %lu kB", &kb) == 1)
                                            s_memAvailMb = (float)kb / 1024.0f;
                                    }
                                    fclose(fm);
                                }
                            }

                            auto DrawStatusBadge = [](const char *label, bool ok, const char *okTxt, const char *badTxt)
                            {
                                ImGui::Text(OBFUSCATE("%s:"), label);
                                ImGui::SameLine(220.0f);
                                ImGui::TextColored(ok ? ImVec4(0.25f, 1.0f, 0.25f, 1.0f) : ImVec4(1.0f, 0.75f, 0.2f, 1.0f),
                                                   "%s", ok ? okTxt : badTxt);
                            };

                            if (Debugtab == 0)
                            {
                                ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), OBFUSCATE("[System & RAM Monitor]"));
                                ImGui::Separator();
                                ImGui::Text(OBFUSCATE("App RSS / VM Size: %.1f MB / %.1f MB"), s_rssMb, s_vmMb);
                                ImGui::Text(OBFUSCATE("Phone Avail / Total RAM: %.0f MB / %.0f MB"), s_memAvailMb, s_memTotalMb);
                                ImGui::Text(OBFUSCATE("RAM Risk (LMKD):"));
                                ImGui::SameLine(220.0f);
                                if (s_memAvailMb <= 0.0f)
                                    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), OBFUSCATE("Reading..."));
                                else if (s_memAvailMb < 350.0f)
                                    ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f), OBFUSCATE("HIGH RISK (<350 MB free)"));
                                else if (s_memAvailMb < 600.0f)
                                    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), OBFUSCATE("MODERATE (<600 MB free)"));
                                else
                                    ImGui::TextColored(ImVec4(0.25f, 1.0f, 0.25f, 1.0f), OBFUSCATE("HEALTHY"));

                                ImGui::Text(OBFUSCATE("Render FPS / Resolution: %.1f FPS | Game:%dx%d Overlay:%dx%d"),
                                            Io.Framerate, glWidth, glHeight,
                                            GhopOverlay::g_OverlayW.load(), GhopOverlay::g_OverlayH.load());
                                DrawStatusBadge(OBFUSCATE("Stream Overlay"),
                                                GhopOverlay::g_SurfaceOverlayActive.load(),
                                                GhopOverlay::g_SkipScreenshotActive.load() ? OBFUSCATE("SKIP_SCREENSHOT ACTIVE (0x40)") : OBFUSCATE("SURFACE_CONTROL READY"),
                                                OBFUSCATE("INLINE FALLBACK"));

                                ImGui::Spacing();
                                ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), OBFUSCATE("[BanFix & Native Hooks]"));
                                ImGui::Separator();
                                char ue4Buf[64], anogsBuf[64], anortBuf[64], hdmpveBuf[64];
                                snprintf(ue4Buf, sizeof(ue4Buf), "ARMED (0x%lx)", (unsigned long)(UE4 ? UE4 : GhopDebug::g_ue4_base.load()));
                                snprintf(anogsBuf, sizeof(anogsBuf), "ARMED (0x%lx)", (unsigned long)GhopDebug::g_anogs_base.load());
                                snprintf(anortBuf, sizeof(anortBuf), "ARMED (0x%lx)", (unsigned long)GhopDebug::g_anort_base.load());
                                snprintf(hdmpveBuf, sizeof(hdmpveBuf), "ARMED (0x%lx)", (unsigned long)GhopDebug::g_hdmpve_base.load());
                                DrawStatusBadge(OBFUSCATE("libUE4.so"), GhopDebug::g_ue4_ok.load() || UE4 != 0, ue4Buf, OBFUSCATE("Waiting..."));
                                DrawStatusBadge(OBFUSCATE("libanogs.so"), GhopDebug::g_anogs_ok.load(), anogsBuf, OBFUSCATE("Waiting..."));
                                DrawStatusBadge(OBFUSCATE("libanort.so"), GhopDebug::g_anort_ok.load(), anortBuf, OBFUSCATE("Not loaded"));
                                DrawStatusBadge(OBFUSCATE("libhdmpve.so"), GhopDebug::g_hdmpve_ok.load(), hdmpveBuf, OBFUSCATE("Not loaded"));
                                DrawStatusBadge(OBFUSCATE("GhopCrash Handler"), GhopDebug::g_crash_armed.load(), OBFUSCATE("ARMED (SA_ONSTACK)"), OBFUSCATE("DISARMED"));
                                DrawStatusBadge(OBFUSCATE("Shoot VTable[174]"), GhopDebug::g_shoot_vtable_ok.load(), OBFUSCATE("HOOKED"), OBFUSCATE("Inline / Pending weapon"));
                                ImGui::Text(OBFUSCATE("Blocked Telemetry: [BAN-FIRE]=%d | [BAN-CATCH]=%d"),
                                            GhopDebug::g_ban_fire_cnt.load(), GhopDebug::g_ban_catch_cnt.load());
                                bool tlgOk = (TlgLogger::g_token.find("YOUR_") == std::string::npos &&
                                              TlgLogger::g_chat.find("YOUR_") == std::string::npos);
                                DrawStatusBadge(OBFUSCATE("Telegram Logger"), tlgOk, OBFUSCATE("CONFIGURED"), OBFUSCATE("DISABLED (no token)"));

                                ImGui::Spacing();
                                ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), OBFUSCATE("[Engine & Aim State]"));
                                ImGui::Separator();
                                auto *dbgWorld = GetWorld();
                                DrawStatusBadge(OBFUSCATE("UWorld / GNames / UObj"),
                                                (!isObjectInvalid(dbgWorld) && SDK::FName::GNames && SDK::UObject::GUObjectArray),
                                                OBFUSCATE("VALID"), OBFUSCATE("LOBBY / NULL"));
                                DrawStatusBadge(OBFUSCATE("PlayerCtrl / LocalPawn"),
                                                (!isObjectInvalid(g_PlayerController) && !isObjectInvalid(g_PlayerCharacter)),
                                                OBFUSCATE("IN MATCH"), OBFUSCATE("NONE"));
                                const char *aimModesDbg[] = {"Off", "Silent Aim", "Bullet Tracking", "Silent Aim v3", "Natural Pro Aim"};
                                const char *curModeName = (AimMode >= 0 && AimMode <= 4) ? aimModesDbg[AimMode] : "Unknown";
                                ImGui::Text(OBFUSCATE("AimBot: %s | Mode: %s | FOV: %d (%s) | 360: %s | FakeFix: %s"),
                                            AimEnable ? "ON" : "OFF", curModeName, AimFovValue, AimFov ? "ON" : "OFF",
                                            BypassFovLimit ? "ON" : "OFF", FixFakeDamage ? "ON" : "OFF");

                                ImGui::Spacing();
                                ImGui::Separator();
                                bool autoFile = GhopDebug::g_auto_file_log.load();
                                if (ImGui::Checkbox(OBFUSCATE("Auto-Save All Logs to GhopDebug.log"), &autoFile))
                                {
                                    GhopDebug::g_auto_file_log.store(autoFile);
                                    GhopDebug::log(0, "Debug: auto file log %s", autoFile ? "ENABLED" : "DISABLED");
                                }

                                if (ImGui::Button(OBFUSCATE("Test GhopLog Ping"), ImVec2(200, 32)))
                                {
                                    __android_log_print(ANDROID_LOG_INFO, "GhopGhop",
                                        "[Debug] Ping RSS=%.1fMB Avail=%.0fMB FPS=%.1f", s_rssMb, s_memAvailMb, Io.Framerate);
                                    GhopDebug::log(1, "[Debug] Ping RSS=%.1fMB Avail=%.0fMB FPS=%.1f",
                                                   s_rssMb, s_memAvailMb, Io.Framerate);
                                    TlgLogger::push("[Debug] Manual Ping OK");
                                    snprintf(s_snapshotStatus, sizeof(s_snapshotStatus), "Ping emitted to Logcat & Live Logs");
                                }
                                ImGui::SameLine();
                                if (ImGui::Button(OBFUSCATE("Save Debug Snapshot"), ImVec2(210, 32)))
                                {
                                    GhopDebug::init_log_path();
                                    if (GhopDebug::g_log_path[0] != '\0')
                                    {
                                        FILE *out = fopen(GhopDebug::g_log_path, "a");
                                        if (out)
                                        {
                                            fprintf(out, "=== SNAPSHOT RSS=%.1fMB Avail=%.0f/%.0fMB FPS=%.1f UE4=0x%lx ANOGS=0x%lx Fire=%d Catch=%d ===\n",
                                                    s_rssMb, s_memAvailMb, s_memTotalMb, Io.Framerate,
                                                    (unsigned long)(UE4 ? UE4 : GhopDebug::g_ue4_base.load()),
                                                    (unsigned long)GhopDebug::g_anogs_base.load(),
                                                    GhopDebug::g_ban_fire_cnt.load(), GhopDebug::g_ban_catch_cnt.load());
                                            auto entries = GhopDebug::snapshot_logs();
                                            for (const auto &e : entries)
                                                fprintf(out, "%s\n", e.text);
                                            fclose(out);
                                            GhopDebug::log(1, "Snapshot saved to GhopDebug.log");
                                            snprintf(s_snapshotStatus, sizeof(s_snapshotStatus), "Saved: %s", GhopDebug::g_log_path);
                                        }
                                        else
                                        {
                                            snprintf(s_snapshotStatus, sizeof(s_snapshotStatus), "Failed to open log file");
                                        }
                                    }
                                }
                                if (s_snapshotStatus[0] != '\0')
                                {
                                    ImGui::TextColored(ImVec4(0.3f, 0.9f, 1.0f, 1.0f), "%s", s_snapshotStatus);
                                }
                            }
                            else if (Debugtab == 1)
                            {
                                auto entries = GhopDebug::snapshot_logs();
                                ImGui::Text(OBFUSCATE("Recent Events (%d / 60):"), (int)entries.size());
                                ImGui::SameLine();
                                if (ImGui::Button(OBFUSCATE("Clear View"), ImVec2(115, 26)))
                                {
                                    GhopDebug::clear_logs();
                                }
                                ImGui::SameLine();
                                if (ImGui::Button(OBFUSCATE("Wipe File"), ImVec2(115, 26)))
                                {
                                    GhopDebug::init_log_path();
                                    if (GhopDebug::g_log_path[0] != '\0')
                                        unlink(GhopDebug::g_log_path);
                                    GhopDebug::clear_logs();
                                }
                                ImGui::SameLine();
                                if (ImGui::Button(OBFUSCATE("Reload File"), ImVec2(120, 26)))
                                {
                                    GhopDebug::clear_logs();
                                    GhopDebug::load_tail_from_file();
                                }
                                ImGui::Separator();

                                ImGui::BeginChild(OBFUSCATE("###DebugLogScroll"), ImVec2(0, 0), true);
                                {
                                    GhopApplyTouchScroll();
                                    if (entries.empty())
                                    {
                                        ImGui::TextDisabled(OBFUSCATE("No events captured yet..."));
                                    }
                                    else
                                    {
                                        for (int i = (int)entries.size() - 1; i >= 0; --i)
                                        {
                                            const auto &e = entries[i];
                                            ImVec4 col = ImVec4(0.92f, 0.92f, 0.94f, 1.0f);
                                            if (e.level == 1) col = ImVec4(0.30f, 1.0f, 0.35f, 1.0f);
                                            else if (e.level == 2) col = ImVec4(1.0f, 0.78f, 0.20f, 1.0f);
                                            else if (e.level >= 3) col = ImVec4(1.0f, 0.30f, 0.30f, 1.0f);
                                            ImGui::PushStyleColor(ImGuiCol_Text, col);
                                            ImGui::TextWrapped("%s", e.text);
                                            ImGui::PopStyleColor();
                                        }
                                    }
                                }
                                ImGui::EndChild();
                            }
                        }
                        ImGui::EndChild();
                    }

                    if (tab == 7)
                    {
                        ImGui::BeginChild(OBFUSCATE("###GuestHeader"), ImVec2(668, 46), true);
                        {
                            ImGui::SetCursorPos({14, 13});
                            ImGui::TextColored(ImVec4(0.000f, 0.898f, 1.000f, 1.0f), OBFUSCATE(ICON_FA_USER "  BGMI Native Guest Login & Reset (Offset-Based, No Lua)"));
                        }
                        ImGui::EndChild();

                        ImGui::SetCursorPos({180, 66});

                        ImGui::BeginChild(OBFUSCATE("####GuestBody"), ImVec2(668, 542), true);
                        {
                            GhopApplyTouchScroll();

                            std::string gUid, gName, gOpenId, gMsg;
                            bool hudReady = false, loggedIn = false;
                            GuestSys::GetStatusSnapshot(gUid, gName, gOpenId, gMsg, hudReady, loggedIn);

                            ImGui::TextColored(ImVec4(0.424f, 0.478f, 0.576f, 1.0f), OBFUSCATE("Auto Guest Login (Default ON - Native SDK Offsets, Zero Lua)"));
                            ImGui::Separator();

                            if (GhopToggle(OBFUSCATE("Auto Guest Login (Native Offset)"), &AutoGuestLogin))
                                GuestSys::SyncToggleState();
                            if (GhopToggle(OBFUSCATE("Skip Training Ground (Native + OpenId)"), &GuestSkipTraining))
                                GuestSys::SyncToggleState();

                            ImGui::Spacing();
                            ImGui::TextColored(ImVec4(0.424f, 0.478f, 0.576f, 1.0f), OBFUSCATE("Live BGMI Guest Status"));
                            ImGui::Separator();

                            ImGui::Text(OBFUSCATE("Package:"));
                            ImGui::SameLine(190.0f);
                            ImGui::TextColored(ImVec4(0.25f, 1.0f, 0.45f, 1.0f), OBFUSCATE("com.pubg.imobile (BGMI Only)"));

                            ImGui::Text(OBFUSCATE("Guest UID:"));
                            ImGui::SameLine(190.0f);
                            ImGui::Text(OBFUSCATE("%s"), gUid.empty() ? "Not generated / wiped" : gUid.c_str());

                            ImGui::Text(OBFUSCATE("Live OpenId:"));
                            ImGui::SameLine(190.0f);
                            ImGui::Text(OBFUSCATE("%s"), gOpenId.empty() ? "Waiting login..." : gOpenId.c_str());

                            ImGui::Text(OBFUSCATE("Nickname:"));
                            ImGui::SameLine(190.0f);
                            ImGui::Text(OBFUSCATE("%s"), gName.empty() ? "None" : gName.c_str());

                            ImGui::Text(OBFUSCATE("Native HUD / Login:"));
                            ImGui::SameLine(190.0f);
                            ImGui::TextColored(loggedIn ? ImVec4(0.25f, 1.0f, 0.45f, 1.0f) : ImVec4(1.0f, 0.78f, 0.25f, 1.0f),
                                               OBFUSCATE("%s | %s"),
                                               hudReady ? "FrontendHUD Ready" : "Waiting FrontendHUD",
                                               loggedIn ? "Logged In" : (AutoGuestLogin ? "Pending Login UI" : "Paused"));

                            ImGui::Text(OBFUSCATE("Status:"));
                            ImGui::SameLine(190.0f);
                            ImGui::TextWrapped("%s", gMsg.c_str());

                            ImGui::Spacing();
                            ImGui::TextColored(ImVec4(0.424f, 0.478f, 0.576f, 1.0f), OBFUSCATE("Guest Reset & Native Login Actions"));
                            ImGui::Separator();

                            if (ImGui::Button(OBFUSCATE("New Guest ID (Reset Login)"), ImVec2(310, 42)))
                            {
                                GuestSys::ResetLoginNewIdentity();
                                ImGui::InsertNotification({ImGuiToastType_Success, 2500, "New BGMI guest identity created.", ""});
                            }
                            ImGui::SameLine();
                            if (ImGui::Button(OBFUSCATE("Reset Guest Data (Clear All)"), ImVec2(310, 42)))
                            {
                                GuestSys::ResetGuestAll();
                                ImGui::InsertNotification({ImGuiToastType_Info, 2500, "BGMI guest data cleared. Restart game.", ""});
                            }

                            if (ImGui::Button(OBFUSCATE("Guest Login Now (Native)"), ImVec2(310, 42)))
                            {
                                GuestSys::ForceNativeGuestLoginNow();
                                ImGui::InsertNotification({ImGuiToastType_Success, 2000, "Triggered native GuestLogin.", ""});
                            }
                            ImGui::SameLine();
                            if (ImGui::Button(OBFUSCATE("Clear SharedPrefs UUID Only"), ImVec2(310, 42)))
                            {
                                GuestSys::ClearPrefsOnly();
                                ImGui::InsertNotification({ImGuiToastType_Info, 2000, "BGMI guest SharedPrefs cleared.", ""});
                            }

                            ImGui::Spacing();
                            ImGui::TextDisabled(OBFUSCATE("Tip: Uses BGMI native UScriptHelperClient & UIMSDKHelper offsets (no Lua)."));
                        }
                        ImGui::EndChild();
                    }

                    ImGui::PopStyleVar();
                    ImGui::PopStyleColor();
                }
            }
            ImGui::End();

            ImGui::PopStyleVar(3); // FramePadding, WindowRounding & Alpha
        }
    }
}
}

static bool g_InlineFallbackInit = false;

void *OverlayThread(void *)
{
    while (!g_App || !g_App->activity)
        usleep(100000);

    if (density <= 0 && g_App->config)
        density = AConfiguration_getDensity(g_App->config);
    if (density <= 0)
        density = 420;

    android::AImGui::Options options;
    options.activity       = g_App->activity;
    options.skipScreenshot = HideESP;
    options.onContextReady = GhopApplyImGuiStyleAndFonts;
    android::AImGui overlay(options);

    uint64_t lastGen = 0;
    bool loggedReady = false;

    while (true)
    {
        overlay.SetSecureMode(HideESP);
        overlay.BeginFrame();

        if (!bool(overlay))
        {
            if (overlay.HasPermanentlyFailed())
            {
                GhopOverlay::g_SurfaceOverlayActive.store(false, std::memory_order_release);
                GhopOverlay::g_UseInlineFallback.store(true, std::memory_order_release);
                GhopDebug::log(2, "OverlayThread: SurfaceControl unavailable -> fallback inline");
                break;
            }
            usleep(50000);
            continue;
        }

        GhopOverlay::g_SurfaceOverlayActive.store(true, std::memory_order_release);
        GhopOverlay::g_UseInlineFallback.store(false, std::memory_order_release);
        GhopOverlay::g_SkipScreenshotActive.store(overlay.IsSkipScreenshotActive(), std::memory_order_release);

        if (!loggedReady)
        {
            loggedReady = true;
            GhopDebug::log(1, "OverlayThread: SurfaceControl ready %dx%d (HideESP=%d skip=%d)",
                           overlay.GetScreenWidth(), overlay.GetScreenHeight(),
                           HideESP ? 1 : 0, overlay.IsSkipScreenshotActive() ? 1 : 0);
        }

        uint64_t curGen = overlay.GetContextGeneration();
        if (curGen != 0 && curGen != lastGen)
        {
            lastGen = curGen;
            initImGui = true;
            GhopDebug::log(1, "OverlayThread: context gen=%llu StreamMode=%s",
                           (unsigned long long)curGen, HideESP ? "ON" : "OFF");
        }

        int ovW = overlay.GetScreenWidth();
        int ovH = overlay.GetScreenHeight();
        GhopOverlay::g_OverlayW.store(ovW, std::memory_order_relaxed);
        GhopOverlay::g_OverlayH.store(ovH, std::memory_order_relaxed);

        GhopEspFrame frame;
        {
            std::lock_guard<std::mutex> lock(GhopOverlay::g_FrameMutex);
            frame = GhopOverlay::g_PublishedFrame;
        }

        float sx = (frame.srcW > 0 && ovW > 0) ? ((float)ovW / (float)frame.srcW) : 1.0f;
        float sy = (frame.srcH > 0 && ovH > 0) ? ((float)ovH / (float)frame.srcH) : 1.0f;
        float invSx = (sx > 0.0f) ? (1.0f / sx) : 1.0f;
        float invSy = (sy > 0.0f) ? (1.0f / sy) : 1.0f;

        if (!frame.drawList.cmds.empty())
        {
            frame.drawList.Replay(ImGui::GetBackgroundDrawList(), ImGui::GetFont(), font2, sx, sy);
        }

        GhopRenderMenuAndHUD(ovW, ovH, frame.island, frame.gameInfo, true, invSx, invSy);

        overlay.EndFrame();
    }
    return nullptr;
}

void GhopPublishEspOnGameThread(int ScreenWidth, int ScreenHeight)
{
    if (GhopOverlay::g_UseInlineFallback.load(std::memory_order_acquire))
        return;

    int w = (glWidth > 0) ? glWidth : ((ScreenWidth > 0) ? ScreenWidth : screenWidth);
    int h = (glHeight > 0) ? glHeight : ((ScreenHeight > 0) ? ScreenHeight : screenHeight);
    if (w <= 0 || h <= 0)
        return;

    static double s_lastEspGameTick = 0.0;
    double nowSec = GhopOverlay::GetMonotonicSeconds();
    float dt = (s_lastEspGameTick > 0.0)
                   ? (float)std::max(0.001, std::min(0.05, nowSec - s_lastEspGameTick))
                   : 0.016f;
    s_lastEspGameTick = nowSec;

    static GhopEspFrame s_workFrame;
    static int s_emptyStreak = 0;
    s_workFrame.drawList.Clear();
    s_workFrame.srcW = w;
    s_workFrame.srcH = h;
    DrawESP(&s_workFrame.drawList, w, h, &s_workFrame, dt);

    bool holdPrevEsp = false;
    if (s_workFrame.drawList.cmds.empty() && !HideESP && !isObjectInvalid(g_PlayerCharacter) && s_emptyStreak < 4)
    {
        s_emptyStreak++;
        holdPrevEsp = true;
    }
    else
    {
        s_emptyStreak = 0;
    }

    {
        std::lock_guard<std::mutex> lock(GhopOverlay::g_FrameMutex);
        if (holdPrevEsp && !GhopOverlay::g_PublishedFrame.drawList.cmds.empty())
        {
            GhopOverlay::g_PublishedFrame.island = s_workFrame.island;
            GhopOverlay::g_PublishedFrame.gameInfo = s_workFrame.gameInfo;
        }
        else
        {
            std::swap(GhopOverlay::g_PublishedFrame, s_workFrame);
        }
    }
}

EGLBoolean (*orig_eglSwapBuffers)(EGLDisplay dpy, EGLSurface surface);
EGLBoolean _eglSwapBuffers(EGLDisplay dpy, EGLSurface surface)
{
    EGLint surfW = 0, surfH = 0;
    eglQuerySurface(dpy, surface, EGL_WIDTH, &surfW);
    eglQuerySurface(dpy, surface, EGL_HEIGHT, &surfH);
    if (surfW <= 0 || surfH <= 0)
        return orig_eglSwapBuffers ? orig_eglSwapBuffers(dpy, surface) : eglSwapBuffers(dpy, surface);

    if (!g_App)
    {
        glWidth = surfW;
        glHeight = surfH;
        return orig_eglSwapBuffers ? orig_eglSwapBuffers(dpy, surface) : eglSwapBuffers(dpy, surface);
    }

    // Fix #45: ADB tombstone 18:36:25 proved SIGSEGV fault 0x90 in
    // ANativeWindow_getWidth(NULL) when g_App->window is torn down in lobby.
    // Never pass NULL to ANativeWindow_* / AConfiguration_getDensity.
    if (!g_App->window) {
        glWidth = surfW;
        glHeight = surfH;
        screenWidth = glWidth;
        screenHeight = glHeight;
        density = (g_App->config) ? (float)AConfiguration_getDensity(g_App->config) : 1.0f;
        return orig_eglSwapBuffers ? orig_eglSwapBuffers(dpy, surface) : eglSwapBuffers(dpy, surface);
    }
    screenWidth = ANativeWindow_getWidth(g_App->window);
    screenHeight = ANativeWindow_getHeight(g_App->window);
    density = (g_App->config) ? (float)AConfiguration_getDensity(g_App->config) : 1.0f;

    // Ignore secondary/offscreen EGL surfaces (e.g. WebView/GVoice/shadow buffers) so inline ESP never flickers
    if (screenWidth > 0 && screenHeight > 0 &&
        (surfW < (EGLint)((float)screenWidth * 0.80f) || surfH < (EGLint)((float)screenHeight * 0.80f)))
    {
        return orig_eglSwapBuffers ? orig_eglSwapBuffers(dpy, surface) : eglSwapBuffers(dpy, surface);
    }
    glWidth = surfW;
    glHeight = surfH;

    if (!GhopOverlay::g_UseInlineFallback.load(std::memory_order_acquire))
    {
        // SurfaceControl ESP is published safely from UEGameThread inside ProcessEventModule();
        // never read UE4 actors/UObjects from RenderThread (_eglSwapBuffers).
        return orig_eglSwapBuffers ? orig_eglSwapBuffers(dpy, surface) : eglSwapBuffers(dpy, surface);
    }

    static double s_lastSwapTime = 0.0;
    double nowSec = GhopOverlay::GetMonotonicSeconds();
    float dt = (s_lastSwapTime > 0.0) ? (float)std::max(0.001, std::min(0.05, nowSec - s_lastSwapTime)) : 0.016f;
    s_lastSwapTime = nowSec;

    if (!g_InlineFallbackInit)
    {
        ImGui::CreateContext();
        GhopApplyImGuiStyleAndFonts();
        ImGui_ImplAndroid_Init();
        ImGui_ImplOpenGL3_Init(OBFUSCATE("#version 300 es"));
        g_InlineFallbackInit = true;
        initImGui = true;
    }

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplAndroid_NewFrame(glWidth, glHeight);
    ImGui::NewFrame();

    GhopEspFrame inlineFrame;
    inlineFrame.srcW = glWidth;
    inlineFrame.srcH = glHeight;
    DrawESP(&inlineFrame.drawList, glWidth, glHeight, &inlineFrame, dt);
    if (!inlineFrame.drawList.cmds.empty())
        inlineFrame.drawList.Replay(ImGui::GetBackgroundDrawList(), ImGui::GetFont(), font2, 1.0f, 1.0f);

    GhopRenderMenuAndHUD(glWidth, glHeight, inlineFrame.island, inlineFrame.gameInfo, false, 1.0f, 1.0f);

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    return orig_eglSwapBuffers(dpy, surface);
}


int (*orig_AInputQueue_getEvent)(AInputQueue *queue, AInputEvent **outEvent);
int hooked_AInputQueue_getEvent(AInputQueue *queue, AInputEvent **outEvent)
{
    static bool s_menuCapturedTouch = false;
    while (true)
    {
        int result = orig_AInputQueue_getEvent(queue, outEvent);
        if (result < 0 || *outEvent == nullptr)
            return result;

        AInputEvent *ev = *outEvent;
        bool consume = false;

        bool surfActive = GhopOverlay::g_SurfaceOverlayActive.load(std::memory_order_relaxed);
        bool inlineActive = (!surfActive && initImGui && GhopOverlay::g_UseInlineFallback.load(std::memory_order_relaxed));

        if (surfActive || inlineActive)
        {
            int32_t evType = AInputEvent_getType(ev);
            if (evType == AINPUT_EVENT_TYPE_MOTION)
            {
                int32_t action = AMotionEvent_getAction(ev);
                int32_t masked = action & AMOTION_EVENT_ACTION_MASK;
                int32_t ptrIdx = (action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
                int32_t toolType = AMotionEvent_getToolType(ev, ptrIdx);
                if (toolType == AMOTION_EVENT_TOOL_TYPE_FINGER || toolType == AMOTION_EVENT_TOOL_TYPE_UNKNOWN)
                {
                    float rawX = AMotionEvent_getRawX(ev, ptrIdx);
                    float rawY = AMotionEvent_getRawY(ev, ptrIdx);
                    int targetW = surfActive ? GhopOverlay::g_OverlayW.load(std::memory_order_relaxed) : glWidth;
                    int targetH = surfActive ? GhopOverlay::g_OverlayH.load(std::memory_order_relaxed) : glHeight;
                    float tx = (screenWidth > 0 && targetW > 0) ? (rawX * (float)targetW / (float)screenWidth) : rawX;
                    float ty = (screenHeight > 0 && targetH > 0) ? (rawY * (float)targetH / (float)screenHeight) : rawY;

                    bool inUi = GhopPointInUiBlock(tx, ty);
                    if (masked == AMOTION_EVENT_ACTION_DOWN || masked == AMOTION_EVENT_ACTION_POINTER_DOWN)
                    {
                        if (inUi)
                            s_menuCapturedTouch = true;
                    }
                    if (s_menuCapturedTouch)
                        consume = true;
                    else if (inUi && (masked == AMOTION_EVENT_ACTION_HOVER_MOVE || masked == AMOTION_EVENT_ACTION_SCROLL))
                        consume = true;

                    if (masked == AMOTION_EVENT_ACTION_UP || masked == AMOTION_EVENT_ACTION_CANCEL)
                        s_menuCapturedTouch = false;

                    if (surfActive)
                        ImGui_SetTouchEvent(action, tx, ty);
                    else
                        ImGui_ImplAndroid_HandleInputEvent(ev, {(float)screenWidth / (float)glWidth, (float)screenHeight / (float)glHeight});
                }
            }
            else if (evType == AINPUT_EVENT_TYPE_KEY)
            {
                if (surfActive)
                {
                    int32_t keyCode = AKeyEvent_getKeyCode(ev);
                    int32_t keyAction = AKeyEvent_getAction(ev);
                    int32_t meta = AKeyEvent_getMetaState(ev);
                    if (keyAction == AKEY_EVENT_ACTION_DOWN || keyAction == AKEY_EVENT_ACTION_UP)
                    {
                        unsigned int c = 0;
                        if (keyAction == AKEY_EVENT_ACTION_DOWN)
                        {
                            bool shift = ((meta & AMETA_SHIFT_ON) != 0);
                            if (keyCode >= AKEYCODE_A && keyCode <= AKEYCODE_Z)
                                c = shift ? ('A' + (keyCode - AKEYCODE_A)) : ('a' + (keyCode - AKEYCODE_A));
                            else if (keyCode >= AKEYCODE_0 && keyCode <= AKEYCODE_9)
                                c = '0' + (keyCode - AKEYCODE_0);
                            else
                            {
                                switch (keyCode)
                                {
                                    case AKEYCODE_SPACE: c = ' '; break;
                                    case AKEYCODE_PERIOD: c = '.'; break;
                                    case AKEYCODE_COMMA: c = ','; break;
                                    case AKEYCODE_MINUS: c = shift ? '_' : '-'; break;
                                    case AKEYCODE_EQUALS: c = shift ? '+' : '='; break;
                                    case AKEYCODE_PLUS: c = '+'; break;
                                    case AKEYCODE_AT: c = '@'; break;
                                    case AKEYCODE_POUND: c = '#'; break;
                                    case AKEYCODE_STAR: c = '*'; break;
                                    case AKEYCODE_SLASH: c = '/'; break;
                                    case AKEYCODE_BACKSLASH: c = '\\'; break;
                                    case AKEYCODE_SEMICOLON: c = shift ? ':' : ';'; break;
                                    case AKEYCODE_APOSTROPHE: c = '\''; break;
                                    case AKEYCODE_GRAVE: c = '`'; break;
                                    case AKEYCODE_LEFT_BRACKET: c = shift ? '{' : '['; break;
                                    case AKEYCODE_RIGHT_BRACKET: c = shift ? '}' : ']'; break;
                                    default: break;
                                }
                            }
                        }
                        ImGui_QueueKeyEvent(keyCode, keyAction, c);
                    }
                }
                else
                {
                    ImGui_ImplAndroid_HandleInputEvent(ev, {(float)screenWidth / (float)glWidth, (float)screenHeight / (float)glHeight});
                }
            }
        }

        if (consume)
        {
            AInputQueue_finishEvent(queue, ev, 1);
            *outEvent = nullptr;
            continue;
        }
        return result;
    }
}


// Fix #43: shared Flash/Corona state visible to both RunMemoryFeatures() and FlashCoronaGuard.
static float g_flashOrigMinUndilated = 0.0005f;
static float g_flashActiveMinUndilated = 0.0f; // 0 = Flash inactive

// Fix #49: original values of server-validated ECoronaClientData fields mutated by
// Instant Hit (BulletFireSpeed=1, GravityZ=3), Fast Fire (ShootInterval=6, FireTimeID=17),
// Slow Motion (TimeDilation=16, ActorTimeDilation=5), No Recoil/Spread (AnimationKick=9,
// RecoilKickADS=10, Accessories*Recoil=11-13), shared with CoronaFeatureGuard.
static UShootWeaponEntity *g_guardWeapon = nullptr;
static float g_origBulletFireSpeed = 88000.f;
static float g_origShootInterval = 0.098f;
static float g_origLaunchGravityScale = 1.f;
static float g_origMaxDamageRate = 1.f;
static UCurveFloat *g_origSpeedCurve = nullptr;
static float g_origRecoilKick = 0.f, g_origRecoilKickADS = 0.f, g_origAnimKick = 0.f;
static float g_origAccVRecoil = 1.f, g_origAccHRecoil = 1.f, g_origAccRecovery = 1.f;
static float g_origGameDevFactor = 0.f, g_origGameDevAccuracy = 0.f, g_origAccDevFactor = 1.f;
static float g_origCustomTimeDilation = 1.0f;
// Fix #49: movement fields (ECoronaClientData__MaxAcceleration=18, GravityZ=3)
static USTCharacterMovementComponent *g_guardWalkComp = nullptr;
static UCharacterMovementComponent *g_guardCharMove = nullptr;
static float g_origMaxWalkSpeed = 480.f, g_origMaxWalkSpeedCrouched = 300.f;
static float g_origMaxAccel = 2048.f, g_origWalkCurveScale = 1.f;
static float g_origGravityScale = 1.0f;
static float g_origSwitchWeaponSpeedScale = 1.0f; // ECoronaClientData__SwitchWeaponSpeedScale=8
// Fix #51/#52: stock values for FastParachute server-tolerance fields and ServerFixStucks capsule heights
struct FParaStock {
    float Fall, AccelFall, MaxFreeFall, AccelFwd, MaxFwdExtra,
          OpenAccelFall, OpenMaxFreeFall, OpenAccelFwd, OpenMaxFwd,
          OpenMaxFwdExtra, AllowMaxDistSq, MaxZAllow;
};
static UCharacterParachuteComponent *g_guardParachute = nullptr;
static FParaStock g_paraStock{};
static float g_origStandHalfHeight = 0.f, g_origCrouchHalfHeight = 0.f;
// Fix #50: true only during the firing window, else stock weapon fields are live
static bool g_weaponWindowActive = false;
// Fix #58: true when InstantHit/FastShoot are auto-suppressed on precision weapons
static std::atomic<bool> g_weaponSafeSuppressed{false};
static std::atomic<double> g_SpeedSyncCooldownUntil{0.0};

// Runs on UE4 GameThread from ProcessEventModule (ReceiveDrawHUD) so UObjects cannot be GC'd mid-tick
void RunMemoryFeatures()
{
    if (!CheckAccess || CheckAccess2 != 1)
        return;

    // Fix #57: 10s auto-cooldown after a server ClientAdjustPosition correction
    // suspends risky mutations (all have clean restore branches) and resumes safely.
    const bool riskCooling = SafeMode || (RiskCooldown &&
        (GhopOverlay::GetMonotonicSeconds() < g_SpeedSyncCooldownUntil.load(std::memory_order_relaxed)));

    if (isObjectInvalid(g_PlayerController) || isObjectInvalid(g_PlayerCharacter) ||
        !g_PlayerController->IsA(ASTExtraPlayerController::StaticClass()) ||
        !g_PlayerCharacter->IsA(ASTExtraPlayerCharacter::StaticClass()))
        return;

    static long long s_lastSlowScanMs = 0;
    long long nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();

    // Move PartHitComponent 360 collision angle bypass onto GameThread (safe against GC/races)
    static UPartHitComponent *s_cachedPartHitComp = nullptr;
    static std::vector<float> s_origHitAngles;
    static bool s_bypassFovWasOn = false;
    if (!isObjectInvalid(g_PlayerCharacter->PartHitComponent))
    {
        auto &angles = g_PlayerCharacter->PartHitComponent->ConfigCollisionDistSqAngles;
        if (s_cachedPartHitComp != g_PlayerCharacter->PartHitComponent)
        {
            s_cachedPartHitComp = g_PlayerCharacter->PartHitComponent;
            s_origHitAngles.clear();
            if (angles.Num() > 0 && Tools::IsPtrValid(&angles[0]))
            {
                for (int j = 0; j < angles.Num(); j++)
                    s_origHitAngles.push_back(angles[j].Angle);
            }
        }
        if (Allow360())
        {
            s_bypassFovWasOn = true;
            if (angles.Num() > 0 && Tools::IsPtrValid(&angles[0]))
            {
                for (int j = 0; j < angles.Num(); j++)
                    angles[j].Angle = 180.0f;
            }
        }
        else if (s_bypassFovWasOn)
        {
            s_bypassFovWasOn = false;
            if (angles.Num() > 0 && Tools::IsPtrValid(&angles[0]))
            {
                for (int j = 0; j < angles.Num() && j < (int)s_origHitAngles.size(); j++)
                    angles[j].Angle = s_origHitAngles[j];
            }
        }
    }

    // Resolve any pending enemy Helmet / Armor skin IDs safely on GameThread
    {
        std::vector<int> pendingHelms, pendingArmors;
        {
            std::lock_guard<std::mutex> lock(GhopOverlay::g_EquipMutex);
            for (int id : GhopOverlay::g_PendingHelmIds)
            {
                pendingHelms.push_back(id);
                if (pendingHelms.size() >= 12) break;
            }
            for (int id : pendingHelms) GhopOverlay::g_PendingHelmIds.erase(id);
            for (int id : GhopOverlay::g_PendingArmorIds)
            {
                pendingArmors.push_back(id);
                if (pendingArmors.size() >= 12) break;
            }
            for (int id : pendingArmors) GhopOverlay::g_PendingArmorIds.erase(id);
        }
        if (!pendingHelms.empty())
        {
            static UFunction *helmFn = UObject::FindObject<UFunction>("Function ShadowTrackerExtra.BackpackUtils.GetEquipmentHelmetLevel");
            std::unordered_map<int, int> resolved;
            for (int id : pendingHelms)
                resolved[id] = helmFn ? UBackpackUtils::GetEquipmentHelmetLevel(id) : 0;
            std::lock_guard<std::mutex> lock(GhopOverlay::g_EquipMutex);
            for (const auto &kv : resolved)
                GhopOverlay::g_HelmLvCache[kv.first] = kv.second;
        }
        if (!pendingArmors.empty())
        {
            static UFunction *armorFn = UObject::FindObject<UFunction>("Function ShadowTrackerExtra.BackpackUtils.GetEquipmentArmorLevel");
            std::unordered_map<int, int> resolved;
            for (int id : pendingArmors)
                resolved[id] = armorFn ? UBackpackUtils::GetEquipmentArmorLevel(id) : 0;
            std::lock_guard<std::mutex> lock(GhopOverlay::g_EquipMutex);
            for (const auto &kv : resolved)
                GhopOverlay::g_ArmorLvCache[kv.first] = kv.second;
        }
    }

    // Safe Guarded Auto-Heal (behind cover / non-firing / non-driving / 7.5s cooldown)
    if (AutoHeal && !g_PlayerCharacter->bDead && g_PlayerCharacter->Health > 0.f &&
        g_PlayerCharacter->Health < (float)AutoHealThreshold)
    {
        static double s_lastHealAttemptSec = 0.0;
        double nowHealSec = GhopOverlay::GetMonotonicSeconds();
        if (nowHealSec - s_lastHealAttemptSec >= 7.5 &&
            !g_PlayerCharacter->bIsWeaponFiring && !g_PlayerCharacter->bIsGunADS &&
            isObjectInvalid(g_PlayerCharacter->CurrentVehicle) &&
            (!Tools::IsPtrValid(g_PlayerCharacter->CharacterMovement) || !g_PlayerCharacter->CharacterMovement->IsFalling()))
        {
            FVector vel = g_PlayerCharacter->GetVelocity();
            float speed2D = sqrtf(vel.X * vel.X + vel.Y * vel.Y);
            if (speed2D < 140.0f && Tools::IsPtrValid(g_PlayerController->BackpackComponent))
            {
                static UFunction *cntFn = UObject::FindObject<UFunction>("Function ShadowTrackerExtra.BackpackUtils.GetItemCountByResID");
                static UFunction *useFn = UObject::FindObject<UFunction>("Function ShadowTrackerExtra.STExtraPlayerController.UseItem");
                if (cntFn && useFn)
                {
                    int chosenMed = 0;
                    if (g_PlayerCharacter->Health < 25.0f &&
                        UBackpackUtils::GetItemCountByResID(g_PlayerController->BackpackComponent, 601006) > 0)
                        chosenMed = 601006; // Med Kit
                    else if (UBackpackUtils::GetItemCountByResID(g_PlayerController->BackpackComponent, 601005) > 0)
                        chosenMed = 601005; // First Aid Kit
                    else if (UBackpackUtils::GetItemCountByResID(g_PlayerController->BackpackComponent, 601004) > 0)
                        chosenMed = 601004; // Bandage

                    if (chosenMed != 0)
                    {
                        s_lastHealAttemptSec = nowHealSec;
                        g_PlayerController->UseItem(chosenMed);
                        GhopDebug::log(1, "AutoHeal: applied item %d at HP %.0f", chosenMed, g_PlayerCharacter->Health);
                    }
                }
            }
        }
    }

    if (AimEnable && AimMode == 4 && (g_PlayerCharacter->bIsWeaponFiring || g_PlayerCharacter->bIsGunADS) &&
        Tools::IsPtrValid(g_PlayerController->PlayerCameraManager))
    {
        static double s_lastNaturalCamSec = 0.0;
        static double s_sprayDurationSec = 0.0;
        static double s_switchGraceUntilSec = 0.0;
        static ASTExtraPlayerCharacter *s_lockedCamTarget = nullptr;

        double nowCamSec = GhopOverlay::GetMonotonicSeconds();
        float dtCam = (s_lastNaturalCamSec > 0.0) ? (float)std::max(0.002, std::min(0.05, nowCamSec - s_lastNaturalCamSec)) : 0.016f;
        s_lastNaturalCamSec = nowCamSec;

        if (g_PlayerCharacter->bIsWeaponFiring)
            s_sprayDurationSec += dtCam;
        else
            s_sprayDurationSec = 0.0;

        auto WeaponMgr = g_PlayerCharacter->WeaponManagerComponent;
        if (Tools::IsPtrValid(WeaponMgr))
        {
            auto slot = WeaponMgr->GetCurrentUsingPropSlot();
            if ((int)slot.GetValue() >= 1 && (int)slot.GetValue() <= 3)
            {
                auto CurrentWeapon = (ASTExtraShootWeapon *)WeaponMgr->CurrentWeaponReplicated;
                if (!isObjectInvalid(CurrentWeapon))
                {
                    FRotator current = g_PlayerController->ControlRotation;
                    auto normalizeAng = [](float a) -> float {
                        while (a > 180.f) a -= 360.f;
                        while (a < -180.f) a += 360.f;
                        return a;
                    };
                    current.Pitch = normalizeAng(current.Pitch);
                    current.Yaw = normalizeAng(current.Yaw);

                    FVector camLoc = g_PlayerController->PlayerCameraManager->CameraCache.POV.Location;
                    float BulletFireSpeed = CurrentWeapon->GetBulletFireSpeedFromEntity();
                    if (BulletFireSpeed <= 100.f) BulletFireSpeed = 88000.f;

                    float fovConeDeg = Allow360() ? 42.0f : std::max(4.0f, CameraAimFov);
                    if (g_PlayerCharacter->bIsGunADS && !Allow360())
                        fovConeDeg *= 0.80f;

                    auto computeNaturalPos = [&](ASTExtraPlayerCharacter *tgt, FVector &outPos) -> bool {
                        if (isObjectInvalid(tgt)) return false;
                        float distCm = g_PlayerCharacter->GetDistanceTo(tgt);
                        const char *boneName = "Head";
                        float extraZ = (float)MethodAimPostitionZ;

                        if (CameraAimBoneMode == 1)
                        {
                            boneName = "spine_03";
                            extraZ += 4.0f;
                        }
                        else if (CameraAimBoneMode == 0)
                        {
                            if (s_sprayDurationSec > 0.42 || distCm > 5500.0f)
                            {
                                boneName = "spine_03";
                                extraZ += 5.0f;
                            }
                            else if (s_sprayDurationSec > 0.14 || distCm > 2400.0f)
                            {
                                boneName = "neck_01";
                            }
                            else
                            {
                                boneName = "Head";
                            }
                        }

                        outPos = tgt->GetBonePos(boneName, {});
                        if (!IsValidVector(outPos) || (outPos.X == 0.f && outPos.Y == 0.f && outPos.Z == 0.f))
                        {
                            outPos = tgt->GetBonePos("neck_01", {});
                            if (!IsValidVector(outPos) || (outPos.X == 0.f && outPos.Y == 0.f && outPos.Z == 0.f))
                            {
                                if (!Tools::IsPtrValid(tgt->RootComponent)) return false;
                                outPos = tgt->K2_GetActorLocation() + FVector{0.f, 0.f, 52.f};
                            }
                        }

                        outPos.Z += extraZ;
                        ASTExtraVehicleBase *veh = tgt->CurrentVehicle;
                        FVector tgtVel = !isObjectInvalid(veh) ? veh->ReplicatedMovement.LinearVelocity : tgt->GetVelocity();
                        float tFlight = distCm / BulletFireSpeed;
                        outPos = AddVectors(outPos, MultiplyVectorFloat(tgtVel, tFlight));
                        if (distCm > 4500.0f)
                            outPos.Z += 0.5f * 980.0f * tFlight * tFlight * 0.45f;
                        return true;
                    };

                    if (!isObjectInvalid(s_lockedCamTarget))
                    {
                        bool deadOrInv = (s_lockedCamTarget->bDead || s_lockedCamTarget->IsInvincible ||
                                          (IgnoreKnocked && s_lockedCamTarget->Health <= 0.f));
                        if (deadOrInv)
                        {
                            s_lockedCamTarget = nullptr;
                            s_switchGraceUntilSec = nowCamSec + 0.14;
                        }
                    }

                    ASTExtraPlayerCharacter *bestTgt = nullptr;
                    if (nowCamSec >= s_switchGraceUntilSec)
                    {
                        float bestAngScore = fovConeDeg;
                        for (auto Actor : GetFrameActors())
                        {
                            if (isObjectInvalid(Actor) || !Actor->IsA(ASTExtraPlayerCharacter::StaticClass()))
                                continue;
                            auto *cand = static_cast<ASTExtraPlayerCharacter *>(Actor);
                            if (cand == g_PlayerCharacter || cand->TeamID == g_PlayerCharacter->TeamID ||
                                !Tools::IsPtrValid(cand->RootComponent) || cand->bDead || cand->IsInvincible)
                                continue;
                            if (!TargetTrainingDummies && cand->PlayerName.ToString() == "ModelTarget")
                                continue;
                            if (IgnoreBot && cand->bEnsure)
                                continue;
                            if (IgnoreKnocked && cand->Health <= 0.0f)
                                continue;

                            FVector pos{};
                            if (!computeNaturalPos(cand, pos))
                                continue;
                            FVector dir = pos - camLoc;
                            if ((dir.X * dir.X + dir.Y * dir.Y + dir.Z * dir.Z) < 1.0f)
                                continue;
                            FRotator des = MakeRotFromX(dir);
                            float dp = normalizeAng(des.Pitch - current.Pitch);
                            float dy = normalizeAng(des.Yaw - current.Yaw);
                            float ang = sqrtf(dp * dp + dy * dy);
                            float score = (cand == s_lockedCamTarget) ? (ang * 0.80f) : ang;
                            if (score > fovConeDeg)
                                continue;

                            if (VisCheck && !g_PlayerController->LineOfSightTo(cand, camLoc, true))
                                continue;
                            if (!FixFakeDamage || VisCheck || AutoSilentGodView || g_PlayerController->LineOfSightTo(cand, camLoc, true))
                            {
                                if (score < bestAngScore)
                                {
                                    bestAngScore = score;
                                    bestTgt = cand;
                                }
                            }
                        }
                    }

                    if (!isObjectInvalid(bestTgt))
                    {
                        s_lockedCamTarget = bestTgt;
                        FVector targetAimPos{};
                        if (computeNaturalPos(bestTgt, targetAimPos))
                        {
                            FVector dir = targetAimPos - camLoc;
                            if ((dir.X * dir.X + dir.Y * dir.Y + dir.Z * dir.Z) > 0.0001f)
                            {
                                FRotator desired = MakeRotFromX(dir);
                                float dPitch = normalizeAng(desired.Pitch - current.Pitch);
                                float dYaw = normalizeAng(desired.Yaw - current.Yaw);
                                float angErr = sqrtf(dPitch * dPitch + dYaw * dYaw);

                                float smoothVal = std::max(1.5f, CameraAimSmooth);
                                float rate = 24.0f / smoothVal;
                                float gain = 1.0f - expf(-rate * dtCam);
                                if (angErr < 2.8f)
                                    gain *= (0.55f + 0.45f * (angErr / 2.8f));

                                float stepPitch = 0.0f, stepYaw = 0.0f;
                                if (angErr > 0.18f)
                                {
                                    stepPitch = dPitch * gain;
                                    stepYaw = dYaw * gain;
                                    float stepMag = sqrtf(stepPitch * stepPitch + stepYaw * stepYaw);
                                    float maxStep = (380.0f / smoothVal) * dtCam;
                                    if (stepMag > maxStep && stepMag > 0.0001f)
                                    {
                                        float cap = maxStep / stepMag;
                                        stepPitch *= cap;
                                        stepYaw *= cap;
                                    }
                                }
                                else if (g_PlayerCharacter->bIsWeaponFiring)
                                {
                                    stepPitch = sinf((float)nowCamSec * 7.3f) * 0.035f;
                                    stepYaw   = cosf((float)nowCamSec * 5.9f) * 0.035f;
                                }

                                FRotator out{};
                                out.Pitch = std::max(-75.f, std::min(75.f, current.Pitch + stepPitch));
                                out.Yaw = normalizeAng(current.Yaw + stepYaw);
                                out.Roll = 0.f;
                                g_PlayerController->ControlRotation = out;
                            }
                        }
                    }
                    else
                    {
                        s_lockedCamTarget = nullptr;
                    }
                }
            }
        }
    }

    if ((AimEnable && (AimMode == 1 || AimMode == 2 || AimMode == 3)) || FixFakeDamage)
    {
        auto WeaponManagerComponent = g_PlayerCharacter->WeaponManagerComponent;
        if (Tools::IsPtrValid(WeaponManagerComponent))
        {
            auto CurrentWeaponReplicated = static_cast<ASTExtraShootWeapon *>(WeaponManagerComponent->CurrentWeaponReplicated);
            if (!isObjectInvalid(CurrentWeaponReplicated))
            {
                auto WeaponSlot = CurrentWeaponReplicated->GetWeaponSlot();
                if (WeaponSlot == ESurviveWeaponPropSlot::SWPS_MainShootWeapon1 ||
                    WeaponSlot == ESurviveWeaponPropSlot::SWPS_MainShootWeapon2 ||
                    WeaponSlot == ESurviveWeaponPropSlot::SWPS_SubShootWeapon)
                {
                    auto ShootWeaponComponent = CurrentWeaponReplicated->ShootWeaponComponent;
                    if (!isObjectInvalid(ShootWeaponComponent))
                    {
                        auto ShootWeaponEntityComp = CurrentWeaponReplicated->ShootWeaponEntityComp;

                        ShootWeaponComponent->bSkipVerifyShootIDValidity = true;
                        ShootWeaponComponent->bSkipVerifyStartFire = true;
                        ShootWeaponComponent->bChangeShootStartWhenReversedDir = false;
                        ShootWeaponComponent->bShootIDNotMatchReportKillflow = false;
                        ShootWeaponComponent->bJumpInitClipIDAndShootID = true;
                        ShootWeaponComponent->bUseMuzzleRotWhenHandFolder = false;

                        // Ensure shoot hook VTable[174] is also attached on 4.7.0 if distinct from inline ShootBulletInner_Offset
                        void **VTable = *reinterpret_cast<void ***>(ShootWeaponComponent);
                        if (Tools::IsPtrValid(VTable) && Tools::IsPtrValid(&VTable[174]))
                        {
                            uintptr_t entry = reinterpret_cast<uintptr_t>(VTable[174]);
                            if (entry != reinterpret_cast<uintptr_t>(hShootBulletInner_VTable) &&
                                entry != reinterpret_cast<uintptr_t>(hShootBulletInner) &&
                                entry != (UE4 + ShootBulletInner_Offset) &&
                                UE4 && entry >= UE4 && entry < (UE4 + 0x20000000UL))
                            {
                                oShootBulletInner_VTable = reinterpret_cast<decltype(oShootBulletInner_VTable)>(entry);
                                size_t pageSize = 4096;
                                uintptr_t slotAddr = reinterpret_cast<uintptr_t>(&VTable[174]);
                                uintptr_t pageStart = slotAddr & ~(pageSize - 1);
                                mprotect(reinterpret_cast<void *>(pageStart), pageSize, PROT_READ | PROT_WRITE);
                                VTable[174] = reinterpret_cast<void *>(hShootBulletInner_VTable);
                                GhopDebug::g_shoot_vtable_ok.store(true, std::memory_order_relaxed);
                                __android_log_print(ANDROID_LOG_INFO, "GhopGhop", "Armed ShootWeapon VTable[174] hook (orig=0x%lx)", (unsigned long)(entry - UE4));
                                GhopDebug::log(1, "Armed ShootWeapon VTable[174] (orig=0x%lx)", (unsigned long)(entry - UE4));
                            }
                        }

                        if (!isObjectInvalid(ShootWeaponEntityComp))
                        {
                            if (!isObjectInvalid(ShootWeaponComponent->OwnerShootWeapon) &&
                                !isObjectInvalid(ShootWeaponComponent->OwnerShootWeapon->CachedBulletTrackComponent))
                            {
                                ShootWeaponComponent->OwnerShootWeapon->CachedBulletTrackComponent->SetUseTss(false);
                            }
                        }

                        CurrentWeaponReplicated->ShootMode = EShootWeaponShootMode::SWST_TraceTarget;
                        auto NormalProjectileComponent = CurrentWeaponReplicated->NormalProjectileComponent;
                        if (!isObjectInvalid(NormalProjectileComponent))
                        {
                            auto &VerifyConfig = NormalProjectileComponent->VerifyConfig;
                            VerifyConfig.bVerifyBlockVerify = false;
                            VerifyConfig.bVerifyBulletScDiff = false;
                            VerifyConfig.bVerifyImpactPointDiff = false;
                            VerifyConfig.bVerifyShootDir2D = false;
                            VerifyConfig.bVerifyWeaponFireInfoTimeForcePunish = false;
                            VerifyConfig.bVerifyClientFlySpeed = false;
                            VerifyConfig.bVerifyLauchTimeWithServer = false;
                            VerifyConfig.bVerifyMuzzleBlockTail = false;
                            VerifyConfig.bVerifyBulletPosReverseDirBlock = false;
                            VerifyConfig.MaxShootPointTolerateDistanceOffset = FLT_MAX;
                            VerifyConfig.MaxShootPointTolerateDistanceOffsetVehicle = FLT_MAX;
                            VerifyConfig.MaxImpactPointTolerateDistanceOffset = FLT_MAX;
                            VerifyConfig.BlockVerifyImpactNormalOffset = FLT_MAX;
                            VerifyConfig.MaxDiffServerClient = FLT_MAX;
                            VerifyConfig.ShortDirReverseDistance = FLT_MAX;
                            VerifyConfig.TolerateBulletDirOffsetSquared = FLT_MAX;
                            VerifyConfig.VerifyWeaponFireInfoTimeTorelate = FLT_MAX;
                            VerifyConfig.ClientServerFlyTimeTorelate = FLT_MAX;
                            VerifyConfig.VerifyTailExtend = FLT_MAX;
                        }
                    }
                }
            }
        }
    }

    // Per-weapon original value cache so switching guns or toggling OFF restores exact stock values
    static UShootWeaponEntity *s_cachedWeaponEntity = nullptr;
    static float s_origShootInterval = 0.098f;
    static float s_origBulletFireSpeed = 88000.f;
    static UCurveFloat *s_origSpeedCurve = nullptr;
    static float s_origLaunchGravityScale = 1.f;
    static float s_origMaxDamageRate = 1.f;
    static float s_origWeaponAimInTime = 1.f;
    static float s_origWeaponAimFov = 70.f;
    static float s_origGameDevFactor = 3.36f;
    static float s_origGameDevAccuracy = 0.f;
    static float s_origAccDevFactor = 1.f;
    static float s_origVehDevAngle = 0.f;
    static float s_origCrossInitSize = 0.f;
    static float s_origCrossBurstSpeed = 0.f;
    static float s_origCrossBurstIncSpeed = 0.f;
    static float s_origSgCenterPerc = 0.f;
    static float s_origSgVertSpread = 0.f;
    static float s_origSgHorizSpread = 0.f;
    static float s_origRecoilKick = 0.f;
    static float s_origRecoilKickADS = 0.f;
    static float s_origAnimKick = 0.f;
    static float s_origAccVRecoil = 1.f;
    static float s_origAccHRecoil = 1.f;
    static float s_origAccRecovery = 1.f;
    static FSRecoilInfo s_origRecoilInfo{};
    static FSDeviation s_origDevInfo{};
    static bool s_noRecoilWasOn = false;
    static bool s_noSpreadWasOn = false;
    static bool s_smallCrossWasOn = false;
    static bool s_fastShootWasOn = false;
    static bool s_fastScopeWasOn = false;
    static bool s_scopeAimFovWasOn = false;
    static bool s_instantHitWasOn = false;

    g_weaponWindowActive = false; // Fix #50: recomputed each frame from live fire state
    g_weaponSafeSuppressed.store(false, std::memory_order_relaxed);
    auto WeaponManagerComponent = g_PlayerCharacter->WeaponManagerComponent;
    if (Tools::IsPtrValid(WeaponManagerComponent))
    {
        auto Slot = WeaponManagerComponent->GetCurrentUsingPropSlot();
        if ((int)Slot.GetValue() >= 1 && (int)Slot.GetValue() <= 3)
        {
            auto CurrentWeaponReplicated = (ASTExtraShootWeapon *)WeaponManagerComponent->CurrentWeaponReplicated;
            if (!isObjectInvalid(CurrentWeaponReplicated))
            {
                auto ShootWeaponEntityComp = CurrentWeaponReplicated->ShootWeaponEntityComp;

                static bool s_weaponSizeWasOn = false;
                if (Tools::IsPtrValid(CurrentWeaponReplicated->RootComponent))
                {
                    if (WeaponSize)
                    {
                        s_weaponSizeWasOn = true;
                        CurrentWeaponReplicated->RootComponent->RelativeScale3D = {WeaponSizeValue, WeaponSizeValue, WeaponSizeValue};
                    }
                    else if (s_weaponSizeWasOn)
                    {
                        s_weaponSizeWasOn = false;
                        CurrentWeaponReplicated->RootComponent->RelativeScale3D = {1.f, 1.f, 1.f};
                    }
                }

                if (!isObjectInvalid(ShootWeaponEntityComp))
                {
                    if (s_cachedWeaponEntity != ShootWeaponEntityComp)
                    {
                        s_cachedWeaponEntity = ShootWeaponEntityComp;
                        s_origShootInterval = ShootWeaponEntityComp->ShootInterval;
                        s_origBulletFireSpeed = ShootWeaponEntityComp->BulletFireSpeed;
                        s_origSpeedCurve = ShootWeaponEntityComp->BulletFireSpeedDistanceCurve;
                        s_origLaunchGravityScale = ShootWeaponEntityComp->LaunchGravityScale;
                        s_origMaxDamageRate = ShootWeaponEntityComp->MaxDamageRate;
                        s_origWeaponAimInTime = ShootWeaponEntityComp->WeaponAimInTime;
                        s_origWeaponAimFov = ShootWeaponEntityComp->WeaponAimFOV;
                        s_origGameDevFactor = ShootWeaponEntityComp->GameDeviationFactor;
                        s_origGameDevAccuracy = ShootWeaponEntityComp->GameDeviationAccuracy;
                        s_origAccDevFactor = ShootWeaponEntityComp->AccessoriesDeviationFactor;
                        s_origVehDevAngle = ShootWeaponEntityComp->VehicleWeaponDeviationAngle;
                        s_origCrossInitSize = ShootWeaponEntityComp->CrossHairInitialSize;
                        s_origCrossBurstSpeed = ShootWeaponEntityComp->CrossHairBurstSpeed;
                        s_origCrossBurstIncSpeed = ShootWeaponEntityComp->CrossHairBurstIncreaseSpeed;
                        s_origSgCenterPerc = ShootWeaponEntityComp->ShotGunCenterPerc;
                        s_origSgVertSpread = ShootWeaponEntityComp->ShotGunVerticalSpread;
                        s_origSgHorizSpread = ShootWeaponEntityComp->ShotGunHorizontalSpread;
                        s_origRecoilKick = ShootWeaponEntityComp->RecoilKick;
                        s_origRecoilKickADS = ShootWeaponEntityComp->RecoilKickADS;
                        s_origAnimKick = ShootWeaponEntityComp->AnimationKick;
                        s_origAccVRecoil = ShootWeaponEntityComp->AccessoriesVRecoilFactor;
                        s_origAccHRecoil = ShootWeaponEntityComp->AccessoriesHRecoilFactor;
                        s_origAccRecovery = ShootWeaponEntityComp->AccessoriesRecoveryFactor;
                        s_origRecoilInfo = ShootWeaponEntityComp->RecoilInfo;
                        s_origDevInfo = ShootWeaponEntityComp->DeviationInfo;
                        // Fix #49: mirror stock values for CoronaFeatureGuard
                        g_guardWeapon = ShootWeaponEntityComp;
                        g_origBulletFireSpeed = s_origBulletFireSpeed;
                        g_origShootInterval = s_origShootInterval;
                        g_origLaunchGravityScale = s_origLaunchGravityScale;
                        g_origMaxDamageRate = s_origMaxDamageRate;
                        g_origSpeedCurve = s_origSpeedCurve;
                        g_origRecoilKick = s_origRecoilKick;
                        g_origRecoilKickADS = s_origRecoilKickADS;
                        g_origAnimKick = s_origAnimKick;
                        g_origAccVRecoil = s_origAccVRecoil;
                        g_origAccHRecoil = s_origAccHRecoil;
                        g_origAccRecovery = s_origAccRecovery;
                        g_origGameDevFactor = s_origGameDevFactor;
                        g_origGameDevAccuracy = s_origGameDevAccuracy;
                        g_origAccDevFactor = s_origAccDevFactor;
                    }
                    // Fix #50: firing-window gating for ECoronaClientData weapon fields.
                    // bIsPressingFireBtn is locally predicted (opens BEFORE first shot);
                    // bIsWeaponFiring is server-replicated (covers continuous fire);
                    // 90ms tail covers fire-rate timers and bullet spawn. Outside this
                    // window, stock values are live so native Corona sampling (which
                    // reads live fields via UFuzzyObject::GetFloatValueByName outside
                    // ProcessEvent) also sees clean client data. No feature is disabled.
                    static double s_lastWeaponWindowSec = -1000.0;
                    double nowWeaponSec = GhopOverlay::GetMonotonicSeconds();
                    bool fireInput = (!isObjectInvalid(g_PlayerController) && g_PlayerController->bIsPressingFireBtn);
                    bool netFiring = g_PlayerCharacter->bIsWeaponFiring;
                    if (fireInput || netFiring) s_lastWeaponWindowSec = nowWeaponSec;
                    bool weaponWindow = !riskCooling && (fireInput || netFiring || (nowWeaponSec - s_lastWeaponWindowSec) < 0.09);
                    g_weaponWindowActive = weaponWindow;
                    // Fix #58: Per-Weapon Safe Profile — slow-fire precision weapons
                    // (stock ShootInterval >= 0.60s: bolt/sniper/DMR) have strict
                    // BulletFireSpeed/ShootInterval verification, so auto-suppress
                    // InstantHit & FastShoot on them while keeping NoRecoil/NoSpread.
                    bool allowAggressive = !WeaponSafeProfile || s_origShootInterval < 0.60f;
                    g_weaponSafeSuppressed.store((InstantHit || FastShoot) && !allowAggressive, std::memory_order_relaxed);

                    // Do not mutate ShootWeaponEntityComp->BulletTrackDistanceFix (triggers server "Stop Session, reason:7").
                    // FixFakeDamage is safely enforced via VerifyConfig + pre-shot LineOfSightTo validation.

                    if (NoRecoil && weaponWindow)
                    {
                        s_noRecoilWasOn = true;
                        ShootWeaponEntityComp->VehicleWeaponDeviationAngle = 0.0f;
                        ShootWeaponEntityComp->AccessoriesDeviationFactor = 0.0f;
                        ShootWeaponEntityComp->RecoilKick = 0.0f;
                        ShootWeaponEntityComp->RecoilKickADS = 0.0f;
                        ShootWeaponEntityComp->AnimationKick = 0.0f;
                        ShootWeaponEntityComp->GameDeviationAccuracy = 0.0f;
                        ShootWeaponEntityComp->ShotGunCenterPerc = 0.0f;
                        ShootWeaponEntityComp->ShotGunVerticalSpread = 0.0f;
                        ShootWeaponEntityComp->ShotGunHorizontalSpread = 0.0f;
                        ShootWeaponEntityComp->AccessoriesVRecoilFactor = 0.0f;
                        ShootWeaponEntityComp->AccessoriesHRecoilFactor = 0.0f;
                        ShootWeaponEntityComp->AccessoriesRecoveryFactor = 0.0f;
                        ShootWeaponEntityComp->RecoilInfo.RecoilValueClimb = 0.0f;
                        ShootWeaponEntityComp->RecoilInfo.RecoilValueFail = 0.0f;
                        ShootWeaponEntityComp->RecoilInfo.VerticalRecoilVariation = 0.0f;
                        ShootWeaponEntityComp->RecoilInfo.VerticalRecoilMin = 0.0f;
                        ShootWeaponEntityComp->RecoilInfo.VerticalRecoilMax = 0.0f;
                        ShootWeaponEntityComp->RecoilInfo.LeftMax = 0.0f;
                        ShootWeaponEntityComp->RecoilInfo.RightMax = 0.0f;
                        ShootWeaponEntityComp->RecoilInfo.RecoilModifierStand = 0.0f;
                        ShootWeaponEntityComp->RecoilInfo.RecoilModifierCrouch = 0.0f;
                        ShootWeaponEntityComp->RecoilInfo.RecoilModifierProne = 0.0f;
                    }
                    else if (s_noRecoilWasOn)
                    {
                        s_noRecoilWasOn = false;
                        ShootWeaponEntityComp->RecoilKick = s_origRecoilKick;
                        ShootWeaponEntityComp->RecoilKickADS = s_origRecoilKickADS;
                        ShootWeaponEntityComp->AnimationKick = s_origAnimKick;
                        ShootWeaponEntityComp->AccessoriesVRecoilFactor = s_origAccVRecoil;
                        ShootWeaponEntityComp->AccessoriesHRecoilFactor = s_origAccHRecoil;
                        ShootWeaponEntityComp->AccessoriesRecoveryFactor = s_origAccRecovery;
                        ShootWeaponEntityComp->RecoilInfo = s_origRecoilInfo;
                        if (!(NoSpread && weaponWindow))
                        {
                            ShootWeaponEntityComp->VehicleWeaponDeviationAngle = s_origVehDevAngle;
                            ShootWeaponEntityComp->AccessoriesDeviationFactor = s_origAccDevFactor;
                            ShootWeaponEntityComp->GameDeviationAccuracy = s_origGameDevAccuracy;
                            ShootWeaponEntityComp->ShotGunCenterPerc = s_origSgCenterPerc;
                            ShootWeaponEntityComp->ShotGunVerticalSpread = s_origSgVertSpread;
                            ShootWeaponEntityComp->ShotGunHorizontalSpread = s_origSgHorizSpread;
                        }
                    }

                    if (NoSpread && weaponWindow)
                    {
                        s_noSpreadWasOn = true;
                        ShootWeaponEntityComp->GameDeviationFactor = 0.0f;
                        ShootWeaponEntityComp->GameDeviationAccuracy = 0.0f;
                        ShootWeaponEntityComp->AccessoriesDeviationFactor = 0.0f;
                        ShootWeaponEntityComp->VehicleWeaponDeviationAngle = 0.0f;
                        ShootWeaponEntityComp->ShotGunCenterPerc = 0.0f;
                        ShootWeaponEntityComp->ShotGunVerticalSpread = 0.0f;
                        ShootWeaponEntityComp->ShotGunHorizontalSpread = 0.0f;
                        ShootWeaponEntityComp->DeviationInfo.DeviationBase = 0.0f;
                        ShootWeaponEntityComp->DeviationInfo.DeviationRecoilGain = 0.0f;
                        ShootWeaponEntityComp->DeviationInfo.DeviationMax = 0.0f;
                        ShootWeaponEntityComp->DeviationInfo.DeviationBaseADS = 0.0f;
                        ShootWeaponEntityComp->DeviationInfo.DeviationRecoilGainADS = 0.0f;
                    }
                    else if (s_noSpreadWasOn)
                    {
                        s_noSpreadWasOn = false;
                        ShootWeaponEntityComp->GameDeviationFactor = s_origGameDevFactor;
                        ShootWeaponEntityComp->DeviationInfo = s_origDevInfo;
                        if (!(NoRecoil && weaponWindow))
                        {
                            ShootWeaponEntityComp->GameDeviationAccuracy = s_origGameDevAccuracy;
                            ShootWeaponEntityComp->AccessoriesDeviationFactor = s_origAccDevFactor;
                            ShootWeaponEntityComp->VehicleWeaponDeviationAngle = s_origVehDevAngle;
                            ShootWeaponEntityComp->ShotGunCenterPerc = s_origSgCenterPerc;
                            ShootWeaponEntityComp->ShotGunVerticalSpread = s_origSgVertSpread;
                            ShootWeaponEntityComp->ShotGunHorizontalSpread = s_origSgHorizSpread;
                        }
                    }

                    if (SmallCrosshair)
                    {
                        s_smallCrossWasOn = true;
                        ShootWeaponEntityComp->CrossHairInitialSize = 0.0f;
                        ShootWeaponEntityComp->CrossHairBurstSpeed = 0.0f;
                        ShootWeaponEntityComp->CrossHairBurstIncreaseSpeed = 0.0f;
                    }
                    else if (s_smallCrossWasOn)
                    {
                        s_smallCrossWasOn = false;
                        ShootWeaponEntityComp->CrossHairInitialSize = s_origCrossInitSize;
                        ShootWeaponEntityComp->CrossHairBurstSpeed = s_origCrossBurstSpeed;
                        ShootWeaponEntityComp->CrossHairBurstIncreaseSpeed = s_origCrossBurstIncSpeed;
                    }

                    if (FastShoot && weaponWindow && allowAggressive)
                    {
                        s_fastShootWasOn = true;
                        float factor = 1.0f - (float)FastShootValue / 105.0f;
                        if (factor < 0.05f) factor = 0.05f;
                        float newInterval = s_origShootInterval * factor;
                        if (newInterval < 0.004f) newInterval = 0.004f;
                        ShootWeaponEntityComp->ShootInterval = newInterval;
                    }
                    else if (s_fastShootWasOn)
                    {
                        s_fastShootWasOn = false;
                        ShootWeaponEntityComp->ShootInterval = s_origShootInterval;
                    }

                    if (FastScope)
                    {
                        s_fastScopeWasOn = true;
                        ShootWeaponEntityComp->WeaponAimInTime = 0.01f;
                    }
                    else if (s_fastScopeWasOn)
                    {
                        s_fastScopeWasOn = false;
                        ShootWeaponEntityComp->WeaponAimInTime = s_origWeaponAimInTime;
                    }

                    if (ScopeFov)
                    {
                        s_scopeAimFovWasOn = true;
                        ShootWeaponEntityComp->WeaponAimFOV = (float)ScopeFovValue;
                    }
                    else if (s_scopeAimFovWasOn)
                    {
                        s_scopeAimFovWasOn = false;
                        ShootWeaponEntityComp->WeaponAimFOV = s_origWeaponAimFov;
                    }

                    // Fix #63 (Ghidra/SDK-verified): Instant Hit server-safe tuning.
                    // libUE4 FNames BulletFireSpeed (0x41769a7), MaxDamageRate (0x407cd1e),
                    // ShootVerifyConfig (0x418a9fb), EPrisonBreak::ClientDamageRate (0x425cf62)
                    // are read by server-bound Corona/prison-break/damage-rate checks via UE4
                    // reflection. Local VerifyConfig=FLT_MAX does NOT relax the server check:
                    //   - MaxDamageRate=5 emitted 5x damage rate to server -> ClientDamageRate flag
                    //   - BulletFireSpeed up to 1,000,000 broke ClientServerFlyTimeTorelate
                    // Keep flat fast trajectory (LaunchGravityScale=0, curve=null) and cap
                    // BulletFireSpeed at 2.5x stock; leave MaxDamageRate at stock.
                    if (InstantHit && weaponWindow && allowAggressive)
                    {
                        s_instantHitWasOn = true;
                        ShootWeaponEntityComp->LaunchGravityScale = 0.0f;
                        ShootWeaponEntityComp->BulletFireSpeedDistanceCurve = nullptr;
                        float boostedSpeed = std::max(s_origBulletFireSpeed, (float)InstantHitValue * 100.0f);
                        float safeCap = s_origBulletFireSpeed * 2.5f;
                        ShootWeaponEntityComp->BulletFireSpeed = std::min(boostedSpeed, safeCap);
                        // MaxDamageRate intentionally left at stock (no ClientDamageRate anomaly)
                    }
                    else if (s_instantHitWasOn)
                    {
                        s_instantHitWasOn = false;
                        ShootWeaponEntityComp->LaunchGravityScale = s_origLaunchGravityScale;
                        ShootWeaponEntityComp->BulletFireSpeedDistanceCurve = s_origSpeedCurve;
                        ShootWeaponEntityComp->BulletFireSpeed = s_origBulletFireSpeed;
                        ShootWeaponEntityComp->MaxDamageRate = s_origMaxDamageRate;
                    }
                }
            }
        }
    }

    static bool s_ipadViewWasOn = false;
    UCameraComponent *ThirdPersonCam = g_PlayerCharacter->ThirdPersonCameraComponent;
    UCameraComponent *FPPCameraComp = g_PlayerCharacter->FPPCameraComp;
    if (IpadView)
    {
        s_ipadViewWasOn = true;
        if (!g_PlayerCharacter->bIsGunADS)
        {
            if (Tools::IsPtrValid(ThirdPersonCam))
                ThirdPersonCam->SetFieldOfView((float)IpadViewValue);
            if (Tools::IsPtrValid(FPPCameraComp))
                FPPCameraComp->SetFieldOfView((float)FppViewValue);
        }
    }
    else if (s_ipadViewWasOn)
    {
        s_ipadViewWasOn = false;
        if (Tools::IsPtrValid(ThirdPersonCam))
            ThirdPersonCam->SetFieldOfView(80.0f);
        if (Tools::IsPtrValid(FPPCameraComp))
            FPPCameraComp->SetFieldOfView(90.0f);
    }

    static bool s_scopeFovWasOn = false;
    static float s_origScopeFov = 70.0f;
    static float s_origCharScopeFov = 70.0f;
    static float s_origFarAimFov = 70.0f;
    static float s_origMidAimFov = 70.0f;
    static float s_origCamMgrFov = 80.0f;
    static float s_origFppScopeMin = 5.0f;
    static float s_origFppScopeMax = 75.0f;
    static float s_origFppMinScope = 5.0f;
    static bool  s_scopeDefaultsCaptured = false;
    static ASTExtraPlayerCharacter *s_lastScopeChar = nullptr;
    static UCameraComponent *s_lastScopeCam = nullptr;

    UCameraComponent *ScopeCameraComp = g_PlayerCharacter->ScopeCameraComp;
    UBaseFPPComponent *FppComp = g_PlayerCharacter->FPPComp;
    APlayerCameraManager *CamMgr = g_PlayerController->PlayerCameraManager;

    if (s_lastScopeChar != g_PlayerCharacter || (Tools::IsPtrValid(ScopeCameraComp) && s_lastScopeCam != ScopeCameraComp))
    {
        s_lastScopeChar = g_PlayerCharacter;
        s_lastScopeCam = ScopeCameraComp;
        s_scopeFovWasOn = false;
        s_scopeDefaultsCaptured = false;
    }
    if (!s_scopeDefaultsCaptured)
    {
        s_scopeDefaultsCaptured = true;
        if (Tools::IsPtrValid(ScopeCameraComp))
        {
            FMinimalViewInfo scopeView{};
            ScopeCameraComp->GetCameraView(0.0f, &scopeView);
            if (scopeView.FOV > 1.0f)
                s_origScopeFov = scopeView.FOV;
        }
        if (g_PlayerCharacter->ScopeFov > 5.0f) s_origCharScopeFov = g_PlayerCharacter->ScopeFov;
        if (g_PlayerCharacter->FarDistanceAimFOV > 5.0f) s_origFarAimFov = g_PlayerCharacter->FarDistanceAimFOV;
        if (g_PlayerCharacter->MiddleDistanceAimFOV > 5.0f) s_origMidAimFov = g_PlayerCharacter->MiddleDistanceAimFOV;
        if (Tools::IsPtrValid(CamMgr) && CamMgr->DefaultFOV > 5.0f) s_origCamMgrFov = CamMgr->DefaultFOV;
        if (Tools::IsPtrValid(FppComp))
        {
            if (FppComp->ScopeFovMin > 0.5f) s_origFppScopeMin = FppComp->ScopeFovMin;
            if (FppComp->ScopeFovMax > 5.0f) s_origFppScopeMax = FppComp->ScopeFovMax;
            if (FppComp->MinScopeFov > 0.5f) s_origFppMinScope = FppComp->MinScopeFov;
        }
    }

    if (ScopeFov && g_PlayerCharacter->bIsGunADS)
    {
        s_scopeFovWasOn = true;
        float targetFov = (float)std::max(15, std::min(140, ScopeFovValue));
        if (Tools::IsPtrValid(FppComp))
        {
            FppComp->ScopeFovMin = targetFov;
            FppComp->ScopeFovMax = targetFov;
            FppComp->MinScopeFov = targetFov;
        }
        g_PlayerCharacter->ScopeFov = targetFov;
        g_PlayerController->CurrentCameraFOV = targetFov;
        g_PlayerCharacter->FarDistanceAimFOV = targetFov;
        g_PlayerCharacter->MiddleDistanceAimFOV = targetFov;
        if (Tools::IsPtrValid(CamMgr))
            CamMgr->DefaultFOV = targetFov;
        if (Tools::IsPtrValid(ScopeCameraComp))
            ScopeCameraComp->SetFieldOfView(targetFov);
        if (Tools::IsPtrValid(g_PlayerController->CurrentActiveCameraCache))
            g_PlayerController->CurrentActiveCameraCache->SetFieldOfView(targetFov);
        if (Tools::IsPtrValid(ThirdPersonCam))
            ThirdPersonCam->SetFieldOfView(targetFov);
        if (Tools::IsPtrValid(FPPCameraComp))
            FPPCameraComp->SetFieldOfView(targetFov);
    }
    else if (s_scopeFovWasOn)
    {
        s_scopeFovWasOn = false;
        if (Tools::IsPtrValid(FppComp))
        {
            FppComp->ScopeFovMin = s_origFppScopeMin;
            FppComp->ScopeFovMax = s_origFppScopeMax;
            FppComp->MinScopeFov = s_origFppMinScope;
        }
        g_PlayerCharacter->ScopeFov = s_origCharScopeFov;
        g_PlayerCharacter->FarDistanceAimFOV = s_origFarAimFov;
        g_PlayerCharacter->MiddleDistanceAimFOV = s_origMidAimFov;
        if (Tools::IsPtrValid(CamMgr))
            CamMgr->DefaultFOV = s_origCamMgrFov;
        if (Tools::IsPtrValid(ScopeCameraComp))
            ScopeCameraComp->SetFieldOfView(s_origScopeFov);
        if (Tools::IsPtrValid(ThirdPersonCam))
            ThirdPersonCam->SetFieldOfView(IpadView ? (float)IpadViewValue : 80.0f);
        if (Tools::IsPtrValid(FPPCameraComp))
            FPPCameraComp->SetFieldOfView(IpadView ? (float)FppViewValue : 90.0f);
    }

    static bool s_playerSizeWasOn = false;
    if (PlayerSize)
    {
        s_playerSizeWasOn = true;
        USceneComponent *MeshContainer = g_PlayerCharacter->MeshContainer;
        if (Tools::IsPtrValid(MeshContainer))
            MeshContainer->SetWorldScale3D({PlayerSizeValue, PlayerSizeValue, PlayerSizeValue});
    }
    else if (s_playerSizeWasOn)
    {
        s_playerSizeWasOn = false;
        USceneComponent *MeshContainer = g_PlayerCharacter->MeshContainer;
        if (Tools::IsPtrValid(MeshContainer))
            MeshContainer->SetWorldScale3D({1.0f, 1.0f, 1.0f});
        PlayerSizeValue = 1.0f;
    }

    if (FlyCar || FastCar)
    {
        ASTExtraVehicleBase *CurrentVehicle = g_PlayerCharacter->CurrentVehicle;
        if (!isObjectInvalid(CurrentVehicle))
        {
            UPrimitiveComponent *VehComp = !isObjectInvalid(CurrentVehicle->Mesh)
                ? static_cast<UPrimitiveComponent *>(CurrentVehicle->Mesh)
                : static_cast<UPrimitiveComponent *>(CurrentVehicle->K2_GetRootComponent());
            if (Tools::IsPtrValid(VehComp))
            {
                FVector curVel = CurrentVehicle->GetVelocity();
                if (FlyCar && (FlyCarMode == 1 || CurrentVehicle->bIsUsingHorn))
                {
                    VehComp->SetAllPhysicsLinearVelocity({curVel.X, curVel.Y, (float)FlyCarValue}, false);
                }
                else if (FastCar && CurrentVehicle->bIsEngineStarted)
                {
                    float horizSq = curVel.X * curVel.X + curVel.Y * curVel.Y;
                    if (horizSq > 150.f * 150.f)
                    {
                        FVector fwd = CurrentVehicle->GetActorForwardVector();
                        float fwdLenSq = fwd.X * fwd.X + fwd.Y * fwd.Y;
                        if (fwdLenSq > 0.001f && (curVel.X * fwd.X + curVel.Y * fwd.Y) > 0.f)
                        {
                            float invLen = 1.0f / sqrtf(fwdLenSq);
                            float curSpeed = sqrtf(horizSq);
                            float targetSpeed = std::min((float)FastCarValue, curSpeed + 120.f);
                            VehComp->SetAllPhysicsLinearVelocity(
                                {(fwd.X * invLen) * targetSpeed, (fwd.Y * invLen) * targetSpeed, curVel.Z},
                                false);
                        }
                    }
                }
            }
        }
    }

    // Fix #53 (SDK-verified): server-sanctioned Auto Vehicle Recovery.
    // Old version called local K2_SetActorLocationAndRotation(+95cm Z) and hard-zeroed
    // physics velocity -> client/server vehicle divergence and server position/velocity
    // validation risk. Now we invoke the game's own ServerResetToPosition RPC with the
    // EXACT current location, upright rotation (yaw preserved) and bResetVelocity=false,
    // so the server validates and applies the recovery itself. No local teleport, no
    // local velocity/angular-velocity manipulation, strict flip-only + cooldown gate.
    if (AutoVehicleRecovery)
    {
        static ASTExtraVehicleBase *s_lastVeh = nullptr;
        static double s_flipSinceSec = 0.0;
        static double s_lastRecoverSec = 0.0;
        ASTExtraVehicleBase *CurrentVehicle = g_PlayerCharacter->CurrentVehicle;
        if (!isObjectInvalid(CurrentVehicle))
        {
            if (CurrentVehicle != s_lastVeh)
            {
                s_lastVeh = CurrentVehicle;
                s_flipSinceSec = 0.0;
            }
            auto normDeg = [](float a) {
                while (a > 180.f) a -= 360.f;
                while (a < -180.f) a += 360.f;
                return a;
            };
            FRotator rot = CurrentVehicle->K2_GetActorRotation();
            float roll = normDeg(rot.Roll);
            float pitch = normDeg(rot.Pitch);
            FVector vel = CurrentVehicle->GetVelocity();
            bool extremeFlip = (fabsf(roll) > 72.0f || fabsf(pitch) > 72.0f) && fabsf(vel.Z) < 120.0f;
            double nowVehSec = GhopOverlay::GetMonotonicSeconds();
            if (extremeFlip)
            {
                if (s_flipSinceSec <= 0.0)
                    s_flipSinceSec = nowVehSec;
                if ((nowVehSec - s_flipSinceSec) >= 1.2 && (nowVehSec - s_lastRecoverSec) >= 4.0)
                {
                    static UFunction *resetFn = UObject::FindObject<UFunction>(
                        "Function ShadowTrackerExtra.STExtraVehicleBase.ServerResetToPosition");
                    if (resetFn)
                    {
                        ASTExtraVehicleBase_ServerResetToPosition_Params params{};
                        params.NewLocation = CurrentVehicle->K2_GetActorLocation(); // no +95cm teleport
                        params.NewRotation = FRotator{0.0f, rot.Yaw, 0.0f};
                        params.bResetVelocity = false;
                        CurrentVehicle->ProcessEvent(resetFn, &params);
                        s_lastRecoverSec = nowVehSec;
                        s_flipSinceSec = 0.0;
                        GhopDebug::log(1, "AutoVehicleRecovery: server reset requested (roll=%.1f pitch=%.1f)", roll, pitch);
                    }
                }
            }
            else
            {
                s_flipSinceSec = 0.0;
            }
        }
        else
        {
            s_lastVeh = nullptr;
            s_flipSinceSec = 0.0;
        }
    }

    // Spectator Watcher Counter (GameThread throttled @ 300ms)
    {
        static double s_lastSpecPollSec = 0.0;
        double nowSpecSec = GhopOverlay::GetMonotonicSeconds();
        if (nowSpecSec - s_lastSpecPollSec >= 0.30)
        {
            s_lastSpecPollSec = nowSpecSec;
            int specCount = 0;
            if (PlayerSpectator && !g_PlayerCharacter->bDead)
            {
                USpectatorComponent *specComp = g_PlayerController->SpectatorComponent;
                if (Tools::IsPtrValid(specComp) && !isObjectInvalid(specComp) && specComp->IsA(USpectatorComponent::StaticClass()))
                {
                    auto observers = specComp->GetOwnerObservers();
                    specCount = std::max(0, std::min(64, observers.Num()));
                    if (specCount == 0 && specComp->IsOwnerBeSpectated())
                        specCount = 1;
                }
            }
            GhopOverlay::g_SpectatorCount.store(specCount, std::memory_order_relaxed);
        }
    }

    // Client-Side Universal Holo Camo (outfits, helmets, bags, weapons+scopes+attachments, all vehicles; preserves bare face/skin)
    struct HoloSlotCache
    {
        UMeshComponent *mesh = nullptr;
        int slot = 0;
        UMaterialInterface *origMat = nullptr;
        UMaterialInstanceDynamic *mid = nullptr;
        std::vector<FName> vecParams;
        std::vector<FName> scalarParams;
        float hueSeed = 0.0f;
    };
    static std::vector<HoloSlotCache> s_holoCache;
    static bool s_holoWasOn = false;
    static double s_lastHoloScanSec = 0.0;
    static double s_lastHoloAnimSec = 0.0;

    if (HoloCamo)
    {
        s_holoWasOn = true;
        double nowHoloSec = GhopOverlay::GetMonotonicSeconds();
        if (nowHoloSec - s_lastHoloScanSec >= 0.35)
        {
            s_lastHoloScanSec = nowHoloSec;
            // Prune destroyed or externally replaced meshes cleanly
            s_holoCache.erase(
                std::remove_if(s_holoCache.begin(), s_holoCache.end(), [](const HoloSlotCache &e) {
                    if (!Tools::IsPtrValid(e.mesh) || isObjectInvalid(e.mesh) || isObjectInvalid(e.mid))
                        return true;
                    return e.mesh->GetMaterial(e.slot) != e.mid;
                }),
                s_holoCache.end());

            std::vector<UMeshComponent *> targets;
            std::unordered_set<UMeshComponent *> seenTargets;
            auto pushMesh = [&](UMeshComponent *mc) {
                if (Tools::IsPtrValid(mc) && !isObjectInvalid(mc) && seenTargets.insert(mc).second)
                    targets.push_back(mc);
            };
            auto pushActorMeshes = [&](AActor *actor) {
                if (isObjectInvalid(actor))
                    return;
                UClass *mcCls = UMeshComponent::StaticClass();
                if (mcCls)
                {
                    auto comps = actor->GetComponentsByClass(mcCls);
                    int n = comps.Num();
                    if (n > 0 && n < 128 && Tools::IsPtrValid(&comps[0]))
                    {
                        for (int i = 0; i < n; ++i)
                        {
                            UActorComponent *c = comps[i];
                            if (!isObjectInvalid(c) && c->IsA(mcCls))
                                pushMesh(static_cast<UMeshComponent *>(c));
                        }
                    }
                }
                if (Tools::IsPtrValid(actor->RootComponent) && mcCls)
                {
                    TArray<USceneComponent *> children;
                    actor->RootComponent->GetChildrenComponents(true, &children);
                    int cn = children.Num();
                    if (cn > 0 && cn < 128 && Tools::IsPtrValid(&children[0]))
                    {
                        for (int i = 0; i < cn; ++i)
                        {
                            USceneComponent *ch = children[i];
                            if (!isObjectInvalid(ch) && ch->IsA(mcCls))
                                pushMesh(static_cast<UMeshComponent *>(ch));
                        }
                    }
                }
            };

            // 1. Outfits, helmets, armor, bags (from avatar + character components, excluding bare body mesh)
            auto avatarMeshes = g_PlayerCharacter->GetAvatarAndWeaponMeshComponents();
            if (avatarMeshes.Num() > 0 && avatarMeshes.Num() < 128 && Tools::IsPtrValid(&avatarMeshes[0]))
            {
                for (int i = 0; i < avatarMeshes.Num(); ++i)
                {
                    if (avatarMeshes[i] != g_PlayerCharacter->Mesh)
                        pushMesh(avatarMeshes[i]);
                }
            }
            if (UMeshComponent::StaticClass())
            {
                auto charComps = g_PlayerCharacter->GetComponentsByClass(UMeshComponent::StaticClass());
                int n = charComps.Num();
                if (n > 0 && n < 128 && Tools::IsPtrValid(&charComps[0]))
                {
                    for (int i = 0; i < n; ++i)
                    {
                        UActorComponent *c = charComps[i];
                        if (!isObjectInvalid(c) && c != g_PlayerCharacter->Mesh && c->IsA(UMeshComponent::StaticClass()))
                            pushMesh(static_cast<UMeshComponent *>(c));
                    }
                }
            }

            // 2. Held Weapon + Scopes + Attachments
            auto WMC = g_PlayerCharacter->WeaponManagerComponent;
            if (Tools::IsPtrValid(WMC))
            {
                if (!isObjectInvalid(WMC->CurrentWeaponReplicated))
                    pushActorMeshes(WMC->CurrentWeaponReplicated);
                if (!isObjectInvalid(WMC->TemporaryWeaponReplicated))
                    pushActorMeshes(WMC->TemporaryWeaponReplicated);
            }

            // 3. Current Vehicle + Nearby Vehicles (up to 8 nearest within 120m)
            if (!isObjectInvalid(g_PlayerCharacter->CurrentVehicle))
                pushActorMeshes(g_PlayerCharacter->CurrentVehicle);
            UClass *vehCls = ASTExtraVehicleBase::StaticClass();
            if (vehCls)
            {
                int vehCount = 0;
                for (auto Actor : GetFrameActors())
                {
                    if (vehCount >= 8) break;
                    if (isObjectInvalid(Actor) || Actor == g_PlayerCharacter->CurrentVehicle || !Actor->IsA(vehCls))
                        continue;
                    if (Actor->GetDistanceTo(g_PlayerCharacter) <= 12000.0f)
                    {
                        pushActorMeshes(Actor);
                        ++vehCount;
                    }
                }
            }

            auto containsCI = [](const char *hay, const char *needle) -> bool {
                if (!hay || !hay[0]) return false;
                std::string s(hay);
                for (char &ch : s) ch = (char)tolower((unsigned char)ch);
                return s.find(needle) != std::string::npos;
            };
            auto isBareFaceOrSkin = [&](const char *slotName, const char *matName) -> bool {
                auto isEquip = [&](const char *n) {
                    return containsCI(n, "helmet") || containsCI(n, "mask") || containsCI(n, "hat") ||
                           containsCI(n, "hood") || containsCI(n, "glass") || containsCI(n, "armor") ||
                           containsCI(n, "vest") || containsCI(n, "suit") || containsCI(n, "cloth") ||
                           containsCI(n, "bag") || containsCI(n, "hair") || containsCI(n, "weapon") ||
                           containsCI(n, "scope");
                };
                if (isEquip(slotName) || isEquip(matName)) return false;
                auto isSkin = [&](const char *n) {
                    return containsCI(n, "face") || containsCI(n, "head") || containsCI(n, "eye") ||
                           containsCI(n, "skin") || containsCI(n, "brow") || containsCI(n, "lash") ||
                           containsCI(n, "tooth") || containsCI(n, "teeth") || containsCI(n, "tongue") ||
                           containsCI(n, "mouth") || containsCI(n, "body");
                };
                return isSkin(slotName) || isSkin(matName);
            };
            auto matchesTag = [](const char *s, bool vec) -> bool {
                if (!s || !s[0]) return false;
                std::string low(s);
                for (char &ch : low) ch = (char)tolower((unsigned char)ch);
                if (vec)
                {
                    return low.find("color") != std::string::npos ||
                           low.find("tint") != std::string::npos ||
                           low.find("emissive") != std::string::npos ||
                           low.find("fresnel") != std::string::npos ||
                           low.find("rim") != std::string::npos ||
                           low.find("glow") != std::string::npos ||
                           low.find("albedo") != std::string::npos ||
                           low.find("diffuse") != std::string::npos ||
                           low.find("specular") != std::string::npos ||
                           low.find("paint") != std::string::npos ||
                           low.find("bloom") != std::string::npos;
                }
                return low.find("emissive") != std::string::npos ||
                       low.find("fresnel") != std::string::npos ||
                       low.find("rim") != std::string::npos ||
                       low.find("glow") != std::string::npos ||
                       low.find("bloom") != std::string::npos ||
                       low.find("tint") != std::string::npos;
            };

            static const FName kFallbackVecs[] = {
                FName("BaseColor"), FName("BaseColorTint"), FName("DiffuseColor"), FName("AlbedoColor"),
                FName("AlbedoTint"), FName("ColorTint"), FName("TintColor"), FName("EmissiveColor"),
                FName("Emissive"), FName("EmissiveTint"), FName("FresnelColor"), FName("RimColor"),
                FName("RimLightColor"), FName("GlowColor"), FName("HighlightColor"), FName("MainColor"),
                FName("SubColor"), FName("Color"), FName("ArmorColor"), FName("MetalColor"),
                FName("PaintColor"), FName("Color0"), FName("Color1")
            };
            static const FName kFallbackScalars[] = {
                FName("EmissiveIntensity"), FName("EmissivePower"), FName("EmissiveScale"),
                FName("EmissiveStrength"), FName("FresnelIntensity"), FName("FresnelScale"),
                FName("GlowIntensity"), FName("BloomScale"), FName("TintStrength")
            };

            for (UMeshComponent *mc : targets)
            {
                if (s_holoCache.size() >= 160) break;
                int nMats = std::min(12, mc->GetNumMaterials());
                auto slotNames = mc->GetMaterialSlotNames();
                for (int sl = 0; sl < nMats; ++sl)
                {
                    if (s_holoCache.size() >= 160) break;
                    bool exists = false;
                    for (const auto &e : s_holoCache)
                    {
                        if (e.mesh == mc && e.slot == sl) { exists = true; break; }
                    }
                    if (exists) continue;

                    UMaterialInterface *origMat = mc->GetMaterial(sl);
                    if (!Tools::IsPtrValid(origMat) || isObjectInvalid(origMat))
                        continue;

                    const char *slotNm = (sl < slotNames.Num() && Tools::IsPtrValid(&slotNames[0])) ? slotNames[sl].GetName() : "";
                    std::string matNm = origMat->GetName();
                    if (isBareFaceOrSkin(slotNm, matNm.c_str()))
                        continue;

                    std::vector<FName> vParams, sParams;
                    UMaterialInterface *walk = origMat;
                    for (int hop = 0; hop < 5 && Tools::IsPtrValid(walk) && !isObjectInvalid(walk); ++hop)
                    {
                        if (!walk->IsA(UMaterialInstance::StaticClass()))
                            break;
                        auto *mi = static_cast<UMaterialInstance *>(walk);
                        int nv = mi->VectorParameterValues.Num();
                        if (nv > 0 && nv < 64 && Tools::IsPtrValid(const_cast<void *>(static_cast<const void *>(&mi->VectorParameterValues[0]))))
                        {
                            for (int v = 0; v < nv; ++v)
                            {
                                const FName &pn = mi->VectorParameterValues[v].ParameterName;
                                if (pn.ComparisonIndex > 0 && matchesTag(pn.GetName(), true))
                                    vParams.push_back(pn);
                            }
                        }
                        int ns = mi->ScalarParameterValues.Num();
                        if (ns > 0 && ns < 64 && Tools::IsPtrValid(const_cast<void *>(static_cast<const void *>(&mi->ScalarParameterValues[0]))))
                        {
                            for (int s = 0; s < ns; ++s)
                            {
                                const FName &pn = mi->ScalarParameterValues[s].ParameterName;
                                if (pn.ComparisonIndex > 0 && matchesTag(pn.GetName(), false))
                                    sParams.push_back(pn);
                            }
                        }
                        walk = mi->Parent;
                    }
                    for (const auto &fn : kFallbackVecs)
                        vParams.push_back(fn);
                    for (const auto &sn : kFallbackScalars)
                        sParams.push_back(sn);

                    UMaterialInstanceDynamic *mid = mc->CreateAndSetMaterialInstanceDynamic(sl);
                    if (!Tools::IsPtrValid(mid) || isObjectInvalid(mid))
                        continue;

                    HoloSlotCache entry;
                    entry.mesh = mc;
                    entry.slot = sl;
                    entry.origMat = origMat;
                    entry.mid = mid;
                    entry.vecParams = std::move(vParams);
                    entry.scalarParams = std::move(sParams);
                    entry.hueSeed = fmodf((float)(((uintptr_t)mc >> 4) + (sl * 47)), 360.0f) / 360.0f;
                    s_holoCache.push_back(std::move(entry));
                }
            }
        }

        if (nowHoloSec - s_lastHoloAnimSec >= 0.06 && !s_holoCache.empty())
        {
            s_lastHoloAnimSec = nowHoloSec;
            float baseHue = fmodf((float)(nowHoloSec * 0.34), 1.0f);
            for (const auto &e : s_holoCache)
            {
                if (!Tools::IsPtrValid(e.mid) || isObjectInvalid(e.mid)) continue;
                float h = fmodf(baseHue + e.hueSeed, 1.0f);
                float r = 0.0f, g = 0.0f, b = 0.0f;
                ImGui::ColorConvertHSVtoRGB(h, 0.92f, 1.0f, r, g, b);
                FLinearColor col(r * 2.6f, g * 2.6f, b * 2.6f, 1.0f);
                for (const auto &pn : e.vecParams)
                    e.mid->SetVectorParameterValue(pn, col);
                for (const auto &sn : e.scalarParams)
                    e.mid->SetScalarParameterValue(sn, 2.6f);
            }
        }
    }
    else if (s_holoWasOn)
    {
        s_holoWasOn = false;
        for (const auto &e : s_holoCache)
        {
            if (Tools::IsPtrValid(e.mesh) && !isObjectInvalid(e.mesh) &&
                Tools::IsPtrValid(e.origMat) && !isObjectInvalid(e.origMat))
            {
                e.mesh->SetMaterial(e.slot, e.origMat);
            }
        }
        s_holoCache.clear();
    }

    // Smart Loot (throttled priority ground pickup within natural 2.6m reach when safe)
    if (SmartLoot && !g_PlayerCharacter->bDead &&
        isObjectInvalid(g_PlayerCharacter->CurrentVehicle) &&
        !g_PlayerCharacter->bIsGunADS && !g_PlayerCharacter->bIsWeaponFiring &&
        Tools::IsPtrValid(g_PlayerController->BackpackComponent))
    {
        static double s_lastSmartLootSec = 0.0;
        double nowLootSec = GhopOverlay::GetMonotonicSeconds();
        if (nowLootSec - s_lastSmartLootSec >= 0.45)
        {
            s_lastSmartLootSec = nowLootSec;
            static UFunction *fnPickup = UObject::FindObject<UFunction>("Function ShadowTrackerExtra.BackpackUtils.PickupFromGround");
            UClass *wrapCls = APickUpWrapperActor::StaticClass();
            UBackpackComponent *bc = g_PlayerController->BackpackComponent;
            if (fnPickup && wrapCls)
            {
                auto isSmartPriorityItem = [&](int itemId) -> bool {
                    switch (itemId)
                    {
                        // Lv2 / Lv3 Armor, Helmets, Bags
                        case 501002: case 501003: case 501006:
                        case 502002: case 502003:
                        case 503002: case 503003:
                        // Top Tier Weapons & Flare / Magnum Ammo
                        case 101001: case 101004: case 101005: case 101006: case 101008:
                        case 103001: case 103002: case 103003: case 103007:
                        case 306001:
                        // High-Tier Scopes, Suppressors, Ext QD Mags, Stock, Grip
                        case 201003: case 201007: case 201009: case 201011:
                        case 202002: case 203004: case 203005: case 203014: case 203015:
                        case 204009: case 204011: case 204013: case 205002:
                            return true;
                        // Meds with sane bag caps
                        case 601006: return UBackpackUtils::GetItemCountByResID(bc, 601006) < 2;
                        case 601005: return UBackpackUtils::GetItemCountByResID(bc, 601005) < 5;
                        case 601002: return UBackpackUtils::GetItemCountByResID(bc, 601002) < 2;
                        case 601003: return UBackpackUtils::GetItemCountByResID(bc, 601003) < 4;
                        case 601001: return UBackpackUtils::GetItemCountByResID(bc, 601001) < 6;
                        default: return false;
                    }
                };

                for (auto Actor : GetFrameActors())
                {
                    if (isObjectInvalid(Actor) || !Actor->IsA(wrapCls))
                        continue;
                    auto *wrap = static_cast<APickUpWrapperActor *>(Actor);
                    if (!wrap->bCanBePickUp || wrap->bHasBeenPickedUp || wrap->bIsInBox || wrap->bForceDestroy)
                        continue;
                    if (wrap->GetDistanceTo(g_PlayerCharacter) > 260.0f)
                        continue;
                    if (isSmartPriorityItem(wrap->DefineID.TypeSpecificID))
                    {
                        FBattleItemUseTarget emptyTarget{};
                        UBackpackUtils::PickupFromGround(
                            bc,
                            wrap,
                            emptyTarget,
                            true,
                            std::max(1, wrap->Count),
                            EBattleItemClientPickupType::EBattleItemClientPickupType__Defalut);
                        break;
                    }
                }
            }
        }
    }

    // Sticky / Homing Grenade (Ballistic throw lock + sticky tracking on thrown Frag/Molotov/Projectile)
    if (GrenadeAim && !g_PlayerCharacter->bDead)
    {
        auto findThrowTarget = [&]() -> ASTExtraPlayerCharacter * {
            ASTExtraPlayerCharacter *t = GetBestLineTarget();
            if (!isObjectInvalid(t) && !t->bDead && t->TeamID != g_PlayerCharacter->TeamID)
                return t;
            float bestD = 4500.0f;
            ASTExtraPlayerCharacter *nearest = nullptr;
            UClass *pCls = ASTExtraPlayerCharacter::StaticClass();
            if (pCls)
            {
                for (auto a : GetFrameActors())
                {
                    if (isObjectInvalid(a) || a == g_PlayerCharacter || !a->IsA(pCls))
                        continue;
                    auto *ch = static_cast<ASTExtraPlayerCharacter *>(a);
                    if (ch->bDead || ch->TeamID == g_PlayerCharacter->TeamID || !Tools::IsPtrValid(ch->RootComponent))
                        continue;
                    float d = ch->GetDistanceTo(g_PlayerCharacter);
                    if (d < bestD)
                    {
                        bestD = d;
                        nearest = ch;
                    }
                }
            }
            return nearest;
        };

        ASTExtraPlayerCharacter *grTarget = findThrowTarget();
        if (!isObjectInvalid(grTarget) && Tools::IsPtrValid(grTarget->RootComponent))
        {
            FVector tgtPos = grTarget->K2_GetActorLocation();
            tgtPos.Z += 35.0f;

            // 1. Ballistic auto-arc ControlRotation lock while preparing/aiming/releasing throwable
            UClass *tcCls = UCharacterThrowComponent::StaticClass();
            UCharacterThrowComponent *tc = tcCls
                ? static_cast<UCharacterThrowComponent *>(g_PlayerCharacter->GetComponentByClass(tcCls))
                : nullptr;
            if (Tools::IsPtrValid(tc) && !isObjectInvalid(tc))
            {
                EThrowState st = tc->ThrowState;
                if (st == EThrowState::EThrowState__Aim ||
                    st == EThrowState::EThrowState__Prepare ||
                    st == EThrowState::EThrowState__Release)
                {
                    FVector startLoc = tc->GetThrowLocation();
                    if (startLoc.X == 0.f && startLoc.Y == 0.f && startLoc.Z == 0.f)
                        startLoc = g_PlayerCharacter->K2_GetActorLocation() + FVector{0.f, 0.f, 65.f};

                    FVector vel = grTarget->GetVelocity();
                    float rawDist = sqrtf(
                        (tgtPos.X - startLoc.X) * (tgtPos.X - startLoc.X) +
                        (tgtPos.Y - startLoc.Y) * (tgtPos.Y - startLoc.Y) +
                        (tgtPos.Z - startLoc.Z) * (tgtPos.Z - startLoc.Z));
                    float throwSpd = (tc->GetThrowMode() == EThrowGrenadeMode::LowThrowMode) ? 1050.0f : 1850.0f;
                    float estTime = std::min(2.2f, rawDist / throwSpd);
                    FVector predPos{
                        tgtPos.X + vel.X * estTime * 0.75f,
                        tgtPos.Y + vel.Y * estTime * 0.75f,
                        tgtPos.Z + vel.Z * estTime * 0.35f
                    };

                    float dx = predPos.X - startLoc.X;
                    float dy = predPos.Y - startLoc.Y;
                    float dz = predPos.Z - startLoc.Z;
                    float horiz = sqrtf(dx * dx + dy * dy);
                    if (horiz > 25.0f)
                    {
                        float yawDeg = atan2f(dy, dx) * (180.0f / 3.14159265f);
                        float gAcc = 980.0f;
                        float v2 = throwSpd * throwSpd;
                        float disc = v2 * v2 - gAcc * (gAcc * horiz * horiz + 2.0f * dz * v2);
                        float pitchDeg = atan2f(dz, horiz) * (180.0f / 3.14159265f);
                        if (disc >= 0.0f)
                        {
                            float tanP = (v2 - sqrtf(disc)) / (gAcc * horiz);
                            pitchDeg = atanf(tanP) * (180.0f / 3.14159265f);
                        }
                        pitchDeg = std::max(-75.0f, std::min(75.0f, pitchDeg));
                        FRotator curRot = g_PlayerController->ControlRotation;
                        FRotator wantRot{pitchDeg, yawDeg, curRot.Roll};
                        g_PlayerController->ControlRotation = wantRot;
                    }
                }
            }

            // 2. Track & attach owned in-flight projectiles / grenades to moving enemy
            UClass *eliteCls = AEliteProjectile::StaticClass();
            UClass *grenCls = ASTExtraGrenadeBase::StaticClass();
            FHitResult dummyHit{};
            for (auto Actor : GetFrameActors())
            {
                if (isObjectInvalid(Actor))
                    continue;

                if (eliteCls && Actor->IsA(eliteCls))
                {
                    auto *ep = static_cast<AEliteProjectile *>(Actor);
                    bool owned = (ep->Owner == g_PlayerCharacter || ep->Instigator == g_PlayerCharacter ||
                                  ep->Owner == g_PlayerController || (Tools::IsPtrValid(tc) && ep == tc->NewProjectile_Private));
                    if (!owned || ep->bExploded || ep->bBroken)
                        continue;

                    ep->bOpenStickyMode = true;
                    FVector curPos = ep->K2_GetActorLocation();
                    FVector diff = tgtPos - curPos;
                    float d = sqrtf(diff.X * diff.X + diff.Y * diff.Y + diff.Z * diff.Z);
                    if (d <= 140.0f)
                    {
                        ep->K2_SetActorLocation(tgtPos, false, true, &dummyHit);
                    }
                    else if (d <= 4500.0f)
                    {
                        float step = std::min(d, 110.0f);
                        FVector nextPos{
                            curPos.X + (diff.X / d) * step,
                            curPos.Y + (diff.Y / d) * step,
                            curPos.Z + (diff.Z / d) * step
                        };
                        ep->K2_SetActorLocation(nextPos, false, true, &dummyHit);
                        if (Tools::IsPtrValid(ep->ProjectileMovement))
                        {
                            ep->ProjectileMovement->ProjectileGravityScale = 0.0f;
                            ep->ProjectileMovement->bIsHomingProjectile = 1;
                            ep->ProjectileMovement->Velocity = {
                                (diff.X / d) * 1850.0f,
                                (diff.Y / d) * 1850.0f,
                                (diff.Z / d) * 1850.0f
                            };
                        }
                    }
                }
                else if (grenCls && Actor->IsA(grenCls))
                {
                    auto *gr = static_cast<ASTExtraGrenadeBase *>(Actor);
                    bool owned = (gr->Owner == g_PlayerCharacter || gr->Instigator == g_PlayerCharacter ||
                                  gr->Owner == g_PlayerController);
                    if (!owned || !gr->HasBeenThrowedOut())
                        continue;

                    FVector curPos = gr->K2_GetActorLocation();
                    FVector diff = tgtPos - curPos;
                    float d = sqrtf(diff.X * diff.X + diff.Y * diff.Y + diff.Z * diff.Z);
                    if (d <= 140.0f)
                    {
                        gr->K2_SetActorLocation(tgtPos, false, true, &dummyHit);
                    }
                    else if (d <= 4500.0f)
                    {
                        float step = std::min(d, 110.0f);
                        FVector nextPos{
                            curPos.X + (diff.X / d) * step,
                            curPos.Y + (diff.Y / d) * step,
                            curPos.Z + (diff.Z / d) * step
                        };
                        gr->K2_SetActorLocation(nextPos, false, true, &dummyHit);
                    }
                }
            }
        }
    }

    static bool s_flyPlayerWasOn = false;
    UCharacterMovementComponent *CharMove = g_PlayerCharacter->CharacterMovement;
    static bool s_gravityOrigCaptured = false;
    if (Tools::IsPtrValid(CharMove)) {
        g_guardCharMove = CharMove;
        if (!s_gravityOrigCaptured) {
            g_origGravityScale = CharMove->GravityScale;
            s_gravityOrigCaptured = true;
        }
    }
    if (FlyPlayer && !riskCooling)
    {
        if (Tools::IsPtrValid(CharMove))
        {
            s_flyPlayerWasOn = true;
            CharMove->GravityScale = FlyPlayerValue;
        }
    }
    else if (s_flyPlayerWasOn)
    {
        s_flyPlayerWasOn = false;
        if (Tools::IsPtrValid(CharMove))
            CharMove->GravityScale = 1.0f;
    }

    // Fix #51: stock capture + clean restore for FastParachute (incl. server-distance tolerance fields)
    static bool s_fastParaWasOn = false;
    static bool s_paraStockCaptured = false;
    if (FastParachute && !riskCooling)
    {
        UCharacterParachuteComponent *ParachuteComponent = g_PlayerCharacter->ParachuteComponent;
        if (Tools::IsPtrValid(ParachuteComponent))
        {
            if (!s_paraStockCaptured)
            {
                s_paraStockCaptured = true;
                g_guardParachute = ParachuteComponent;
                g_paraStock = { ParachuteComponent->CurrentFallSpeed, ParachuteComponent->FreeFall_AcceFall,
                    ParachuteComponent->FreeFall_MaxFreeFallSpeed, ParachuteComponent->FreeFall_AcceForward,
                    ParachuteComponent->FreeFall_MaxForwardExtraFallSpeed, ParachuteComponent->Opened_AcceFall,
                    ParachuteComponent->Opened_MaxFreeFallSpeed, ParachuteComponent->Opened_AcceForward,
                    ParachuteComponent->Opened_MaxForwardSpeed, ParachuteComponent->Opened_MaxForwardExtraFallSpeed,
                    ParachuteComponent->AllowMaxDiatanceSqAtServer, ParachuteComponent->MaxZAllowDistance };
            }
            s_fastParaWasOn = true;
            ParachuteComponent->CurrentFallSpeed = 8300;
            ParachuteComponent->FreeFall_AcceFall = 25000;
            ParachuteComponent->FreeFall_MaxFreeFallSpeed = 25000;
            ParachuteComponent->FreeFall_AcceForward = 25000;
            ParachuteComponent->FreeFall_MaxForwardExtraFallSpeed = 25000;
            ParachuteComponent->Opened_AcceFall = 5000;
            ParachuteComponent->Opened_MaxFreeFallSpeed = 5000;
            ParachuteComponent->Opened_AcceForward = 5000;
            ParachuteComponent->Opened_MaxForwardSpeed = 5000;
            ParachuteComponent->Opened_MaxForwardExtraFallSpeed = 5000;
            ParachuteComponent->AllowMaxDiatanceSqAtServer = 40000;
            ParachuteComponent->MaxZAllowDistance = 40000;
        }
    }
    else if (s_fastParaWasOn)
    {
        s_fastParaWasOn = false;
        UCharacterParachuteComponent *ParachuteComponent = g_guardParachute;
        if (Tools::IsPtrValid(ParachuteComponent) && !isObjectInvalid(ParachuteComponent))
        {
            ParachuteComponent->CurrentFallSpeed = g_paraStock.Fall;
            ParachuteComponent->FreeFall_AcceFall = g_paraStock.AccelFall;
            ParachuteComponent->FreeFall_MaxFreeFallSpeed = g_paraStock.MaxFreeFall;
            ParachuteComponent->FreeFall_AcceForward = g_paraStock.AccelFwd;
            ParachuteComponent->FreeFall_MaxForwardExtraFallSpeed = g_paraStock.MaxFwdExtra;
            ParachuteComponent->Opened_AcceFall = g_paraStock.OpenAccelFall;
            ParachuteComponent->Opened_MaxFreeFallSpeed = g_paraStock.OpenMaxFreeFall;
            ParachuteComponent->Opened_AcceForward = g_paraStock.OpenAccelFwd;
            ParachuteComponent->Opened_MaxForwardSpeed = g_paraStock.OpenMaxFwd;
            ParachuteComponent->Opened_MaxForwardExtraFallSpeed = g_paraStock.OpenMaxFwdExtra;
            ParachuteComponent->AllowMaxDiatanceSqAtServer = g_paraStock.AllowMaxDistSq;
            ParachuteComponent->MaxZAllowDistance = g_paraStock.MaxZAllow;
        }
    }

    static bool s_120FpsWasOn = false;
    static bool s_orig120Captured = false;
    static float s_origGusLimit = 0.0f;
    static bool s_origGusVsync = false;
    static unsigned char s_origEngSmooth = 1;
    static unsigned char s_origEngFixed = 0;
    static FFloatRange s_origSmoothRange{};
    static long long s_last120Ms = 0;
    if ((Unlock120FPS && (nowMs - s_last120Ms >= 500 || !s_120FpsWasOn)) || (!Unlock120FPS && s_120FpsWasOn))
    {
        s_last120Ms = nowMs;
        UGameUserSettings *gus = UGameUserSettings::GetGameUserSettings();
        UEngine *eng = GetEngineSafe();
        UWorld *w120 = GetWorld();
        if (!s_orig120Captured)
        {
            s_orig120Captured = true;
            if (Tools::IsPtrValid(gus))
            {
                s_origGusLimit = gus->FrameRateLimit;
                s_origGusVsync = gus->bUseVSync;
            }
            if (Tools::IsPtrValid(eng))
            {
                s_origEngSmooth = eng->bSmoothFrameRate;
                s_origEngFixed = eng->bUseFixedFrameRate;
                s_origSmoothRange = eng->SmoothedFrameRateRange;
            }
        }
        if (Unlock120FPS)
        {
            if (Tools::IsPtrValid(gus))
            {
                gus->FrameRateLimit = 120.0f;
                gus->SetFrameRateLimit(120.0f);
                gus->SetVSyncEnabled(false);
            }
            if (Tools::IsPtrValid(eng))
            {
                eng->bSmoothFrameRate = 1;
                eng->bUseFixedFrameRate = 0;
                eng->SmoothedFrameRateRange.LowerBound.Value = 30.0f;
                eng->SmoothedFrameRateRange.UpperBound.Value = 120.0f;
            }
            if (!s_120FpsWasOn && !isObjectInvalid(w120))
            {
                UKismetSystemLibrary::ExecuteConsoleCommand(w120, FString(L"t.MaxFPS 120"), nullptr);
                UKismetSystemLibrary::ExecuteConsoleCommand(w120, FString(L"r.PUBGDeviceFPSDef 120"), nullptr);
                UKismetSystemLibrary::ExecuteConsoleCommand(w120, FString(L"r.PUBGDeviceFPSLow 120"), nullptr);
                UKismetSystemLibrary::ExecuteConsoleCommand(w120, FString(L"r.PUBGDeviceFPSMid 120"), nullptr);
                UKismetSystemLibrary::ExecuteConsoleCommand(w120, FString(L"r.PUBGDeviceFPSHigh 120"), nullptr);
                UKismetSystemLibrary::ExecuteConsoleCommand(w120, FString(L"r.PUBGDeviceFPSHDR 120"), nullptr);
                UKismetSystemLibrary::ExecuteConsoleCommand(w120, FString(L"r.PUBGDeviceFPSUltralHigh 120"), nullptr);
            }
            s_120FpsWasOn = true;
        }
        else if (s_120FpsWasOn)
        {
            s_120FpsWasOn = false;
            if (Tools::IsPtrValid(gus))
            {
                gus->FrameRateLimit = s_origGusLimit;
                gus->SetFrameRateLimit(s_origGusLimit);
                gus->SetVSyncEnabled(s_origGusVsync);
            }
            if (Tools::IsPtrValid(eng))
            {
                eng->bSmoothFrameRate = s_origEngSmooth;
                eng->bUseFixedFrameRate = s_origEngFixed;
                eng->SmoothedFrameRateRange = s_origSmoothRange;
            }
            if (!isObjectInvalid(w120))
                UKismetSystemLibrary::ExecuteConsoleCommand(w120, FString(L"t.MaxFPS 0"), nullptr);
        }
    }

    // Fix #39: Stronger client-side high-risk hardening on UHiggsBosonComponent.
    // SDK-verified runtime counters/flags that feed server high-risk inspection:
    //   +0x0370 HeartBreaks, +0x03B8 bClientInfoReceived,
    //   +0x03D0 IntegrityItemCheckResultAsBytes, +0x0E10 SecurityCoronaLabClientDataPointer,
    //   +0x0FEC ReceivedRotationModifiedCount, +0x0FF0 ReceivedTranslationModifiedCount.
    {
        static long long s_lastHiggsMs = 0;
        if (nowMs - s_lastHiggsMs >= 500)
        {
            s_lastHiggsMs = nowMs;
            UClass *hbCls = UHiggsBosonComponent::StaticClass();
            UHiggsBosonComponent *hb = hbCls && !isObjectInvalid(g_PlayerCharacter)
                ? (UHiggsBosonComponent *)g_PlayerCharacter->GetComponentByClass(hbCls) : nullptr;
            if (!isObjectInvalid(hb))
            {
                // Fix #42: MinUndilatedFrameTime is a server-validated Corona client-data
                // field (ECoronaClientData enum=4). Flash v1 mutates AWorldSettings+0x0774
                // up to 0.140 (~170x original) -> Corona mismatch / high-risk evidence.
                UWorld *cWorld = GetWorld();
                AWorldSettings *cWS = (Tools::IsPtrValid(cWorld) && Tools::IsPtrValid(cWorld->PersistentLevel))
                    ? cWorld->PersistentLevel->WorldSettings : nullptr;
                if (Tools::IsPtrValid(cWS) && cWS->MinUndilatedFrameTime > 0.01f)
                {
                    char m[160];
                    snprintf(m, sizeof(m), "MinUndilatedFrameTime=%.4f > 0.01 (Corona server-validated field)",
                             (double)cWS->MinUndilatedFrameTime);
                    ban_catch("AWorldSettings+0x774", m);
                }
                uint8_t *base = (uint8_t *)hb;
                uint32_t *heartBreaks = (uint32_t *)(base + 0x0370);
                if (Tools::IsPtrValid(heartBreaks) && *heartBreaks != 0)
                {
                    char m[140]; snprintf(m, sizeof(m), "HeartBreaks=%u", (unsigned)*heartBreaks);
                    ban_catch("UHiggsBosonComponent+0x370", m);
                    *heartBreaks = 0;
                }
                uint8_t *cliRecv = base + 0x03B8;
                if (Tools::IsPtrValid(cliRecv) && *cliRecv == 0)
                    ban_catch("UHiggsBosonComponent+0x3B8", "bClientInfoReceived=0");
                void **coronaPtr = (void **)(base + 0x0E10);
                if (Tools::IsPtrValid(coronaPtr) && *coronaPtr == nullptr)
                    ban_catch("UHiggsBosonComponent+0xE10", "SecurityCoronaLabClientDataPointer=NULL (ClientCoronaDataEmpty)");
                int32_t *rotCnt = (int32_t *)(base + 0x0FEC);
                int32_t *trCnt  = (int32_t *)(base + 0x0FF0);
                if (Tools::IsPtrValid(rotCnt) && *rotCnt > 0)
                {
                    char m[140]; snprintf(m, sizeof(m), "ReceivedRotationModifiedCount=%d", (int)*rotCnt);
                    ban_catch("UHiggsBosonComponent+0xFEC", m);
                    *rotCnt = 0;
                }
                if (Tools::IsPtrValid(trCnt) && *trCnt > 0)
                {
                    char m[140]; snprintf(m, sizeof(m), "ReceivedTranslationModifiedCount=%d", (int)*trCnt);
                    ban_catch("UHiggsBosonComponent+0xFF0", m);
                    *trCnt = 0;
                }
            }
        }
    }

    // Fix #33 (client-data lobby kick): disable "force end/leave when no receive client data"
    // on UBioVehicleMovementComponent (offsets 0x13B6 / 0x13B7 from generated SDK),
    // so missing client-data cycles cannot kick us back to lobby. GameThread + null-guarded.
    {
        static long long s_lastClientDataFixMs = 0;
        if (nowMs - s_lastClientDataFixMs >= 500)
        {
            s_lastClientDataFixMs = nowMs;
            UClass *bioCls = ABioVehicleBase::StaticClass();
            for (auto Actor : GetFrameActors())
            {
                if (isObjectInvalid(Actor) || !bioCls || !Actor->IsA(bioCls))
                    continue;
                auto BioMove = ((ABioVehicleBase *)Actor)->VehicleMovement;
                if (Tools::IsPtrValid(BioMove) && !isObjectInvalid(BioMove))
                {
                    uint8_t *flags = (uint8_t *)((uintptr_t)BioMove + 0x13B6);
                    if (Tools::IsPtrValid(flags))
                    {
                        // Fix #34: catch any termination/force-leave flag before clearing it
                        if (flags[0] || flags[1])
                            ban_catch("UBioVehicleMovementComponent+0x13B6/7",
                                      "termination flag SET: force-end/force-leave no-receive-client-data");
                        flags[0] = 0; // bShouldForceEndWhenNoReceiveClientDataForTimes
                        flags[1] = 0; // bShouldForceLeaveWhenNoReceiveClientDataForTimes
                        // Fix #36: stop the flag at source — disable the force-end timer and
                        // the BioForceEndWhenNoReceiveClientData delegate (0x0D30, 0x10 bytes).
                        float *timeout = (float *)((uintptr_t)BioMove + 0x13B8); // ForceEndWhenNoReceiveClientDataTime
                        if (Tools::IsPtrValid(timeout))
                            *timeout = 3600.0f;
                        uint8_t *delegate = (uint8_t *)((uintptr_t)BioMove + 0x0D30);
                        if (Tools::IsPtrValid(delegate))
                            memset(delegate, 0, 0x10);
                        // Fix #37: catch & clear runtime security-check punishment duration
                        // (UBioVehicleMovementComponent +0x1154, float, from generated SDK).
                        float *punish = (float *)((uintptr_t)BioMove + 0x1154);
                        if (Tools::IsPtrValid(punish) && *punish > 0.0f)
                        {
                            char pmsg[180];
                            snprintf(pmsg, sizeof(pmsg), "SecurityCheckPunishDuration SET: %.1fs", (double)*punish);
                            ban_catch("UBioVehicleMovementComponent+0x1154", pmsg);
                            *punish = 0.0f;
                        }
                    }
                }
            }
        }
    }

    // Iterate real world actors (throttled) instead of casting StaticClass()
    static bool s_noGrassWasOn = false;
    static bool s_noFogWasOn = false;
    static bool s_noSmokeWasOn = false;
    static bool s_blackSkyWasOn = false;
    if (NoGrass || NoFog || NoSmoke || BlackSky ||
        s_noGrassWasOn || s_noFogWasOn || s_noSmokeWasOn || s_blackSkyWasOn)
    {
        long long worldScanInterval = NoSmoke ? 180 : 500;
        if (nowMs - s_lastSlowScanMs >= worldScanInterval ||
            (NoSmoke != s_noSmokeWasOn) || (NoGrass != s_noGrassWasOn) || (NoFog != s_noFogWasOn))
        {
            s_lastSlowScanMs = nowMs;
            s_noGrassWasOn = NoGrass;
            s_noFogWasOn = NoFog;
            s_noSmokeWasOn = NoSmoke;
            s_blackSkyWasOn = BlackSky;
            const auto &Actors = GetFrameActors();
            UClass *skyCls = (BlackSky || s_blackSkyWasOn) ? ASkyAtmosphere::StaticClass() : nullptr;
            UClass *cloudCls = (BlackSky || s_blackSkyWasOn) ? AVolumetricCloud::StaticClass() : nullptr;
            UClass *landscapeCls = (NoGrass || s_noGrassWasOn) ? ALandscapeProxy::StaticClass() : nullptr;
            UClass *fogCls = (NoFog || s_noFogWasOn) ? AExponentialHeightFog::StaticClass() : nullptr;
            UClass *smokeRangeCls = (NoSmoke || s_noSmokeWasOn) ? AASTExtraSmokeRangeActor::StaticClass() : nullptr;
            UClass *emitterCls = (NoSmoke || s_noSmokeWasOn) ? AEmitter::StaticClass() : nullptr;
            UClass *grenadeCls = (NoSmoke || s_noSmokeWasOn) ? ASTExtraGrenadeBase::StaticClass() : nullptr;
            UClass *pickupCls = APickUpWrapperActor::StaticClass();
            for (auto Actor : Actors)
            {
                if (isObjectInvalid(Actor))
                    continue;
                // Fix #54: BlackSky — local render visibility only on AInfo sky/cloud components
                if (skyCls && Actor->IsA(skyCls))
                {
                    auto Sky = (ASkyAtmosphere *)Actor;
                    if (Tools::IsPtrValid(Sky->SkyAtmosphereComponent) && !isObjectInvalid(Sky->SkyAtmosphereComponent))
                        Sky->SkyAtmosphereComponent->SetVisibility(!BlackSky, false);
                }
                if (cloudCls && Actor->IsA(cloudCls))
                {
                    auto Cloud = (AVolumetricCloud *)Actor;
                    if (Tools::IsPtrValid(Cloud->VolumetricCloudComponent) && !isObjectInvalid(Cloud->VolumetricCloudComponent))
                        Cloud->VolumetricCloudComponent->SetVisibility(!BlackSky, false);
                }
                if (landscapeCls && Actor->IsA(landscapeCls))
                {
                    ((ALandscapeProxy *)Actor)->bHasLandscapeGrass = !NoGrass;
                }
                if (fogCls && Actor->IsA(fogCls))
                {
                    auto FogActor = (AExponentialHeightFog *)Actor;
                    if (Tools::IsPtrValid(FogActor->Component) && !isObjectInvalid(FogActor->Component))
                    {
                        FogActor->Component->SetFogMaxOpacity(NoFog ? 0.0f : 1.0f);
                        FogActor->Component->SetFogDensity(NoFog ? 0.0f : 0.02f);
                        FogActor->Component->SetFogHeightFalloff(NoFog ? 0.0f : 0.2f);
                        FogActor->Component->SetFogCutoffDistance(NoFog ? 0.0f : 65536.0f);
                        FogActor->Component->SetStartDistance(0.0f);
                    }
                }
                if ((NoSmoke || s_noSmokeWasOn) && (!pickupCls || !Actor->IsA(pickupCls)))
                {
                    bool isSmokeActor = (smokeRangeCls && Actor->IsA(smokeRangeCls));
                    if (!isSmokeActor && ((emitterCls && Actor->IsA(emitterCls)) || (grenadeCls && Actor->IsA(grenadeCls))))
                    {
                        const char *rn = Actor->NamePrivate.GetName();
                        if (rn && (strstr(rn, "Smoke") != nullptr || strstr(rn, "smoke") != nullptr))
                            isSmokeActor = true;
                    }
                    if (isSmokeActor && Tools::IsPtrValid(Actor->RootComponent))
                    {
                        Actor->RootComponent->SetVisibility(!NoSmoke, true);
                    }
                }
            }
            s_noGrassWasOn = NoGrass;
            s_noFogWasOn = NoFog;
            s_noSmokeWasOn = NoSmoke;
        }
    }

    // Fix #54: GodView — visual camera/mesh offset with stock restore (no Net/server fields)
    static bool s_godViewWasOn = false;
    static bool s_godViewOrigCaptured = false;
    static FVector s_origGodMeshLoc{0.f, 0.f, 0.f}, s_origGodArmLoc{0.f, 0.f, 0.f};
    if (GodView)
    {
        USceneComponent *MeshContainer = g_PlayerCharacter->MeshContainer;
        UCustomSpringArmComponent *SpringArmComp = g_PlayerCharacter->SpringArmComp;
        if (Tools::IsPtrValid(MeshContainer) && Tools::IsPtrValid(SpringArmComp))
        {
            if (!s_godViewOrigCaptured)
            {
                s_origGodMeshLoc = MeshContainer->RelativeLocation;
                s_origGodArmLoc = SpringArmComp->RelativeLocation;
                s_godViewOrigCaptured = true;
            }
            s_godViewWasOn = true;
            MeshContainer->RelativeLocation = s_origGodMeshLoc + FVector{0.f, 0.f, 65.f};
            SpringArmComp->RelativeLocation = s_origGodArmLoc + FVector{0.f, 0.f, 35.f};
        }
    }
    else if (s_godViewWasOn)
    {
        s_godViewWasOn = false;
        USceneComponent *MeshContainer = g_PlayerCharacter->MeshContainer;
        UCustomSpringArmComponent *SpringArmComp = g_PlayerCharacter->SpringArmComp;
        if (Tools::IsPtrValid(MeshContainer)) MeshContainer->RelativeLocation = s_origGodMeshLoc;
        if (Tools::IsPtrValid(SpringArmComp)) SpringArmComp->RelativeLocation = s_origGodArmLoc;
    }

    static bool s_godWasOn = false;
    if (PlayerGodView)
    {
        s_godWasOn = true;
        USceneComponent *MeshContainer = g_PlayerCharacter->MeshContainer;
        UCustomSpringArmComponent *SpringArmComp = g_PlayerCharacter->SpringArmComp;
        if (Tools::IsPtrValid(MeshContainer)) MeshContainer->RelativeLocation.X = 113.f;
        if (Tools::IsPtrValid(SpringArmComp)) SpringArmComp->RelativeLocation.X = 113.f;
    }
    else if (s_godWasOn)
    {
        s_godWasOn = false;
        USceneComponent *MeshContainer = g_PlayerCharacter->MeshContainer;
        UCustomSpringArmComponent *SpringArmComp = g_PlayerCharacter->SpringArmComp;
        if (Tools::IsPtrValid(MeshContainer)) MeshContainer->RelativeLocation.X = 0;
        if (Tools::IsPtrValid(SpringArmComp)) SpringArmComp->RelativeLocation.X = 0;
    }

    static bool s_crossColorWasOn = false;
    static UCrossHairComponent *s_lastCrossComp = nullptr;
    if (XEffect || CrossController)
    {
        auto AHUD = (ASurviveHUD *)(g_PlayerController->MyHUD);
        static float cnt = 0.0f;

        FLinearColor rainbowColors[] = {
            FLinearColor(1.0f, 0.0f, 0.0f, 1.0f),
            FLinearColor(1.0f, 0.5f, 0.0f, 1.0f),
            FLinearColor(1.0f, 1.0f, 0.0f, 1.0f),
            FLinearColor(0.0f, 1.0f, 0.0f, 1.0f),
            FLinearColor(0.0f, 0.0f, 1.0f, 1.0f),
            FLinearColor(0.5f, 0.0f, 1.0f, 1.0f),
            FLinearColor(1.0f, 0.0f, 1.0f, 1.0f)
        };
        int rainbowColorIndex = static_cast<int>(fmod(cnt * XEffectSpeed, 7.0f));
        FLinearColor color1 = rainbowColors[rainbowColorIndex];
        FLinearColor color2 = rainbowColors[(rainbowColorIndex + 1) % 7];
        float t = fmod(cnt * XEffectSpeed, 1.0f);
        FLinearColor rainbowColor(
            color1.R + (color2.R - color1.R) * t,
            color1.G + (color2.G - color1.G) * t,
            color1.B + (color2.B - color1.B) * t,
            1.0f);

        SDK::FLinearColor testColor1(testfuckencolor[0], testfuckencolor[1], testfuckencolor[2], testfuckencolor[3]);
        SDK::FLinearColor testColor2(testfuckencolor2[0], testfuckencolor2[1], testfuckencolor2[2], testfuckencolor2[3]);
        SDK::FLinearColor testColor3(testfuckencolor3[0], testfuckencolor3[1], testfuckencolor3[2], testfuckencolor3[3]);

        if (XEffect && !isObjectInvalid(AHUD))
        {
            float XHitEffectSize = ((float)XEffectSizez * 30.0f);
            auto &IconList = AHUD->HitPerform.IconList;
            if (IconList.Num() > 0 && Tools::IsPtrValid(&IconList[0]))
            {
                for (int i = 0; i < IconList.Num() && i < 4; i++)
                    IconList[i].Offset = XHitEffectSize;
            }
            AHUD->HitPerform.HitHeadDrawColor = (XEffectStyle == 1) ? FLinearColor(1.0f, 0.65f, 0.12f, 1.0f)
                : (XEffectStyle == 2) ? FLinearColor(0.28f, 0.88f, 1.0f, 1.0f)
                : (XEffectStyle == 3) ? FLinearColor(0.55f, 0.94f, 1.0f, 1.0f)
                : (XEffectStyle == 4) ? FLinearColor(0.95f, 0.12f, 0.18f, 1.0f)
                : (HeadRandom ? rainbowColor : testColor1);
            AHUD->HitPerform.HitBodyDrawColor = (XEffectStyle == 1) ? FLinearColor(1.0f, 0.42f, 0.08f, 1.0f)
                : (XEffectStyle == 2) ? FLinearColor(0.18f, 0.72f, 1.0f, 1.0f)
                : (XEffectStyle == 3) ? FLinearColor(0.24f, 0.78f, 1.0f, 1.0f)
                : (XEffectStyle == 4) ? FLinearColor(0.82f, 0.06f, 0.14f, 1.0f)
                : (BodyRandom ? rainbowColor : testColor2);
        }

        if (CrossController)
        {
            s_crossColorWasOn = true;
            FLinearColor activeCross = RgbCross ? rainbowColor : testColor3;
            g_PlayerController->CrossHairColor = activeCross;
            auto wmc = g_PlayerCharacter->WeaponManagerComponent;
            if (Tools::IsPtrValid(wmc))
            {
                auto curWep = (ASTExtraShootWeapon *)wmc->CurrentWeaponReplicated;
                if (!isObjectInvalid(curWep) && Tools::IsPtrValid(curWep->CachedCrossHairComponent))
                {
                    auto chComp = curWep->CachedCrossHairComponent;
                    s_lastCrossComp = chComp;
                    chComp->MainTargetColor = activeCross;
                    chComp->SecondaryTargetColor = activeCross;
                    chComp->WeaponSightLockColor = activeCross;
                    chComp->SetPureCrossHairColor(true);
                }
            }
        }

        cnt = (cnt >= 360.0f) ? 0.0f : (cnt + 0.02f);
    }
    if (!CrossController && s_crossColorWasOn)
    {
        s_crossColorWasOn = false;
        g_PlayerController->CrossHairColor = FLinearColor(1.f, 1.f, 1.f, 1.f);
        if (Tools::IsPtrValid(s_lastCrossComp) && !isObjectInvalid(s_lastCrossComp))
        {
            s_lastCrossComp->MainTargetColor = FLinearColor(1.f, 1.f, 1.f, 1.f);
            s_lastCrossComp->SecondaryTargetColor = FLinearColor(1.f, 1.f, 1.f, 1.f);
            s_lastCrossComp->WeaponSightLockColor = FLinearColor(1.f, 1.f, 1.f, 1.f);
            s_lastCrossComp->SetPureCrossHairColor(false);
        }
        s_lastCrossComp = nullptr;
    }

    bool isCrouch = (g_PlayerCharacter->PoseState == ESTEPoseState::ESTEPoseState__Crouch ||
                     g_PlayerCharacter->PoseState == ESTEPoseState::ESTEPoseState__CrouchSprint);

    static bool s_spinWasOn = false;
    static FRotator s_origMeshRot = {0.f, 0.f, 0.f};
    static float s_spinYaw = 0.0f;
    USceneComponent *SpinMeshContainer = g_PlayerCharacter->MeshContainer;
    if (SpinPlayer && Tools::IsPtrValid(SpinMeshContainer))
    {
        if (!s_spinWasOn)
        {
            s_origMeshRot = SpinMeshContainer->RelativeRotation;
            s_spinYaw = s_origMeshRot.Yaw;
            s_spinWasOn = true;
        }
        if (g_PlayerCharacter->bIsGunADS)
        {
            SpinMeshContainer->RelativeRotation = s_origMeshRot;
        }
        else
        {
            s_spinYaw = fmodf(s_spinYaw + (float)SpinPlayerValue, 360.0f);
            SpinMeshContainer->RelativeRotation = {s_origMeshRot.Pitch, s_spinYaw, s_origMeshRot.Roll};
        }
    }
    else if (s_spinWasOn)
    {
        s_spinWasOn = false;
        if (Tools::IsPtrValid(SpinMeshContainer))
            SpinMeshContainer->RelativeRotation = s_origMeshRot;
    }

    // Fix #52: stock capture + clean restore for ServerFixStucks capsule heights
    static bool s_stuckFixWasOn = false;
    static bool s_stuckStockCaptured = false;
    if (ServerFixStucks && !riskCooling)
    {
        if (!s_stuckStockCaptured)
        {
            s_stuckStockCaptured = true;
            g_origStandHalfHeight = g_PlayerCharacter->StandHalfHeight;
            g_origCrouchHalfHeight = g_PlayerCharacter->CrouchHalfHeight;
        }
        s_stuckFixWasOn = true;
        g_PlayerCharacter->StandHalfHeight = 98.0f;
        g_PlayerCharacter->CrouchHalfHeight = 80.0f;
    }
    else if (s_stuckFixWasOn)
    {
        s_stuckFixWasOn = false;
        g_PlayerCharacter->StandHalfHeight = g_origStandHalfHeight;
        g_PlayerCharacter->CrouchHalfHeight = g_origCrouchHalfHeight;
    }

    static bool s_peekGodWasOn = false;
    if (PeekGod)
    {
        USceneComponent *MeshContainer = g_PlayerCharacter->MeshContainer;
        UCustomSpringArmComponent *SpringArmComp = g_PlayerCharacter->SpringArmComp;
        if (Tools::IsPtrValid(MeshContainer) && Tools::IsPtrValid(SpringArmComp))
        {
            s_peekGodWasOn = true;
            if (g_PlayerCharacter->IsClientPeeking)
            {
                float yOff = g_PlayerCharacter->IsPeekLeft ? -90.f : 90.f;
                MeshContainer->RelativeLocation.Y = yOff;
                SpringArmComp->RelativeLocation.Y = yOff;
            }
            else
            {
                MeshContainer->RelativeLocation.Y = 0.f;
                SpringArmComp->RelativeLocation.Y = 0.f;
            }
        }
    }
    else if (s_peekGodWasOn)
    {
        s_peekGodWasOn = false;
        USceneComponent *MeshContainer = g_PlayerCharacter->MeshContainer;
        UCustomSpringArmComponent *SpringArmComp = g_PlayerCharacter->SpringArmComp;
        if (Tools::IsPtrValid(MeshContainer)) MeshContainer->RelativeLocation.Y = 0.f;
        if (Tools::IsPtrValid(SpringArmComp)) SpringArmComp->RelativeLocation.Y = 0.f;
    }

    static bool s_fastSwitchWasOn = false;
    if (FastSwich && !riskCooling)
    {
        s_fastSwitchWasOn = true;
        g_PlayerCharacter->SwitchWeaponSpeedScale = 200;
    }
    else if (s_fastSwitchWasOn)
    {
        s_fastSwitchWasOn = false;
        g_PlayerCharacter->SwitchWeaponSpeedScale = 1;
    }

    static bool s_fastRunWasOn = false;
    static bool s_speedGuardWasOn = false;
    static USTCharacterMovementComponent *s_lastWalkComp = nullptr;
    static ASTExtraPlayerCharacter *s_lastFastChar = nullptr;
    static float s_origWalkCurveScale = 1.0f;
    static float s_origMaxWalkSpeed = 480.f;
    static float s_origMaxWalkSpeedCrouched = 300.f;
    static float s_origMaxAccel = 2048.f;
    static float s_origHighWalkSpeed = 600.f;
    static float s_origMaxCrouchSpeed = 300.f;
    static float s_origMaxSprintSpeed = 600.f;
    static float s_origMaxSprintCrouchSpeed = 400.f;
    static float s_origSpeedRate = 1.0f;
    static float s_origMaxDecideDelta = 0.0f;
    static unsigned char s_origTimeSpeedCheck = 1;
    static bool s_origAdjustWithSpeed = false;
    static float s_fastRamp = 0.0f;
    static double s_fastPrevTick = 0.0;
    static double s_stallCheckTime = 0.0;
    static FVector s_stallCheckPos{};
    static bool s_stallSampled = false;

    double nowSpeed = GhopOverlay::GetMonotonicSeconds();
    float speedDt = (s_fastPrevTick > 0.0) ? std::max(0.001f, std::min(0.05f, (float)(nowSpeed - s_fastPrevTick))) : 0.016f;
    s_fastPrevTick = nowSpeed;

    bool inVehicle = !isObjectInvalid(g_PlayerCharacter->CurrentVehicle);
    bool combatPause = (g_PlayerCharacter->bIsGunADS || g_PlayerCharacter->bIsWeaponFiring);
    bool falling = (Tools::IsPtrValid(g_PlayerCharacter->CharacterMovement) && g_PlayerCharacter->CharacterMovement->IsFalling());
    bool swimming = (Tools::IsPtrValid(g_PlayerCharacter->CharacterMovement) && g_PlayerCharacter->CharacterMovement->IsSwimming());
    bool proneOrCrawl = (g_PlayerCharacter->PoseState == ESTEPoseState::ESTEPoseState__Prone ||
                         g_PlayerCharacter->PoseState == ESTEPoseState::ESTEPoseState__Crawl);

    USTCharacterMovementComponent *STCharMove = g_PlayerCharacter->STCharacterMovement;
    if (Tools::IsPtrValid(STCharMove) && (s_lastWalkComp != STCharMove || s_lastFastChar != g_PlayerCharacter))
    {
        s_lastWalkComp = STCharMove;
        s_lastFastChar = g_PlayerCharacter;
        s_fastRunWasOn = false;
        s_speedGuardWasOn = false;
        s_fastRamp = 0.0f;
        s_stallSampled = false;
        s_origWalkCurveScale = (STCharMove->WalkSpeedCurveScale > 0.1f) ? STCharMove->WalkSpeedCurveScale : 1.0f;
        s_origMaxWalkSpeed = (STCharMove->MaxWalkSpeed > 100.0f) ? STCharMove->MaxWalkSpeed : 480.0f;
        s_origMaxWalkSpeedCrouched = (STCharMove->MaxWalkSpeedCrouched > 50.0f) ? STCharMove->MaxWalkSpeedCrouched : 300.0f;
        s_origMaxAccel = (STCharMove->MaxAcceleration > 100.0f) ? STCharMove->MaxAcceleration : 2048.0f;
        s_origHighWalkSpeed = (g_PlayerCharacter->HighWalkSpeed > 100.0f) ? g_PlayerCharacter->HighWalkSpeed : 600.0f;
        s_origMaxCrouchSpeed = (g_PlayerCharacter->MaxCrouchSpeed > 50.0f) ? g_PlayerCharacter->MaxCrouchSpeed : 300.0f;
        s_origMaxSprintSpeed = (g_PlayerCharacter->MaxSprintSpeed > 100.0f) ? g_PlayerCharacter->MaxSprintSpeed : 600.0f;
        s_origMaxSprintCrouchSpeed = (g_PlayerCharacter->MaxSprintCrouchSpeed > 50.0f) ? g_PlayerCharacter->MaxSprintCrouchSpeed : 400.0f;
        s_origSpeedRate = (g_PlayerCharacter->SpeedRate > 0.1f) ? g_PlayerCharacter->SpeedRate : 1.0f;
        s_origMaxDecideDelta = STCharMove->MaxDecideClientTimeSpeedDeltaTime;
        s_origTimeSpeedCheck = STCharMove->bUseTimeSpeedAntiCheatCheck;
        s_origAdjustWithSpeed = STCharMove->bAdjustAllowablePositionWithSpeed;
        // Fix #49: mirror stock movement values for CoronaFeatureGuard
        g_guardWalkComp = STCharMove;
        g_origWalkCurveScale = s_origWalkCurveScale;
        g_origMaxWalkSpeed = s_origMaxWalkSpeed;
        g_origMaxWalkSpeedCrouched = s_origMaxWalkSpeedCrouched;
        g_origMaxAccel = s_origMaxAccel;
    }

    if (Tools::IsPtrValid(STCharMove) && s_lastWalkComp == STCharMove)
    {
        if ((FastRun || FlashV1 || AutoSpeedFlash) && !inVehicle)
        {
            s_speedGuardWasOn = true;
            STCharMove->bUseTimeSpeedAntiCheatCheck = 0;
            STCharMove->MaxDecideClientTimeSpeedDeltaTime = std::max(s_origMaxDecideDelta, 0.50f);
            STCharMove->bAdjustAllowablePositionWithSpeed = true;

            // Detect run-in-place / server drag-back stall (velocity active yet XY position frozen)
            if (!falling && !combatPause)
            {
                float vx = STCharMove->Velocity.X, vy = STCharMove->Velocity.Y;
                float velSq = vx * vx + vy * vy;
                FVector curPos = g_PlayerCharacter->K2_GetActorLocation();
                if (velSq > 22500.0f)
                {
                    if (!s_stallSampled)
                    {
                        s_stallSampled = true;
                        s_stallCheckTime = nowSpeed;
                        s_stallCheckPos = curPos;
                    }
                    else if ((nowSpeed - s_stallCheckTime) >= 0.18)
                    {
                        float dx = curPos.X - s_stallCheckPos.X;
                        float dy = curPos.Y - s_stallCheckPos.Y;
                        if ((dx * dx + dy * dy) < 196.0f)
                            g_SpeedSyncCooldownUntil.store(nowSpeed + 0.50, std::memory_order_relaxed);
                        s_stallCheckTime = nowSpeed;
                        s_stallCheckPos = curPos;
                    }
                }
                else
                {
                    s_stallSampled = false;
                }
            }
            else
            {
                s_stallSampled = false;
            }
        }
        else if (s_speedGuardWasOn)
        {
            s_speedGuardWasOn = false;
            s_stallSampled = false;
            STCharMove->bUseTimeSpeedAntiCheatCheck = s_origTimeSpeedCheck;
            STCharMove->MaxDecideClientTimeSpeedDeltaTime = s_origMaxDecideDelta;
            STCharMove->bAdjustAllowablePositionWithSpeed = s_origAdjustWithSpeed;
        }
    }

    bool speedCooling = (nowSpeed < g_SpeedSyncCooldownUntil.load(std::memory_order_relaxed));
    bool safeMoveWindow = !inVehicle && !falling && !swimming && !proneOrCrawl && !combatPause && !speedCooling;
    bool applyFastRun = FastRun && safeMoveWindow && (FastRunMode == 0 || (FastRunMode == 1 && isCrouch));
    // Micro-sync breather prevents ServerMoveBurst rubber-banding at high multipliers (>1.45x)
    bool fastPulseOn = (FastRunValue <= 1.45f) || (fmod(nowSpeed, 0.305) < 0.240);
    if (applyFastRun && fastPulseOn && Tools::IsPtrValid(STCharMove) && s_lastWalkComp == STCharMove)
    {
        s_fastRunWasOn = true;
        s_fastRamp = std::min(1.0f, s_fastRamp + speedDt * 6.5f);
        float mult = 1.0f + (std::max(1.0f, FastRunValue) - 1.0f) * s_fastRamp;
        STCharMove->WalkSpeedCurveScale = s_origWalkCurveScale * mult;
        STCharMove->MaxWalkSpeed = s_origMaxWalkSpeed * mult;
        STCharMove->MaxWalkSpeedCrouched = s_origMaxWalkSpeedCrouched * mult;
        STCharMove->MaxAcceleration = s_origMaxAccel * std::min(mult, 2.2f);
        g_PlayerCharacter->HighWalkSpeed = s_origHighWalkSpeed * mult;
        g_PlayerCharacter->MaxCrouchSpeed = s_origMaxCrouchSpeed * mult;
        g_PlayerCharacter->MaxSprintSpeed = s_origMaxSprintSpeed * mult;
        g_PlayerCharacter->MaxSprintCrouchSpeed = s_origMaxSprintCrouchSpeed * mult;
        g_PlayerCharacter->SpeedRate = s_origSpeedRate * mult;
    }
    else
    {
        if (!applyFastRun)
            s_fastRamp = 0.0f;
        if (s_fastRunWasOn && Tools::IsPtrValid(STCharMove) && s_lastWalkComp == STCharMove)
        {
            s_fastRunWasOn = false;
            STCharMove->WalkSpeedCurveScale = s_origWalkCurveScale;
            STCharMove->MaxWalkSpeed = s_origMaxWalkSpeed;
            STCharMove->MaxWalkSpeedCrouched = s_origMaxWalkSpeedCrouched;
            STCharMove->MaxAcceleration = s_origMaxAccel;
            g_PlayerCharacter->HighWalkSpeed = s_origHighWalkSpeed;
            g_PlayerCharacter->MaxCrouchSpeed = s_origMaxCrouchSpeed;
            g_PlayerCharacter->MaxSprintSpeed = s_origMaxSprintSpeed;
            g_PlayerCharacter->MaxSprintCrouchSpeed = s_origMaxSprintCrouchSpeed;
            g_PlayerCharacter->SpeedRate = s_origSpeedRate;
        }
    }

    static bool s_flashV1WasOn = false;
    static float s_origMinUndilated = 0.0005f;
    static float s_origMaxUndilated = 0.400f;
    static bool s_origFrameCaptured = false;
    {
        UWorld *flashWorld = GetWorld();
        AWorldSettings *worldSettings = (Tools::IsPtrValid(flashWorld) && Tools::IsPtrValid(flashWorld->PersistentLevel))
            ? flashWorld->PersistentLevel->WorldSettings : nullptr;
        if (Tools::IsPtrValid(worldSettings))
        {
            if (!s_origFrameCaptured)
            {
                s_origMinUndilated = (worldSettings->MinUndilatedFrameTime > 0.0f && worldSettings->MinUndilatedFrameTime < 0.02f)
                    ? worldSettings->MinUndilatedFrameTime : 0.0005f;
                s_origMaxUndilated = (worldSettings->MaxUndilatedFrameTime > 0.05f && worldSettings->MaxUndilatedFrameTime <= 2.0f)
                    ? worldSettings->MaxUndilatedFrameTime : 0.400f;
                g_flashOrigMinUndilated = s_origMinUndilated; // Fix #43 shared with Corona guard
                s_origFrameCaptured = true;
            }
            float flashVal = std::max(0.020f, std::min(0.140f, FlashV1Value));
            // Fix #54: AutoSpeedFlash — adapt flash cadence to horizontal speed,
            // capped at 0.042f so it stays inside the safe low-anomaly band.
            if (AutoSpeedFlash)
            {
                FVector fVel = g_PlayerCharacter->GetVelocity();
                float hSpeed = sqrtf(fVel.X * fVel.X + fVel.Y * fVel.Y);
                flashVal = std::max(0.020f, std::min(0.042f, 0.020f + hSpeed / 12000.0f));
            }
            bool flashPulseOn = (flashVal <= 0.042f) || (fmod(nowSpeed, 0.220) < 0.165);
            if ((FlashV1 || AutoSpeedFlash) && safeMoveWindow && !riskCooling && flashPulseOn)
            {
                s_flashV1WasOn = true;
                worldSettings->MaxUndilatedFrameTime = std::max(s_origMaxUndilated, flashVal + 0.01f);
                worldSettings->MinUndilatedFrameTime = flashVal;
                g_flashActiveMinUndilated = flashVal; // Fix #43
            }
            else if (s_flashV1WasOn)
            {
                s_flashV1WasOn = false;
                worldSettings->MinUndilatedFrameTime = s_origMinUndilated;
                worldSettings->MaxUndilatedFrameTime = s_origMaxUndilated;
                g_flashActiveMinUndilated = 0.0f; // Fix #43
            }
        }
    }

    static bool s_slowWasOn = false;
    if (SlowMotion && !riskCooling)
    {
        s_slowWasOn = true;
        ManuelSlow = (SlowMode == 1) ? isCrouch : true;
        g_PlayerCharacter->CustomTimeDilation = ManuelSlow ? SlowMotionValue : 1.000f;
    }
    else if (s_slowWasOn)
    {
        s_slowWasOn = false;
        g_PlayerCharacter->CustomTimeDilation = 1.000f;
    }

    if (MyKill)
    {
        MyKill = false;
        g_PlayerController->RPC_GiveUpGame();
    }
}

void *FeatureThread(void *)
{
    while (true)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

void *MessageThread(void *)
{
    while (true)
    {
        auto t1 = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
 
        int Connections = Auth::ServerConnection();
        if (Connections)
        {
            CustomMessageBox(8, OBFUSCATE("Warning"), OBFUSCATE("Server connection error. \nPlease restart Game"));
        }
        auto td = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() - t1;
        std::this_thread::sleep_for(std::chrono::milliseconds(std::max(std::min(0LL, SLEEP_TIME - td), SLEEP_TIME)));
    }
}


void *(*oProcessEvent)(UObject *pObj, UFunction *pFunc, void *pArgs);
// Fix #43: RAII guard for server-safe Flash v1.
// Fix #49: generalized RAII guard for ALL features that mutate server-validated
// ECoronaClientData fields (Instant Hit, Fast Fire, Slow Motion, Flash v1,
// No Recoil/Spread). During Corona/TSS UFunction sampling, temporarily restore
// stock values so server-bound client data is clean; local features stay active.
struct CoronaFeatureGuard {
    AWorldSettings *ws = nullptr;
    float savedMinUndilated = 0.0f, savedDilation = 1.0f;
    bool wsApplied = false, dilationApplied = false, weaponApplied = false, moveApplied = false,
         gravApplied = false, switchApplied = false, paraApplied = false, stuckApplied = false;
    // saved weapon fields
    float sBulletSpeed, sShootInterval, sLaunchGrav, sMaxDamage, sRecoilKick, sRecoilADS,
          sAnimKick, sAccV, sAccH, sAccRec, sGameDevF, sGameDevA, sAccDev;
    UCurveFloat *sSpeedCurve = nullptr;
    // saved movement fields
    float sWalkCurve, sMaxWalk, sMaxWalkCrouch, sMaxAccel, sGravityScale = 1.0f, sSwitchSpeed = 1.0f;
    FParaStock sPara{};
    float sStand = 0.f, sCrouch = 0.f;

    CoronaFeatureGuard(bool coronaFn) {
        if (!coronaFn) return;

        UWorld *w = GetWorld();
        ws = (Tools::IsPtrValid(w) && Tools::IsPtrValid(w->PersistentLevel))
            ? w->PersistentLevel->WorldSettings : nullptr;
        if (Tools::IsPtrValid(ws) && g_flashActiveMinUndilated > 0.0f) {
            savedMinUndilated = ws->MinUndilatedFrameTime;
            ws->MinUndilatedFrameTime = g_flashOrigMinUndilated;
            wsApplied = true;
        }
        if (!isObjectInvalid(g_PlayerCharacter) && SlowMotion) {
            savedDilation = g_PlayerCharacter->CustomTimeDilation;
            g_PlayerCharacter->CustomTimeDilation = g_origCustomTimeDilation;
            dilationApplied = true;
        }
        UShootWeaponEntity *wp = g_guardWeapon;
        if (!isObjectInvalid(wp) && g_weaponWindowActive) {
            sBulletSpeed = wp->BulletFireSpeed; wp->BulletFireSpeed = g_origBulletFireSpeed;
            sShootInterval = wp->ShootInterval; wp->ShootInterval = g_origShootInterval;
            sLaunchGrav = wp->LaunchGravityScale; wp->LaunchGravityScale = g_origLaunchGravityScale;
            sMaxDamage = wp->MaxDamageRate; wp->MaxDamageRate = g_origMaxDamageRate;
            sSpeedCurve = wp->BulletFireSpeedDistanceCurve; wp->BulletFireSpeedDistanceCurve = g_origSpeedCurve;
            sRecoilKick = wp->RecoilKick; wp->RecoilKick = g_origRecoilKick;
            sRecoilADS = wp->RecoilKickADS; wp->RecoilKickADS = g_origRecoilKickADS;
            sAnimKick = wp->AnimationKick; wp->AnimationKick = g_origAnimKick;
            sAccV = wp->AccessoriesVRecoilFactor; wp->AccessoriesVRecoilFactor = g_origAccVRecoil;
            sAccH = wp->AccessoriesHRecoilFactor; wp->AccessoriesHRecoilFactor = g_origAccHRecoil;
            sAccRec = wp->AccessoriesRecoveryFactor; wp->AccessoriesRecoveryFactor = g_origAccRecovery;
            sGameDevF = wp->GameDeviationFactor; wp->GameDeviationFactor = g_origGameDevFactor;
            sGameDevA = wp->GameDeviationAccuracy; wp->GameDeviationAccuracy = g_origGameDevAccuracy;
            sAccDev = wp->AccessoriesDeviationFactor; wp->AccessoriesDeviationFactor = g_origAccDevFactor;
            weaponApplied = true;
        }
        USTCharacterMovementComponent *walk = g_guardWalkComp;
        if (!isObjectInvalid(walk) && FastRun) {
            sWalkCurve = walk->WalkSpeedCurveScale; walk->WalkSpeedCurveScale = g_origWalkCurveScale;
            sMaxWalk = walk->MaxWalkSpeed; walk->MaxWalkSpeed = g_origMaxWalkSpeed;
            sMaxWalkCrouch = walk->MaxWalkSpeedCrouched; walk->MaxWalkSpeedCrouched = g_origMaxWalkSpeedCrouched;
            sMaxAccel = walk->MaxAcceleration; walk->MaxAcceleration = g_origMaxAccel;
            moveApplied = true;
        }
        UCharacterMovementComponent *cm = g_guardCharMove;
        if (!isObjectInvalid(cm) && FlyPlayer) {
            sGravityScale = cm->GravityScale; cm->GravityScale = g_origGravityScale;
            gravApplied = true;
        }
        if (!isObjectInvalid(g_PlayerCharacter) && FastSwich) {
            static bool s_switchOrigCaptured = false;
            if (!s_switchOrigCaptured) {
                g_origSwitchWeaponSpeedScale = (g_PlayerCharacter->SwitchWeaponSpeedScale > 0.f && g_PlayerCharacter->SwitchWeaponSpeedScale < 20.f)
                    ? g_PlayerCharacter->SwitchWeaponSpeedScale : 1.0f;
                s_switchOrigCaptured = true;
            }
            sSwitchSpeed = g_PlayerCharacter->SwitchWeaponSpeedScale;
            g_PlayerCharacter->SwitchWeaponSpeedScale = g_origSwitchWeaponSpeedScale;
            switchApplied = true;
        }
        UCharacterParachuteComponent *para = g_guardParachute;
        if (!isObjectInvalid(para) && FastParachute) {
            sPara = { para->CurrentFallSpeed, para->FreeFall_AcceFall, para->FreeFall_MaxFreeFallSpeed,
                para->FreeFall_AcceForward, para->FreeFall_MaxForwardExtraFallSpeed, para->Opened_AcceFall,
                para->Opened_MaxFreeFallSpeed, para->Opened_AcceForward, para->Opened_MaxForwardSpeed,
                para->Opened_MaxForwardExtraFallSpeed, para->AllowMaxDiatanceSqAtServer, para->MaxZAllowDistance };
            para->CurrentFallSpeed = g_paraStock.Fall;
            para->FreeFall_AcceFall = g_paraStock.AccelFall;
            para->FreeFall_MaxFreeFallSpeed = g_paraStock.MaxFreeFall;
            para->FreeFall_AcceForward = g_paraStock.AccelFwd;
            para->FreeFall_MaxForwardExtraFallSpeed = g_paraStock.MaxFwdExtra;
            para->Opened_AcceFall = g_paraStock.OpenAccelFall;
            para->Opened_MaxFreeFallSpeed = g_paraStock.OpenMaxFreeFall;
            para->Opened_AcceForward = g_paraStock.OpenAccelFwd;
            para->Opened_MaxForwardSpeed = g_paraStock.OpenMaxFwd;
            para->Opened_MaxForwardExtraFallSpeed = g_paraStock.OpenMaxFwdExtra;
            para->AllowMaxDiatanceSqAtServer = g_paraStock.AllowMaxDistSq;
            para->MaxZAllowDistance = g_paraStock.MaxZAllow;
            paraApplied = true;
        }
        if (!isObjectInvalid(g_PlayerCharacter) && ServerFixStucks) {
            sStand = g_PlayerCharacter->StandHalfHeight;
            sCrouch = g_PlayerCharacter->CrouchHalfHeight;
            g_PlayerCharacter->StandHalfHeight = g_origStandHalfHeight;
            g_PlayerCharacter->CrouchHalfHeight = g_origCrouchHalfHeight;
            stuckApplied = true;
        }
        static long long s_lastGuardLogMs = 0;
        long long nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
        if (nowMs - s_lastGuardLogMs >= 10000) {
            s_lastGuardLogMs = nowMs;
            char m[220];
            snprintf(m, sizeof(m), "CoronaFeatureGuard clean sample (Corona/TSS/Higgs)");
            ban_catch("libUE4.so+ProcessEvent", m);
        }
    }
    ~CoronaFeatureGuard() {
        if (wsApplied && Tools::IsPtrValid(ws)) ws->MinUndilatedFrameTime = savedMinUndilated;
        if (dilationApplied && !isObjectInvalid(g_PlayerCharacter))
            g_PlayerCharacter->CustomTimeDilation = savedDilation;
        UShootWeaponEntity *wp = g_guardWeapon;
        if (weaponApplied && !isObjectInvalid(wp)) {
            wp->BulletFireSpeed = sBulletSpeed; wp->ShootInterval = sShootInterval;
            wp->LaunchGravityScale = sLaunchGrav; wp->MaxDamageRate = sMaxDamage;
            wp->BulletFireSpeedDistanceCurve = sSpeedCurve;
            wp->RecoilKick = sRecoilKick; wp->RecoilKickADS = sRecoilADS;
            wp->AnimationKick = sAnimKick;
            wp->AccessoriesVRecoilFactor = sAccV; wp->AccessoriesHRecoilFactor = sAccH;
            wp->AccessoriesRecoveryFactor = sAccRec;
            wp->GameDeviationFactor = sGameDevF; wp->GameDeviationAccuracy = sGameDevA;
            wp->AccessoriesDeviationFactor = sAccDev;
        }
        USTCharacterMovementComponent *walk = g_guardWalkComp;
        if (moveApplied && !isObjectInvalid(walk)) {
            walk->WalkSpeedCurveScale = sWalkCurve;
            walk->MaxWalkSpeed = sMaxWalk;
            walk->MaxWalkSpeedCrouched = sMaxWalkCrouch;
            walk->MaxAcceleration = sMaxAccel;
        }
        UCharacterMovementComponent *cm = g_guardCharMove;
        if (gravApplied && !isObjectInvalid(cm)) cm->GravityScale = sGravityScale;
        if (switchApplied && !isObjectInvalid(g_PlayerCharacter))
            g_PlayerCharacter->SwitchWeaponSpeedScale = sSwitchSpeed;
        UCharacterParachuteComponent *para = g_guardParachute;
        if (paraApplied && !isObjectInvalid(para)) {
            para->CurrentFallSpeed = sPara.Fall;
            para->FreeFall_AcceFall = sPara.AccelFall;
            para->FreeFall_MaxFreeFallSpeed = sPara.MaxFreeFall;
            para->FreeFall_AcceForward = sPara.AccelFwd;
            para->FreeFall_MaxForwardExtraFallSpeed = sPara.MaxFwdExtra;
            para->Opened_AcceFall = sPara.OpenAccelFall;
            para->Opened_MaxFreeFallSpeed = sPara.OpenMaxFreeFall;
            para->Opened_AcceForward = sPara.OpenAccelFwd;
            para->Opened_MaxForwardSpeed = sPara.OpenMaxFwd;
            para->Opened_MaxForwardExtraFallSpeed = sPara.OpenMaxFwdExtra;
            para->AllowMaxDiatanceSqAtServer = sPara.AllowMaxDistSq;
            para->MaxZAllowDistance = sPara.MaxZAllow;
        }
        if (stuckApplied && !isObjectInvalid(g_PlayerCharacter)) {
            g_PlayerCharacter->StandHalfHeight = sStand;
            g_PlayerCharacter->CrouchHalfHeight = sCrouch;
        }
    }
};

// Fix #59: draw-only Safe Status HUD — read-only diagnostics, zero field mutation.
// Shows 10s correction cooldown and per-weapon aggressive-feature suppression.
static void DrawSafeStatusHUD(int w, int h)
{
    if (!SafeStatusHUD) return;
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    if (!dl) return;
    float cd = RiskCooldown
        ? (float)(g_SpeedSyncCooldownUntil.load(std::memory_order_relaxed) - GhopOverlay::GetMonotonicSeconds())
        : 0.0f;
    float x = 18.0f, y = (float)h * 0.5f - 90.0f;
    const ImU32 col = IM_COL32(120, 230, 255, 235);
    dl->AddText(ImVec2(x, y), SafeMode ? IM_COL32(90, 255, 150, 255) : IM_COL32(255, 210, 90, 255),
        SafeMode ? "SAFE STATUS [SAFE MODE ON]" : "SAFE STATUS");
    char line[160];
    snprintf(line, sizeof(line), "Cooldown: %s", (cd > 0.f) ? "ACTIVE (risky features paused)" : "clear");
    dl->AddText(ImVec2(x, y + 18.f), (cd > 0.f) ? IM_COL32(255, 120, 120, 235) : col, line);
    bool weaponSafe = g_weaponSafeSuppressed.load(std::memory_order_relaxed);
    snprintf(line, sizeof(line), "Weapon: %s",
        weaponSafe ? "PRECISION (InstantHit/FastFire auto-OFF)" : "standard");
    dl->AddText(ImVec2(x, y + 36.f), weaponSafe ? IM_COL32(255, 190, 90, 235) : col, line);
    snprintf(line, sizeof(line), "Aim: Humanize %s | FakeFix %s | 360 %s",
        AimHumanize ? "ON" : "OFF", FixFakeDamage ? "ON" : "OFF", Allow360() ? "ON" : "OFF");
    dl->AddText(ImVec2(x, y + 54.f), col, line);
}

void *hkProcessEvent(UObject *pObj, UFunction *pFunc, void *pArgs)
{
    const char *EngineHUD = ("Function Engine.HUD.ReceiveDrawHUD");
    if (pFunc)
    {
        // Fix #87: guest C++ tick is NOT called on every UFunction! Previously it
        // could fire CallUFuncSafe(SetChannel/Login/ClearLoginResult) REENTRANTLY
        // while UE4 was executing a login/IMSDK/TConnd UFunction -> corrupted the
        // handshake on Guest AND Twitter channels (reason:7 / 101113 / logout success).
        // Now it runs only on ReceiveDrawHUD (GameThread, once per frame).
        const char *fnNmEarly = pFunc->NamePrivate.GetName();
        if (fnNmEarly && strcmp(fnNmEarly, "ReceiveDrawHUD") == 0)
        {
            if (GuestSys::NeedsGameThreadTick())
                GuestSys::TickNativeOnGameThread(GetWorld(), !isObjectInvalid(g_PlayerCharacter) && !isObjectInvalid(g_PlayerController));
            if (GuestSkipTraining)
                GuestSys::SuppressControllerNewbieComp(g_PlayerController);
        }

        // Zero-alloc pre-filter on UFunction::NamePrivate + OuterPrivate before building GetFullName()
        const char *fnNm = pFunc->NamePrivate.GetName();
        const char *outNm = (Tools::IsPtrValid(pFunc->OuterPrivate)) ? pFunc->OuterPrivate->NamePrivate.GetName() : "";
        if (GuestSkipTraining && fnNm && GuestSys::PreProcessEventSkipTraining(pObj, fnNm, outNm, pArgs))
            return nullptr;
        // Fix #49: Corona/TSS client-data sampling must be intercepted whenever ANY
        // feature mutating server-validated ECoronaClientData fields is active.
        bool featureRiskActive = (InstantHit || FastShoot || SlowMotion || FlashV1 || AutoSpeedFlash || NoRecoil ||
                                  NoSpread || FastRun || FlyPlayer || FastSwich ||
                                  FastParachute || ServerFixStucks);
        // Fix #61: server-bound Eigeninfo / SKD / device-feature / position-correction
        // UFunctions ALSO sample live gameplay fields — guard must cover them too.
        bool coronaFn = featureRiskActive && (
            (fnNm && (strstr(fnNm, "Integrity") != nullptr || strstr(fnNm, "TickEncrypt") != nullptr ||
                      strstr(fnNm, "Corona") != nullptr || strstr(fnNm, "Higgs") != nullptr ||
                      strstr(fnNm, "EigenArray") != nullptr ||
                      strstr(fnNm, "SendEigeninfo") != nullptr ||
                      strstr(fnNm, "SaveSendEigeninfo") != nullptr ||
                      strstr(fnNm, "SendSkdData") != nullptr ||
                      strstr(fnNm, "DeviceFeature") != nullptr ||
                      strstr(fnNm, "UserTag4Lua") != nullptr ||
                      strstr(fnNm, "OnRecvData_LuaState") != nullptr ||
                      strstr(fnNm, "AdjustPosition") != nullptr)) ||
            (outNm && (strstr(outNm, "HiggsBoson") != nullptr || strstr(outNm, "Corona") != nullptr ||
                       strstr(outNm, "TssManager") != nullptr))
        );
        bool maybeInteresting = (fnNm && (
            strcmp(fnNm, "ReceiveDrawHUD") == 0 ||
            strcmp(fnNm, "UpdateVolleyShootParameters") == 0 ||
            strstr(fnNm, "Helpshift") != nullptr ||
            strstr(fnNm, "ReportPlayerKillFlow") != nullptr ||
            strcmp(fnNm, "ImprisonmentTeammate") == 0 ||
            strstr(fnNm, "AdjustPosition") != nullptr ||
            strcmp(fnNm, "ClientOnDamageToOther") == 0 ||
            strstr(fnNm, "EigenArray") != nullptr ||
            strstr(fnNm, "SendEigeninfo") != nullptr ||
            strstr(fnNm, "SaveSendEigeninfo") != nullptr ||
            strstr(fnNm, "SendSkdData") != nullptr ||
            strcmp(fnNm, "InvokeSDKIoctl") == 0 ||
            strstr(fnNm, "DeviceFeature") != nullptr ||
            strstr(fnNm, "UserTag4Lua") != nullptr ||
            strcmp(fnNm, "OnRecvData_LuaState") == 0
        )) || (outNm && (
            strstr(outNm, "TssManager") != nullptr ||
            strstr(outNm, "Helpshift") != nullptr
        )) || coronaFn;

        if (!maybeInteresting)
            return oProcessEvent(pObj, pFunc, pArgs);

        // Fix #49: established BEFORE any UFunction original call in this hook so
        // every server-bound client-data sample sees stock ECoronaClientData values.
        CoronaFeatureGuard coronaGuard(coronaFn);

        // Fix #35 (Ghidra + SDK verified): neutralize all Helpshift support UFunctions.
        // Java HSMainActivity.onStart crashes with NPE on background resume
        // (FragmentActivity.onStart -> MainThread-UE4 FATAL EXCEPTION -> lobby kick).
        // Blocks: HelpshiftShowFAQs*, HelpshiftShowConversion*, HelpshiftUpload*,
        // HelpshiftRequestUnreadMessagesCount, IsHelpshiftEnable* (returns false).
        std::string hsFull = pFunc->GetFullName();
        if (hsFull.find("Helpshift") != std::string::npos)
        {
            if (hsFull.find("IsHelpshiftEnable") != std::string::npos && pArgs)
                *reinterpret_cast<uint8_t *>(pArgs) = 0;   // bool return = false
            char hsMsg[220];
            snprintf(hsMsg, sizeof(hsMsg), "Helpshift UFunction blocked: %s", hsFull.c_str());
            ban_fire("libUE4.so+ProcessEvent", hsMsg);
            return nullptr;
        }

        // Fix #44 (end-to-end verified): enemy-report / complaint kill-flow shield.
        // Enemy pressing Report goes enemy-client -> server (cannot be blocked locally).
        // Server then invokes RPC_Client_ReportPlayerKillFlow / ReportPlayerKillFlow /
        // ImprisonmentTeammate(bIscomplaint=true) on OUR client. Block ONLY those
        // client-side kill-flow UFunctions; do NOT block ReportPlayers/ImprisonmentReport
        // so normal reporting/ack protocol is not starved.
        if (hsFull.find("RPC_Client_ReportPlayerKillFlow") != std::string::npos ||
            hsFull.find("SecuryInfoComponent.ReportPlayerKillFlow") != std::string::npos)
        {
            ban_catch("libUE4.so+ProcessEvent", ("enemy-report kill flow blocked: " + hsFull).c_str());
            return nullptr;
        }
        if (hsFull.find("SecurityImprisonComp.ImprisonmentTeammate") != std::string::npos && pArgs)
        {
            // Params: uint64 PlayerUID @0, bool bIscomplaint @8
            if (*reinterpret_cast<uint8_t *>((uintptr_t)pArgs + 8))
            {
                ban_catch("libUE4.so+ProcessEvent", "complaint-based imprisonment blocked");
                return nullptr;
            }
        }

        // Fix #38 (library-level, Ghidra + SDK verified): TSS Eigeninfo / high-risk
        // verification control WITHOUT starving client data.
        // UTssManager UFunctions: EigenArrayObfuscationVerify_LuaState returns int in
        // params.ReturnValue (offset 0 of pArgs); force 1 (verified) so eigenvalue
        // mismatch cannot trigger "high risk / frozen for inspection".
        // SendEigeninfoData / SaveSendEigeninfoCode still call original (client data
        // stays alive) and normalize ReturnValue to 0 (success).
        if (hsFull.find("Function Client.TssManager.") != std::string::npos)
        {
            // Fix #88: MONITOR-ONLY Eigeninfo / SKD (no forced result, no ReturnValue
            // normalization). Previously forcing EigenArrayObfuscationVerify -> 1 while
            // SendEigeninfo* sent real client data produced a claim-vs-data mismatch that
            // server integrity flags as reason:7 on BOTH Guest and Twitter logins, and
            // remained active even with BANFIX_ENABLE_ALL=0 (vanilla native patches OFF).
            if (hsFull.find("EigenArrayObfuscationVerify_LuaState") != std::string::npos)
            {
                void *r = oProcessEvent(pObj, pFunc, pArgs);
                char m[140];
                snprintf(m, sizeof(m), "EigenArrayObfuscationVerify result=%d (monitor-only)",
                         pArgs ? (int)*reinterpret_cast<int32_t *>(pArgs) : -1);
                ban_fire("libUE4.so+ProcessEvent", m);
                return r;
            }
            if (hsFull.find("SendEigeninfoData_LuaState") != std::string::npos ||
                hsFull.find("SaveSendEigeninfoCode_LuaState") != std::string::npos ||
                hsFull.find("SendSkdData_LuaState") != std::string::npos)
            {
                ban_fire("libUE4.so+ProcessEvent", (hsFull + " (original, result untouched)").c_str());
                return oProcessEvent(pObj, pFunc, pArgs);
            }
            // Fix #39: visibility into remaining TSS calls (no starvation, no alteration)
            if (hsFull.find("InvokeSDKIoctl") != std::string::npos && pArgs)
            {
                char m[140];
                snprintf(m, sizeof(m), "InvokeSDKIoctl cmd=%d", (int)*reinterpret_cast<int32_t *>(pArgs));
                ban_fire("libUE4.so+ProcessEvent", m);
            }
            else if (hsFull.find("GetDeviceFeature_LuaState") != std::string::npos ||
                     hsFull.find("GetUserTag4Lua_LuaState") != std::string::npos ||
                     hsFull.find("OnRecvData_LuaState") != std::string::npos)
            {
                ban_fire("libUE4.so+ProcessEvent", hsFull.c_str());
            }
        }

        if (hsFull == EngineHUD)
        {
            AHUD *pHUD = (AHUD *)pObj;
            if (pHUD)
            {
                auto Params = (AHUD_ReceiveDrawHUD_Params *)pArgs;
                if (Params)
                {
                    ProcessEventModule(pHUD, Params->SizeX, Params->SizeY);
                }
            }
        }
    

    if (!isObjectInvalid(g_PlayerCharacter) && !isObjectInvalid(g_PlayerController) && AimEnable && (AimMode == 1 || AimMode == 3) &&
        hsFull.find("UpdateVolleyShootParameters") != string::npos)
    {
        auto params = (USTExtraShootWeaponComponent_UpdateVolleyShootParameters_Params *)pArgs;
        ASTExtraPlayerCharacter *Target = Tools::IsPtrValid(params) ? GetBestLineTarget() : nullptr;
        FVector TargetAimPosition{};
        bool hasTarget = false;

        if (!isObjectInvalid(Target))
        {
            auto WeaponMgr = g_PlayerCharacter->WeaponManagerComponent;
            auto CurrentWeaponReplicated = Tools::IsPtrValid(WeaponMgr) ? (ASTExtraShootWeapon *)WeaponMgr->CurrentWeaponReplicated : nullptr;
            if (!isObjectInvalid(CurrentWeaponReplicated))
            {
                CurrentWeaponReplicated->ShootMode = EShootWeaponShootMode::SWST_TraceTarget;
                float BulletFireSpeed = CurrentWeaponReplicated->GetBulletFireSpeedFromEntity();
                FVector candidatePos{};
                if (ComputeTargetAimPos(Target, BulletFireSpeed, candidatePos))
                {
                    bool allowShotLock = true;
                    if (FixFakeDamage && !VisCheck && !AutoSilentGodView)
                    {
                        FVector losOrigin = params->StartLoc;
                        if (losOrigin.X == 0.f && losOrigin.Y == 0.f && losOrigin.Z == 0.f && Tools::IsPtrValid(g_PlayerController->PlayerCameraManager))
                            losOrigin = g_PlayerController->PlayerCameraManager->CameraCache.POV.Location;
                        allowShotLock = g_PlayerController->LineOfSightTo(Target, losOrigin, true);
                    }
                    if (allowShotLock)
                    {
                        TargetAimPosition = candidatePos;
                        hasTarget = true;
                        params->TargetLoc = TargetAimPosition;
                    }
                }
            }
        }

        void *ret = oProcessEvent(pObj, pFunc, pArgs);
        if (hasTarget)
        {
            FVector origin = params->StartLoc;
            if (origin.X == 0.f && origin.Y == 0.f && origin.Z == 0.f && Tools::IsPtrValid(g_PlayerController->PlayerCameraManager))
                origin = g_PlayerController->PlayerCameraManager->CameraCache.POV.Location;

            ApplyAimHumanize(origin, TargetAimPosition); // Fix #55
            FVector dir = TargetAimPosition - origin;
            float len = std::sqrt(dir.X * dir.X + dir.Y * dir.Y + dir.Z * dir.Z);
            if (len > 0.001f)
            {
                dir.X /= len;
                dir.Y /= len;
                dir.Z /= len;
            }
            params->BulletDir = dir;
            params->BulletRot = MakeRotFromX(dir);

            static long long s_lastAim1LogMs = 0;
            long long nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
            if (nowMs - s_lastAim1LogMs >= 1000)
            {
                s_lastAim1LogMs = nowMs;
                __android_log_print(ANDROID_LOG_INFO, "GhopGhop", "[Aim%d] UpdateVolley locked dist=%.1fm", AimMode, g_PlayerCharacter->GetDistanceTo(Target) / 100.f);
            }
        }
        return ret;
    }

    // Fix #57: Correction Auto-Cooldown — on any server position correction, pause
    // risky feature mutations for 10s (all have clean restore branches) so the
    // server sees stock values instead of repeated mismatches.
    if (RiskCooldown &&
        (FastRun || FlashV1 || AutoSpeedFlash || InstantHit || FastShoot || SlowMotion || NoRecoil || NoSpread ||
         FastSwich || FastParachute || ServerFixStucks || FlyPlayer) &&
        (hsFull.find("ClientAdjustPosition") != std::string::npos ||
         hsFull.find("ClientVeryShortAdjustPosition") != std::string::npos))
    {
        g_SpeedSyncCooldownUntil.store(GhopOverlay::GetMonotonicSeconds() + 10.0, std::memory_order_relaxed);
        ban_catch("libUE4.so+ProcessEvent", "Correction auto-cooldown 10s (risky features paused)");
    }

    if (!isObjectInvalid(g_PlayerCharacter) && !isObjectInvalid(g_PlayerController) && (ShowDamage || XEffect) &&
        hsFull.find("ClientOnDamageToOther") != std::string::npos)
    {
        ASTExtraPlayerController *localController = (ASTExtraPlayerController *)pObj;
        auto Params = (ASTExtraPlayerController_ClientOnDamageToOther_Params *)pArgs;
        if (!isObjectInvalid(localController) && Tools::IsPtrValid(Params))
        {
            auto damage = Params->_DamageToOther;
            auto HUD = (ASurviveHUD *)localController->MyHUD;
            bool isHead = (damage >= 42.0f);
            if (!isObjectInvalid(HUD))
            {
                if (HUD->HitPerform.IsHeadShot)
                    isHead = true;
                if (ShowDamage)
                    HUD->AddHitDamageNumberWithConfig(damage, g_PlayerCharacter, g_PlayerController, 0, 1, 1, 1);
            }
            if (XEffect)
            {
                bool hasW = false;
                FVector hitWp{};
                ASTExtraPlayerCharacter *hitTgt = GetBestLineTarget();
                if (!isObjectInvalid(hitTgt) && Tools::IsPtrValid(hitTgt->RootComponent))
                {
                    hitWp = hitTgt->K2_GetActorLocation();
                    hitWp.Z += (isHead ? 62.0f : 32.0f);
                    hasW = true;
                }
                GhopOverlay::TriggerHitFx(damage, isHead, hasW, hitWp.X, hitWp.Y, hitWp.Z);
            }
        }
    }
}
    if (GuestSkipTraining && pFunc)
    {
        const char *fnPost = pFunc->NamePrivate.GetName();
        const char *outPost = (Tools::IsPtrValid(pFunc->OuterPrivate)) ? pFunc->OuterPrivate->NamePrivate.GetName() : "";
        if (fnPost && (strcmp(fnPost, "GetIsAllowNewGuide") == 0 ||
                       strcmp(fnPost, "GetIsAllowLuaNewGuide") == 0 ||
                       (strcmp(fnPost, "InitComponent") == 0 && outPost && strcmp(outPost, "NewbieGuideComponent") == 0)))
        {
            void *ret = oProcessEvent(pObj, pFunc, pArgs);
            GuestSys::PostProcessEventSkipTraining(pObj, fnPost, outPost, pArgs);
            return ret;
        }
    }
    return oProcessEvent(pObj, pFunc, pArgs);
}

void *main_thread(void *) {
    install_full_fix(nullptr);
    GuestSys::InitOnStartup();

    while (!UE4) {
    UE4 = Tools::GetBaseAddress("libUE4.so");
    sleep(1);
    }

    while (!SDK::FName::GNames) {
    SDK::FName::GNames = GetGNames();
    sleep(1);
    }

    while (!SDK::UObject::GUObjectArray) {
    SDK::UObject::GUObjectArray = GetGUObjectArray();
    sleep(1);
    }

    while (!g_App) {
    g_App = *(android_app **)(UE4 + GNativeAndroidApp_Offset);
    sleep(1);
    }

    if (g_App && g_App->activity && g_App->activity->vm) {
    TlgLogger::setVM(g_App->activity->vm);
    }

    // Fix #46: idempotent hook install — double DobbyHook on the same target
    // corrupts Dobby's internal heap and produces "Invalid ... passed to free"
    // -> SIGABRT (sig=6) seen in ADB 18:40 / 18:52.
    static bool s_hookedInput = false, s_hookedEgl = false, s_hookedProcessEvent = false;
    void *libAndroid = dlopen(OBFUSCATE("libandroid.so"), 4);
    if (libAndroid && !s_hookedInput) {
        void *symEvent = dlsym(libAndroid, OBFUSCATE("AInputQueue_getEvent"));
        if (symEvent) {
            DobbyHook(symEvent, (void *)hooked_AInputQueue_getEvent, (void **)&orig_AInputQueue_getEvent);
            s_hookedInput = true;
        }
    }
    
    void* eglSwapFunc = dlsym(RTLD_NEXT, "eglSwapBuffers");
    if (eglSwapFunc && !s_hookedEgl) {
        Tools::Hook((void *)eglSwapFunc, (void *)_eglSwapBuffers, (void **)&orig_eglSwapBuffers);
        s_hookedEgl = true;
    }
    
    if (!s_hookedProcessEvent) {
        Tools::Hook((void *)(UE4 + ProcessEvent_Offset), (void *)hkProcessEvent, (void **)&oProcessEvent);
        s_hookedProcessEvent = true;
    }
    // Fix #30: SIGBUS root cause was the misaligned +0x42 vtable call inside
    // hsub_7E67494 (now pure no-orig 999). Gameplay hooks restored ON.
#ifndef HOOK_UPDATEVOLLEY
#define HOOK_UPDATEVOLLEY 1
#endif
#ifndef HOOK_SHOOTBULLETINNER
#define HOOK_SHOOTBULLETINNER 1
#endif
#ifndef HOOK_GETMUZZLETRANSFORM
#define HOOK_GETMUZZLETRANSFORM 1
#endif
#if HOOK_UPDATEVOLLEY
    static bool s_hookedVolley = false;
    if (!s_hookedVolley) {
        Tools::Hook((void *)(UE4 + UpdateVolley), (void *)hUpdateVolley, (void **)&oUpdateVolley);
        s_hookedVolley = true;
    }
#endif
#if HOOK_SHOOTBULLETINNER
    static bool s_hookedShootInner = false;
    if (!s_hookedShootInner) {
        Tools::Hook((void *)(UE4 + ShootBulletInner_Offset), (void *)hShootBulletInner, (void **)&oShootBulletInner);
        s_hookedShootInner = true;
    }
#endif
#if HOOK_GETMUZZLETRANSFORM
    static bool s_hookedMuzzle = false;
    if (!s_hookedMuzzle) {
        Tools::Hook((void *)(UE4 + GetMuzzleTransform_Offset), (void *)GetMuzzleTransform, (void **)&O_GetMuzzleTransform);
        s_hookedMuzzle = true;
    }
#endif
    GhopCrash::install();
    __android_log_print(ANDROID_LOG_INFO, "GhopGhop", "main_thread: hooks + GhopCrash armed (UE4=0x%lx)", (unsigned long)UE4);
    GhopDebug::log(1, "main_thread: hooks + GhopCrash armed (UE4=0x%lx)", (unsigned long)UE4);
    
    pthread_t GameInfo;
    pthread_t Memory;
    pthread_t Message;
    pthread_t OverlayTid;
    pthread_create(&GameInfo, 0, GameInformation, 0);
    pthread_create(&Message, 0, MessageThread, 0);
    pthread_create(&Memory, 0, FeatureThread, 0);
    pthread_create(&OverlayTid, 0, OverlayThread, 0);
    pthread_detach(OverlayTid);
    return 0;
    }

    __attribute__((constructor)) void _init() {
    pthread_t Main;
    pthread_create(&Main, NULL, main_thread, NULL);
    }
