#pragma clang diagnostic push
#pragma ide diagnostic ignored "cppcoreguidelines-narrowing-conversions"
#include <list>
#include <vector>
#include <string>
#include <thread>
#include <cstring>
#include <jni.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>
#include <pthread.h>
#include <cstdio>
#include <ctime>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <time.h>
#include <cstdlib>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <sys/mman.h>
#include <linux/memfd.h>
#include <sys/prctl.h>
#include "AImGui/GhopOverlaySync.hpp"
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <linux/ptrace.h>
#include <sys/prctl.h>
#include "AImGui/GhopOverlaySync.hpp"
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <linux/ptrace.h>
#define norvalue MADV_SEQUENTIAL|MADV_WILLNEED|MADV_DONTFORK|MADV_DODUMP
#include "VOIDAdmin/Substrate/SubstrateHook.h"
#include "VOIDAdmin/KittyMemory/MemoryPatch.h"
#include "VOIDAdmin/Logger.h"
#include "VOIDAdmin/Utils.h"
#include "VOIDAdmin/Macros.h"

ImDrawList *pImGuiDraw;

using namespace SDK;

android_app *g_App = 0;

uintptr_t UE4;
uintptr_t ANOGS;
uintptr_t ANORT;

ImFont *font2 = nullptr;

std::string classname = "";
std::string Text = "";
FVector HeadPos;
FVector Head;
FVector Chest;
FVector Pelvis;
FVector lSholder;
FVector rSholder;
FVector lElbow;
FVector rElbow;
FVector lWrist;
FVector rWrist;
FVector lThigh;
FVector rThigh;
FVector lKnee;
FVector rKnee;
FVector lAnkle;
FVector rAnkle;
FVector NearestARAddress;
FVector TmpNearestARAddress;
FVector Screen;
int distanceX;

using namespace std;

std::string isMatchFinish;
float DistanceTravelled = 0;
float GameInfovelocity = 0;
string Textt3 = "";
string Textt4 = "";
string Textt5 = "";
string Textt6 = "";
string Textt2 = "";
string TexttPlane = "";
int alivePlayerNum = 0;
int aliveTeamNum = 0;
int PlayerPlane = 0;
int OnlinePlayer = 0;
int playerPerTeam = 0;
int MyKills = 0;
std::string MyName = "";

using json = nlohmann::json;


#define IM_PI 3.14159265358979323846f
#define RAD2DEG(x) ((float)(x) * (float)(180.f / IM_PI))
#define DEG2RAD(x) ((float)(x) * (float)(IM_PI / 180.f))
#define SLEEP_TIME 1000LL / 60LL
#define W2S(w, s) UGameplayStatics::ProjectWorldToScreen(localController, w, true, s)


namespace Magic
{
    float X;
    float Y;
    float Z;

    uintptr_t Mesh_offset = 0x510;          // ACharacter::Mesh
    uintptr_t SkeletalMesh_Offset = 0xA20;  // USkinnedMeshComponent::SkeletalMesh
    uintptr_t Asset_Offset = 0x138;         // USkeletalMesh::PhysicsAsset
    uintptr_t ArraySkeletal = 0x38;         // UPhysicsAsset::SkeletalBodySetups.Data
    uintptr_t BoxElems_Offset = 0x58;       // UBodySetup::AggGeom (0x28) + BoxElems (0x30)
    uintptr_t Center = 0x80;                // FKBoxElem::Center
    uintptr_t Xpos = 0x98;                  // FKBoxElem::X
    uintptr_t Ypos = 0x9C;                  // FKBoxElem::Y
    uintptr_t Zpos = 0xA0;                  // FKBoxElem::Z
}

namespace HitEffect
{
    uintptr_t HitPerform = 0x618;           // ASurviveHUD::HitPerform
    uintptr_t MyHUD = 0x540;                // APlayerController::MyHUD
    uintptr_t Xpoz = 0xC;
    uintptr_t Ypoz = 0x48;
    uintptr_t Z1poz = 0x84;
    uintptr_t Z2poz = 0xC0;
}

namespace Speed
{
    uintptr_t GameGL = 0x6069AB8;           // Flash_Speed_Offset (4.7.0)
    uintptr_t MoveGL = 0x606997C;           // Flash_Speed2_Offset (4.7.0)
}

namespace BulletTrack
{
    uintptr_t InnerIndexOffset = 0x2A4;
}

namespace SGV {
    constexpr size_t AutoStandIndex = 310;
}


class PMemory {
public:
  template<typename T>
  static T vm_rpm_ptr(uintptr_t address) {
    return *reinterpret_cast<T*>(address);
  }
};


std::u16string ConvertToUTF16(const std::string &str)
{
    std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t> converter;
    return converter.from_bytes(str);
}


std::string generate_random_uuid() {
    std::srand(std::time(0));
    std::string uuid;
    for (int i = 0; i < 8; i++) {
        uuid += std::to_string(std::rand());
    }
    return uuid.substr(0, 8) + "-" + uuid.substr(8, 4) + "-" + 
           uuid.substr(12, 4) + "-" + uuid.substr(16, 4) + "-" + 
           uuid.substr(20, 12);
}

#define CREATE_COLOR(r, g, b, a) new float[4]{(float)r, (float)g, (float)b, (float)a};


ImVec4 to_vec4(float r, float g, float b, float a)
{
    return ImVec4(r / 255.0, g / 255.0, b / 255.0, a / 255.0);
}

bool WriteAddr(void *addr, void *buffer, size_t length)
{
    unsigned long page_size = sysconf(_SC_PAGESIZE);
    unsigned long size = page_size * sizeof(uintptr_t);
    return mprotect((void *)((uintptr_t)addr - ((uintptr_t)addr % page_size) - page_size),
                    (size_t)size, PROT_EXEC | PROT_READ | PROT_WRITE) == 0 &&
           memcpy(addr, buffer, length) != 0;
}


int WriteFloat(long int addr, float value)
{
    Tools::WriteAddr((void *)(addr), (void *)&value, 4);
    return 0;
}	
	
	
int32_t ToColor(float *col)
{
    return ImGui::ColorConvertFloat4ToU32(*(ImVec4 *)(col));
}

FVector CalculateWeaponMuzzlePosition(const FVector &weaponLocation, const FRotator &weaponRotation, float weaponBodyLength)
{

    float radPitch = weaponRotation.Pitch * (3.14159265358979323846 / 180.0f);
    float radYaw = weaponRotation.Yaw * (3.14159265358979323846 / 180.0f);

    float forwardX = std::cos(radPitch) * std::cos(radYaw);
    float forwardY = std::cos(radPitch) * std::sin(radYaw);
    float forwardZ = std::sin(radPitch);

    FVector muzzlePosition = {
        weaponLocation.X + forwardX * weaponBodyLength,
        weaponLocation.Y + forwardY * weaponBodyLength,
        weaponLocation.Z + forwardZ * weaponBodyLength};

    return muzzlePosition;
}

SDK::FVector SubtractVectors(SDK::FVector a, SDK::FVector b)
{
    SDK::FVector result;
    result.X = a.X - b.X;
    result.Y = a.Y - b.Y;
    result.Z = a.Z - b.Z;
    return result;
}

SDK::FVector AddVectors(SDK::FVector a, SDK::FVector b)
{
    SDK::FVector result;
    result.X = a.X + b.X;
    result.Y = a.Y + b.Y;
    result.Z = a.Z + b.Z;
    return result;
}

SDK::FVector MultiplyVectorFloat(SDK::FVector a, float scalar)
{
    SDK::FVector result;
    result.X = a.X * scalar;
    result.Y = a.Y * scalar;
    result.Z = a.Z * scalar;
    return result;
}
FRotator VectorToRotator(FVector rotation)
{
    float hyp = sqrt(rotation.X * rotation.X + rotation.Y * rotation.Y);

    FRotator newViewAngle = {0};
    newViewAngle.Pitch = -atan(rotation.Z / hyp) * (180.f / (float)3.14159265358979323846);
    newViewAngle.Yaw = atan(rotation.Y / rotation.X) * (180.f / (float)3.14159265358979323846);
    newViewAngle.Roll = (float)0.f;

    if (rotation.X >= 0.f)
        newViewAngle.Yaw += 180.0f;

    return newViewAngle;
}
                        
 
FRotator ToRotator(FVector local, FVector target)
{
    FVector rotation = UKismetMathLibrary::Subtract_VectorVector(local, target);

    float hyp = sqrt(rotation.X * rotation.X + rotation.Y * rotation.Y);

    FRotator newViewAngle = {0};
    newViewAngle.Pitch = -atan(rotation.Z / hyp) * (180.f / (float)3.14159265358979323846);
    newViewAngle.Yaw = atan(rotation.Y / rotation.X) * (180.f / (float)3.14159265358979323846);
    newViewAngle.Roll = (float)0.f;

    if (rotation.X >= 0.f)
        newViewAngle.Yaw += 180.0f;

    return newViewAngle;
}

FVector Minus_VectorVector(const FVector &A, const FVector &B)
{
    return FVector{A.X - B.X, A.Y - B.Y, A.Z - B.Z};
}

FVector WorldToRadar(float Yaw, FVector Origin, FVector LocalOrigin, float PosX, float PosY, Vector3 Size, bool &outbuff)
{
    bool flag = false;
    double num = (double)Yaw;
    double num2 = num * 0.017453292519943295;
    float num3 = (float)std::cos(num2);
    float num4 = (float)std::sin(num2);
    float num5 = Origin.X - LocalOrigin.X;
    float num6 = Origin.Y - LocalOrigin.Y;
    struct FVector Xector;
    Xector.X = (num6 * num3 - num5 * num4) / 150.f;
    Xector.Y = (num5 * num3 + num6 * num4) / 150.f;
    struct FVector Xector2;
    Xector2.X = Xector.X + PosX + Size.X / 2.f;
    Xector2.Y = -Xector.Y + PosY + Size.Y / 2.f;
    bool flag2 = Xector2.X > PosX + Size.X;
    if (flag2)
    {
        Xector2.X = PosX + Size.X;
    }
    else
    {
        bool flag3 = Xector2.X < PosX;
        if (flag3)
        {
            Xector2.X = PosX;
        }
    }
    bool flag4 = Xector2.Y > PosY + Size.Y;
    if (flag4)
    {
        Xector2.Y = PosY + Size.Y;
    }
    else
    {
        bool flag5 = Xector2.Y < PosY;
        if (flag5)
        {
            Xector2.Y = PosY;
        }
    }
    bool flag6 = Xector2.Y == PosY || Xector2.X == PosX;
    if (flag6)
    {
        flag = true;
    }
    outbuff = flag;
    return Xector2;
}

void DrawFilledRectangle(int x, int y, int w, int h, ImU32 col, float rounding)
{
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), col, rounding);
}

void DrawRectangle(int x, int y, int w, int h, ImU32 col, float rounding)
{
    ImGui::GetBackgroundDrawList()->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), col, rounding);
}


void Line(ImDrawList *draw, FVector2D origin, FVector2D dest, ImColor color)
{
    draw->AddLine({origin.X, origin.Y}, {dest.X, dest.Y}, color, 2.0f);
}


void VectorAnglesRadar(Vector3 &forward, FVector &angles)
{
    if (forward.X == 0.f && forward.Y == 0.f)
    {
        angles.X = forward.Z > 0.f ? -90.f : 90.f;
        angles.Y = 0.f;
    }
    else
    {
        angles.X = RAD2DEG(atan2(-forward.Z, forward.Magnitude(forward)));
        angles.Y = RAD2DEG(atan2(forward.Y, forward.X));
    }
    angles.Z = 0.f;
}

void RotateTriangle(std::array<Vector3, 3> &points, float rotation)
{
    const auto points_center = (points.at(0) + points.at(1) + points.at(2)) / 3;
    for (auto &point : points)
    {
        point = point - points_center;
        const auto temp_x = point.X;
        const auto temp_y = point.Y;
        const auto theta = DEG2RAD(rotation);
        const auto c = cosf(theta);
        const auto s = sinf(theta);
        point.X = temp_x * c - temp_y * s;
        point.Y = temp_x * s + temp_y * c;
        point = point + points_center;
    }
}

int GetMemoryProtection(void *address)
{
    char line[PATH_MAX] = {0};
    char perms[5];
    int bol = 1;
    FILE *fp = fopen("/proc/self/maps", "r");
    if (fp == nullptr)
        return 0;

    while (fgets(line, PATH_MAX, fp) != nullptr)
    {
        unsigned long start, end;
        int eol = (strchr(line, '\n') != nullptr);
        if (bol)
        {
            if (!eol)
                bol = 0;
        }
        else
        {
            if (eol)
                bol = 1;

            continue;
        }
        if (sscanf(line, "%lx-%lx %4s", &start, &end, perms) != 3)
            continue;

        if (start <= (unsigned long)address && (unsigned long)address < end)
        {
            int prot = 0;
            if (perms[0] == 'r')
                prot |= PROT_READ;

            else if (perms[0] != '-')
                goto unknown_perms;

            if (perms[1] == 'w')
                prot |= PROT_WRITE;

            else if (perms[1] != '-')
                goto unknown_perms;

            if (perms[2] == 'x')
                prot |= PROT_EXEC;

            else if (perms[2] != '-')
                goto unknown_perms;

            if (perms[3] != 'p')
                goto unknown_perms;

            if (perms[4] != '\0')
            {
                perms[4] = '\0';
                goto unknown_perms;
            }
            fclose(fp);
            return prot;
        }
    }
unknown_perms:
    fclose(fp);
    return 0;
}


FRotator ToRotator1(FVector start, FVector target)
{
    FVector direction = Minus_VectorVector(target, start);
    float hyp = sqrt(direction.X * direction.X + direction.Y * direction.Y);
    FRotator newViewAngle;
    newViewAngle.Pitch = -atan2(direction.Z, hyp) * (180.f / 3.14159265358979323846f);
    newViewAngle.Yaw = atan2(direction.Y, direction.X) * (180.f / 3.14159265358979323846f);
    newViewAngle.Roll = 0.0f;
    return newViewAngle;
}

FRotator MakeRotFromX(const FVector &X)
{
    FVector XAxis = X;
    float Mag = std::sqrt(XAxis.X * XAxis.X + XAxis.Y * XAxis.Y + XAxis.Z * XAxis.Z);

    if (Mag > 0.0001f)
    {
        XAxis.X /= Mag;
        XAxis.Y /= Mag;
        XAxis.Z /= Mag;
    }
    else
    {
        XAxis = FVector(1, 0, 0); // Geçerli bir yön belirle
    }

    FVector ZAxis(0, 0, 1);

    if (std::fabs(XAxis.Z) > 0.99f)
    {
        ZAxis = FVector(0, 1, 0);
    }

    FVector YAxis = FVector(
        ZAxis.Y * XAxis.Z - ZAxis.Z * XAxis.Y,
        ZAxis.Z * XAxis.X - ZAxis.X * XAxis.Z,
        ZAxis.X * XAxis.Y - ZAxis.Y * XAxis.X);

    Mag = std::sqrt(YAxis.X * YAxis.X + YAxis.Y * YAxis.Y + YAxis.Z * YAxis.Z);
    if (Mag > 0.0001f)
    {
        YAxis.X /= Mag;
        YAxis.Y /= Mag;
        YAxis.Z /= Mag;
    }

    ZAxis = FVector(
        XAxis.Y * YAxis.Z - XAxis.Z * YAxis.Y,
        XAxis.Z * YAxis.X - XAxis.X * YAxis.Z,
        XAxis.X * YAxis.Y - XAxis.Y * YAxis.X);

    Mag = std::sqrt(ZAxis.X * ZAxis.X + ZAxis.Y * ZAxis.Y + ZAxis.Z * ZAxis.Z);
    if (Mag > 0.0001f)
    {
        ZAxis.X /= Mag;
        ZAxis.Y /= Mag;
        ZAxis.Z /= Mag;
    }

    float Yaw = std::atan2(XAxis.Y, XAxis.X) * (180.0f / 3.14159265f);
    // UE4 uses +Z up and +Pitch up (forward.Z = +sin(Pitch))
    float Pitch = std::atan2(XAxis.Z, std::sqrt(XAxis.X * XAxis.X + XAxis.Y * XAxis.Y)) * (180.0f / 3.14159265f);

    // **Yeni Kod (Constructor Hatası Çözümü)**
    FRotator Rot;
    Rot.Pitch = Pitch;
    Rot.Yaw = Yaw;
    Rot.Roll = 0;
    return Rot;
}

bool IsValidVector(const FVector &vec)
{
    return !std::isnan(vec.X) && !std::isnan(vec.Y) && !std::isnan(vec.Z);
}

FTransform (*O_GetMuzzleTransform)(ASTExtraShootWeapon *weapon);
FTransform GetMuzzleTransform(ASTExtraShootWeapon *weapon)
{
    auto result = O_GetMuzzleTransform(weapon);

    result.Translation.Z += IsSilentVisibleValueZ;
    result.Translation.Y += IsSilentVisibleValueY;
    result.Translation.X += IsSilentVisibleValueX;

    return result;
}

int CustomMessageBox(int Type, std::string Title, std::string Message)
{
    // 0 = Ok
    // 1 = Yes, No
    // 2 = Ok, Cancel
    // 3 = Yes, No, Cancel
    // 4 = Cancel, Retry, Contiune
    // 5 = Yes, No, Yes To All, No To All
    // 6 = Yes, No, Yes To All, No To All, Cancel
    // 7 = Yes, No, Yes To All,
    // 8 = No Button
    std::u16string utf16Title = ConvertToUTF16(Title);
    std::u16string utf16Message = ConvertToUTF16(Message);

    int res = ((int(__fastcall *)(int, const char16_t *, const char16_t *))(UE4 + 0x8BAECB8))(Type, utf16Message.c_str(), utf16Title.c_str());
    return res;
}

static void HelpMarkerMultiply(const char* desc)
{
	ImGui::TextDisabled(OBFUSCATE("(?)"));
	if (ImGui::IsItemHovered())
	{
		ImGui::BeginTooltip();
		ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
		ImGui::TextUnformatted(desc);
		ImGui::PopTextWrapPos();
		ImGui::EndTooltip();
	}
}
string GetItemType(string Name)
{
    if (Settings::ESP::Item::AKM)
        if (Name.find("BP_Rifle_AKM_Wrapper_C") != string::npos)
            return "AKM";
    if (Settings::ESP::Item::M762)
        if (Name.find("BP_Rifle_M762_Wrapper_C") != string::npos)
            return "M762";
    if (Settings::ESP::Item::Mk47Mutant)
        if (Name.find("BP_Rifle_Mk47_Wrapper_C") != string::npos)
            return "Mk47 Mutant";
    if (Settings::ESP::Item::DP28)
        if (Name.find("BP_Other_DP28_Wrapper_C") != string::npos)
            return "DP28";
    if (Settings::ESP::Item::Scarl)
        if (Name.find("BP_Rifle_SCAR_Wrapper_C") != string::npos)
            return "SCAR-L";
    if (Settings::ESP::Item::M416)
        if (Name.find("BP_Rifle_M416_Wrapper_C") != string::npos)
            return "M416";
    if (Settings::ESP::Item::M16A4)
        if (Name.find("BP_Rifle_M16A4_Wrapper_C") != string::npos)
            return "M16A4";
    if (Settings::ESP::Item::G36C)
        if (Name.find("BP_Rifle_G36_Wrapper_C") != string::npos)
            return "G36C";
    if (Settings::ESP::Item::QBZ)
        if (Name.find("BP_Rifle_QBZ_Wrapper_C") != string::npos)
            return "QBZ";

    if (Settings::ESP::Item::QBU)
        if (Name.find("BP_Sniper_QBU_Wrapper_C") != string::npos)
            return "QBU";
    if (Settings::ESP::Item::SLR)
        if (Name.find("BP_Sniper_SLR_Wrapper_C") != string::npos)
            return "SLR";
    if (Settings::ESP::Item::SKS)
        if (Name.find("BP_Sniper_SKS_Wrapper_C") != string::npos)
            return "SKS";
    if (Settings::ESP::Item::Mini14)
        if (Name.find("BP_Sniper_Mini14_Wrapper_C") != string::npos)
            return "Mini-14";
    if (Settings::ESP::Item::M24)
        if (Name.find("BP_Sniper_M24_Wrapper_C") != string::npos)
            return "M24";
    if (Settings::ESP::Item::Kar98k)
        if (Name.find("BP_Sniper_Kar98k_Wrapper_C") != string::npos)
            return "Kar98k";

    if (Settings::ESP::Item::PP19Bizon)
        if (Name.find("BP_MachineGun_PP19_Wrapper_C") != string::npos)
            return "PP19";
    if (Settings::ESP::Item::ThompsonSMG)
        if (Name.find("BP_MachineGun_TommyGun_Wrapper_C") != string::npos)
            return "Tommy Gun";
    if (Settings::ESP::Item::MP5K)
        if (Name.find("BP_MachineGun_MP5K_Wrapper_C") != string::npos)
            return "MP5K";
    if (Settings::ESP::Item::UMP45)
        if (Name.find("BP_MachineGun_UMP9_Wrapper_C") != string::npos)
            return "UMP9";

    if (Settings::ESP::Item::Uzi)
        if (Name.find("BP_MachineGun_Uzi_Wrapper_C") != string::npos)
            return "Uzi";

    if (Settings::ESP::Item::Ammo772)
        if (Name.find("BP_Ammo_762mm_Pickup_C") != string::npos)
            return "7.62mm";
    if (Settings::ESP::Item::Ammo556)
        if (Name.find("BP_Ammo_556mm_Pickup_C") != string::npos)
            return "5.56mm";
    if (Settings::ESP::Item::Ammo9mm)
        if (Name.find("BP_Ammo_9mm_Pickup_C") != string::npos)
            return "9mm";
    if (Settings::ESP::Item::Ammo45acp)
        if (Name.find("BP_Ammo_45ACP_Pickup_C") != string::npos)
            return "45ACP";

    if (Settings::ESP::Item::Holo)
        if (Name.find("BP_MZJ_QX_Pickup_C") != string::npos)
            return "Holo";
    if (Settings::ESP::Item::Scope2x)
        if (Name.find("BP_MZJ_2X_Pickup_C") != string::npos)
            return "2x scope";
    if (Settings::ESP::Item::Scope3x)
        if (Name.find("BP_MZJ_3X_Pickup_C") != string::npos)
            return "3x scope";
    if (Settings::ESP::Item::Scope4x)
        if (Name.find("BP_MZJ_4X_Pickup_C") != string::npos)
            return "4x scope";
    if (Settings::ESP::Item::Scope6x)
        if (Name.find("BP_MZJ_6X_Pickup_C") != string::npos)
            return "6x scope";
    if (Settings::ESP::Item::Scope8x)
        if (Name.find("BP_MZJ_8X_Pickup_C") != string::npos)
            return "8x scope";
    if (Settings::ESP::Item::RedDot)
        if (Name.find("BP_MZJ_HD_Pickup_C") != string::npos)
            return "Red dot";

    if (Settings::ESP::Item::QuickDrawMagSMGPistol)
        if (Name.find("BP_DJ_Mid_Q_Pickup_C") != string::npos)
            return "Quickdraw Mag (SMG, Pistols)";
    if (Settings::ESP::Item::ExtendedMagSMGPistol)
        if (Name.find("BP_DJ_Mid_E_Pickup_C") != string::npos)
            return "Extended Mag (SMG, Pistols)";
    if (Settings::ESP::Item::ExtendedQuickDrawMagSMGPistol)
        if (Name.find("BP_DJ_Mid_EQ_Pickup_C") != string::npos)
            return "Extended Quickdraw Mag (SMG, Pistols)";
    if (Settings::ESP::Item::CompensatorSMG)
        if (Name.find("BP_QK_Mid_Compensator_Pickup_C") != string::npos)
            return "Compensator (SMG)";
    if (Settings::ESP::Item::FlashHiderSMG)
        if (Name.find("BP_QK_Mid_FlashHider_Pickup_C") != string::npos)
            return "Flash Hider (SMG)";

    if (Settings::ESP::Item::CompensatorAR)
        if (Name.find("BP_QK_Large_Compensator_Pickup_C") != string::npos)
            return "Compensator (AR)";
    if (Settings::ESP::Item::ExtendedQuickDrawMagAR)
        if (Name.find("BP_DJ_Large_EQ_Pickup_C") != string::npos)
            return "Extended Quickdraw Mag (AR)";
    if (Settings::ESP::Item::VerticalForegrip)
        if (Name.find("BP_WB_Vertical_Pickup_C") != string::npos)
            return "Vertical foregrip";
    if (Settings::ESP::Item::HalfGrip)
        if (Name.find("BP_WB_HalfGrip_Pickup_C") != string::npos)
            return "Half grip";
    if (Settings::ESP::Item::ThumbGrip)
        if (Name.find("BP_WB_ThumbGrip_Pickup_C") != string::npos)
            return "Thumb grip";
    if (Settings::ESP::Item::LightGrip)
        if (Name.find("BP_WB_LightGrip_Pickup_C") != string::npos)
            return "Light grip";
    if (Settings::ESP::Item::TackStockM416Vector)
        if (Name.find("BP_QT_A_Pickup_C") != string::npos)
            return "Tack stock for M416, Vector";
    if (Settings::ESP::Item::CantedSight)
        if (Name.find("BP_MZJ_SideRMR_Pickup_C") != string::npos)
            return "Canted Sight";

    if (Settings::ESP::Item::FlashHiderSnipers)
        if (Name.find("BP_QK_Sniper_FlashHider_Pickup_C") != string::npos)
            return "Flash hider (Snipers)";
    if (Settings::ESP::Item::CheekPadSnipers)
        if (Name.find("BP_QT_Sniper_Pickup_C") != string::npos)
            return "Cheek pad (Snipers)";
    if (Settings::ESP::Item::BulletLoops)
        if (Name.find("BP_ZDD_Sniper_Pickup_C") != string::npos)
            return "Bullet loops (Kar98, Win94)";
    if (Settings::ESP::Item::SuppressorSnipers)
        if (Name.find("BP_QK_Sniper_Suppressor_Pickup_C") != string::npos)
            return "Suppressor (Snipers)";

    if (Settings::ESP::Item::Pan)
        if (Name.find("BP_WEP_Pan_Wrapper_C") != string::npos)
            return "Pan";
    if (Settings::ESP::Item::Pan)
        if (Name.find("BP_WEP_Pan_Pickup_C") != string::npos)
            return "Pan";
    if (Settings::ESP::Item::Gascan)
        if (Name.find("GasCan_Destructible_Pickup_C") != string::npos)
            return "Gas can";

    if (Settings::ESP::Item::BackPack1)
        if (Name.find("PickUp_BP_Bag_Lv1") != string::npos)
            return "Bag 1";
    if (Settings::ESP::Item::BackPack2)
        if (Name.find("PickUp_BP_Bag_Lv2") != string::npos)
            return "Bag 2";
    if (Settings::ESP::Item::BackPack3)
        if (Name.find("PickUp_BP_Bag_Lv3") != string::npos)
            return "Bag 3";
    if (Settings::ESP::Item::Armor1)
        if (Name.find("PickUp_BP_Armor_Lv1") != string::npos)
            return "Armor 1";
    if (Settings::ESP::Item::Armor2)
        if (Name.find("PickUp_BP_Armor_Lv2") != string::npos)
            return "Armor 2";
    if (Settings::ESP::Item::Armor3)
        if (Name.find("PickUp_BP_Armor_Lv3") != string::npos)
            return "Armor 3";
    if (Settings::ESP::Item::Helmet1)
        if (Name.find("PickUp_BP_Helmet_Lv1") != string::npos)
            return "Helmet 1";
    if (Settings::ESP::Item::Helmet2)
        if (Name.find("PickUp_BP_Helmet_Lv2") != string::npos)
            return "Helmet 2";
    if (Settings::ESP::Item::Helmet3)
        if (Name.find("PickUp_BP_Helmet_Lv3") != string::npos)
            return "Helmet 3";

    if (Settings::ESP::Item::Grenade)
        if (Name.find("BP_Grenade_Shoulei_Weapon_Wrapper_C") != string::npos)
            return "Frag";
    if (Settings::ESP::Item::Smoke)
        if (Name.find("BP_Grenade_Smoke_Weapon_Wrapper_C") != string::npos)
            return "Smoke";
    if (Settings::ESP::Item::Molotov)
        if (Name.find("BP_Grenade_Burn_Weapon_Wrapper_C") != string::npos)
            return "Molotov";
    if (Settings::ESP::Item::Medkit)
        if (Name.find("FirstAidbox_Pickup_C") != string::npos)
            return "Med Kit";
    if (Settings::ESP::Item::FirstAidKid)
        if (Name.find("Firstaid_Pickup_C") != string::npos)
            return "First Aid Kit";
    if (Settings::ESP::Item::PainKiller)
        if (Name.find("Pills_Pickup_C") != string::npos)
            return "Painkiller";
    if (Settings::ESP::Item::EnergyDrink)
        if (Name.find("Drink_Pickup_C") != string::npos)
            return "Energy Drink";
    if (Settings::ESP::Item::Adrenaline)
        if (Name.find("Injection_Pickup_C") != string::npos)
            return "Adrenaline Syringe";

    if (Settings::ESP::Item::FlareGun)
        if (Name.find("BP_Pistol_Flaregun_Wrapper_C") != string::npos)
            return "Flare Gun";
    if (Settings::ESP::Item::FlareAmmo)
        if (Name.find("BP_Ammo_Flare_Pickup_C") != string::npos)
            return "Flare";
    if (SafezoneESP)
        if (Name.find("BP_radiation") != string::npos)
            return "Safe Zone";
    if (Settings::ESP::Item::CrateBox)
        if (Name.find("PlayerDeadBox") != string::npos)
            return "Death Box";
    if (Settings::ESP::Item::Airdrop)
        if (Name.find("AirDropBox") != string::npos)
            return "Airdrop";

    if (RedzoneESP)
    {
        if (Name.find("BP_AirAttack_C") != string::npos)
            return "Bomb";
        if (Name.find("AirAttackBomb_Livik_C") != std::string::npos || Name.find("AirAttackBomb_C") != std::string::npos)
            return "-";
    }
    return "Unknown";
}

string GetGrenadeType(string Name)
{
    if (GrenadeWarningESP)
    {
        if (Name.find("BP_Grenade_Smoke_C") != string::npos)
            return "Smoke";
        if (Name.find("BP_Grenade_Burn_C") != string::npos)
            return "Burn";
        if (Name.find("BP_Grenade_Stun_C") != string::npos || Name.find("BP_Grenade_tun_C") != string::npos)
            return "Stun";
        if (Name.find("BP_Grenade_Shoulei_C") != string::npos)
            return "Frag";
    }
    return "Unknown";
}

// Lookup item name & Matte Slate accent color from BGMI item TypeSpecificID
static const char *GetDeadboxItemName(int itemId, unsigned int &outCol)
{
    const unsigned int COL_SNIPER = 0xFF6C56FF; // Matte crimson (#FF566C)
    const unsigned int COL_AR     = 0xFF60B8F4; // Matte gold-amber (#F4B860)
    const unsigned int COL_SMG    = 0xFFE4D0BE; // Matte slate-silver
    const unsigned int COL_SCOPE  = 0xFFF0D238; // Matte cyan (#38D2F0)
    const unsigned int COL_ARMOR  = 0xFF7DD232; // Matte emerald (#32D27D)
    const unsigned int COL_MED    = 0xFFCDED6E; // Matte teal (#6EEDCD)
    const unsigned int COL_AMMO   = 0xFFC6B2A5; // Muted slate

    switch (itemId)
    {
        // Rifles & LMGs
        case 101001: outCol = COL_AR; return "AKM";
        case 101002: outCol = COL_AR; return "M16A4";
        case 101003: outCol = COL_AR; return "SCAR-L";
        case 101004: outCol = COL_AR; return "M416";
        case 101005: outCol = COL_SNIPER; return "Groza";
        case 101006: outCol = COL_SNIPER; return "AUG A3";
        case 101007: outCol = COL_AR; return "QBZ";
        case 101008: outCol = COL_AR; return "M762";
        case 101009: outCol = COL_AR; return "Mk47 Mutant";
        case 101010: outCol = COL_AR; return "G36C";
        case 101100: outCol = COL_AR; return "FAMAS";
        case 105001: outCol = COL_AR; return "M249";
        case 105002: outCol = COL_AR; return "DP-28";
        // SMGs
        case 102001: outCol = COL_SMG; return "UZI";
        case 102002: outCol = COL_SMG; return "UMP45";
        case 102003: outCol = COL_SMG; return "Vector";
        case 102004: outCol = COL_SMG; return "Thompson";
        case 102005: outCol = COL_SMG; return "PP-19 Bizon";
        case 102007: outCol = COL_SMG; return "Skorpion";
        // Snipers & DMRs
        case 103001: outCol = COL_SNIPER; return "Kar98K";
        case 103002: outCol = COL_SNIPER; return "M24";
        case 103003: outCol = COL_SNIPER; return "AWM";
        case 103004: outCol = COL_SNIPER; return "SKS";
        case 103005: outCol = COL_SNIPER; return "VSS";
        case 103006: outCol = COL_SNIPER; return "Mini14";
        case 103007: outCol = COL_SNIPER; return "Mk14";
        case 103008: outCol = COL_SNIPER; return "Win94";
        case 103009: outCol = COL_SNIPER; return "SLR";
        case 103010: outCol = COL_SNIPER; return "QBU";
        case 103011: outCol = COL_SNIPER; return "Mosin Nagant";
        case 103100: outCol = COL_SNIPER; return "Mk12";
        // Shotguns & Pistols & Melee
        case 104001: outCol = COL_SMG; return "S686";
        case 104002: outCol = COL_SMG; return "S1897";
        case 104003: outCol = COL_SMG; return "S12K";
        case 104004: outCol = COL_SMG; return "DBS";
        case 104101: outCol = COL_SMG; return "M1014";
        case 106006: outCol = COL_SMG; return "Sawed-off";
        case 106001: outCol = COL_SMG; return "P92";
        case 106002: outCol = COL_SMG; return "P1911";
        case 106003: outCol = COL_SMG; return "R1895";
        case 106004: outCol = COL_SMG; return "P18C";
        case 106005: outCol = COL_SMG; return "R45";
        case 106008: outCol = COL_SMG; return "Vz61";
        case 106010: outCol = COL_SMG; return "Desert Eagle";
        case 107001: outCol = COL_SMG; return "Crossbow";
        case 108001: outCol = COL_SMG; return "Machete";
        case 108002: outCol = COL_SMG; return "Crowbar";
        case 108003: outCol = COL_SMG; return "Sickle";
        case 108004: outCol = COL_SMG; return "Pan";
        // Attachments & Scopes
        case 201001: outCol = COL_SCOPE; return "Choke";
        case 201002: outCol = COL_SCOPE; return "Comp (SMG)";
        case 201003: outCol = COL_SCOPE; return "Comp (SR)";
        case 201004: outCol = COL_SCOPE; return "Flash Hider (SMG)";
        case 201005: outCol = COL_SCOPE; return "Flash Hider (SR)";
        case 201006: outCol = COL_SCOPE; return "Supp (SMG)";
        case 201007: outCol = COL_SCOPE; return "Supp (SR)";
        case 201009: outCol = COL_SCOPE; return "Comp (AR)";
        case 201010: outCol = COL_SCOPE; return "Flash Hider (AR)";
        case 201011: outCol = COL_SCOPE; return "Supp (AR)";
        case 201012: outCol = COL_SCOPE; return "Duckbill";
        case 202001: outCol = COL_SCOPE; return "Angled Grip";
        case 202002: outCol = COL_SCOPE; return "Vertical Grip";
        case 202004: outCol = COL_SCOPE; return "Light Grip";
        case 202005: outCol = COL_SCOPE; return "Half Grip";
        case 202006: outCol = COL_SCOPE; return "Thumb Grip";
        case 202007: outCol = COL_SCOPE; return "Laser Sight";
        case 203001: outCol = COL_SCOPE; return "Red Dot";
        case 203002: outCol = COL_SCOPE; return "Holo Sight";
        case 203003: outCol = COL_SCOPE; return "2x Scope";
        case 203004: outCol = COL_SCOPE; return "4x Scope";
        case 203005: outCol = COL_SCOPE; return "8x Scope";
        case 203014: outCol = COL_SCOPE; return "3x Scope";
        case 203015: outCol = COL_SCOPE; return "6x Scope";
        case 203018: outCol = COL_SCOPE; return "Canted Sight";
        case 204014: outCol = COL_SCOPE; return "Bullet Loops";
        case 205001: outCol = COL_SCOPE; return "Stock (UZI)";
        case 205002: outCol = COL_SCOPE; return "Tac Stock";
        case 205003: outCol = COL_SCOPE; return "Cheek Pad";
        case 205004: outCol = COL_SCOPE; return "Quiver";
        case 204004: outCol = COL_SCOPE; return "Ext Mag (SMG)";
        case 204005: outCol = COL_SCOPE; return "QD Mag (SMG)";
        case 204006: outCol = COL_SCOPE; return "Ext QD (SMG)";
        case 204007: outCol = COL_SCOPE; return "Ext Mag (SR)";
        case 204008: outCol = COL_SCOPE; return "QD Mag (SR)";
        case 204009: outCol = COL_SCOPE; return "Ext QD (SR)";
        case 204011: outCol = COL_SCOPE; return "Ext Mag (AR)";
        case 204012: outCol = COL_SCOPE; return "QD Mag (AR)";
        case 204013: outCol = COL_SCOPE; return "Ext QD (AR)";
        // Ammo
        case 301001: outCol = COL_AMMO; return "9mm";
        case 302001: outCol = COL_AMMO; return "7.62mm";
        case 303001: outCol = COL_AMMO; return "5.56mm";
        case 304001: outCol = COL_AMMO; return "12 Gauge";
        case 305001: outCol = COL_AMMO; return ".45 ACP";
        case 306001: outCol = COL_SNIPER; return ".300 Magnum";
        case 307001: outCol = COL_AMMO; return "Bolt";
        // Gear
        case 501001: outCol = COL_ARMOR; return "Bag Lv.1";
        case 501002: outCol = COL_ARMOR; return "Bag Lv.2";
        case 501006: outCol = COL_SNIPER; return "Bag Lv.3";
        case 502001: outCol = COL_ARMOR; return "Helmet Lv.1";
        case 502002: outCol = COL_ARMOR; return "Helmet Lv.2";
        case 502003: outCol = COL_SNIPER; return "Helmet Lv.3";
        case 503001: outCol = COL_ARMOR; return "Vest Lv.1";
        case 503002: outCol = COL_ARMOR; return "Vest Lv.2";
        case 503003: outCol = COL_SNIPER; return "Vest Lv.3";
        // Meds
        case 601001: outCol = COL_MED; return "Energy Drink";
        case 601002: outCol = COL_MED; return "Adrenaline";
        case 601003: outCol = COL_MED; return "Painkiller";
        case 601004: outCol = COL_MED; return "Bandage";
        case 601005: outCol = COL_MED; return "First Aid";
        case 601006: outCol = COL_MED; return "Med Kit";
        default: outCol = COL_AMMO; return nullptr;
    }
}



string GetVehicleType(string Name)
{
    if (Name.find("BRDM") != std::string::npos || Name.find("Amphibious") != std::string::npos)
        return "BRDM";
    if (Name.find("Scooter") != std::string::npos)
        return "Scooter";
    if (Name.find("Snowbike") != std::string::npos || Name.find("SnowBike") != std::string::npos)
        return "Snowbike";
    if (Name.find("Motorcycle") != std::string::npos || Name.find("Motorbike") != std::string::npos)
        return "Motorcycle";
    if (Name.find("Snowmobile") != std::string::npos || Name.find("SnowMobile") != std::string::npos)
        return "Snowmobile";
    if (Name.find("MountainBike") != std::string::npos || Name.find("Bicycle") != std::string::npos)
        return "Bike";
    if (Name.find("Tuk") != std::string::npos)
        return "Tuk";
    if (Name.find("Buggy") != std::string::npos)
        return "Buggy";
    if (Name.find("Mirado") != std::string::npos)
        return "Mirado";
    if (Name.find("PickUp") != std::string::npos || Name.find("Pickup") != std::string::npos)
        return "PickUp";
    if (Name.find("Bigfoot") != std::string::npos || Name.find("BigFoot") != std::string::npos)
        return "Bigfoot";
    if (Name.find("UTV") != std::string::npos)
        return "UTV";
    if (Name.find("Dacia") != std::string::npos)
        return "Dacia";
    if (Name.find("Rony") != std::string::npos)
        return "Rony";
    if (Name.find("UAZ") != std::string::npos)
        return "UAZ";
    if (Name.find("MiniBus") != std::string::npos)
        return "Minibus";
    if (Name.find("PG117") != std::string::npos)
        return "PG117";
    if (Name.find("AquaRail") != std::string::npos || Name.find("Aquarail") != std::string::npos)
        return "Aquarail";
    if (Name.find("Coupe") != std::string::npos)
        return "Coupe";
    if (Name.find("ATV") != std::string::npos)
        return "ATV";
    if (Name.find("BP_LionDance_C") != std::string::npos || Name.find("LionDance") != std::string::npos)
        return "LionDance";
    if (Name.find("UH60") != std::string::npos || Name.find("BP_AirDropPlane_C") != std::string::npos || Name.find("Motorglider") != std::string::npos)
        return "Plane";

    return "Unknown";
}


std::string playerstatus(int GetEnemyState)
{
    switch (GetEnemyState)
    {
    case 0:
        return "AFK";
        break;
    case 1032:
        return "TILT HEAD";
        break;
    case 268435464:
        return "PLAY EMOTION";
        break;
    case 33:
    case 520:
    case 1552:
     	return "Aiming";
	    break;
    case 8388616:
        return "PARACHUTE";
        break;
    case 131072:
        return "KNOCKED";
        break;
    case 33554440:
        return "PLANE";
        break;
    case 8205:
        return "SHOT";
        break;
    case 32:
        return "SIT";
        break;
    case 4194303:
        return "SWIMMING";
        break;
    case 72:
        return "JUMPING";
        break;
    case 8388608:
        return "PARACHUTE";
        break;
    case 16392:
        return "THROW SOMETHING";
        break;
    case 262:
        return "RELOADING";
        break;
    case 1048584:
        return "RIDE";
        break;
    case 8200:
        return "FIST";
        break;
    case 2056:
        return "CUT GUN";
        break;
    case 4194302:
        return "SWIMMING";
        break;
    case 269:
        return "RELOADING";
        break;
    case 16777224:
        return "CLIMBING";
        break;
    case 10:
        return "RUN";
        break;
    case 263:
        return "RELOADING";
        break;
    case 65568:
    case 65544:
        return "FIGHT MEDICINE";
        break;
    case 4194308:
        return "SWIMMING";
        break;
    case 268:
        return "RELOADING";
        break;
    case 35:
        return "GET SIT";
        break;
    case 8388617:
        return "PARACHUTE";
        break;
    case 75:
        return "JUMPING";
        break;
    case 8201:
        return "FIST";
        break;
    case 266:
        return "RELOADING";
        break;
    case 32776:
        return "KNOCKED";
        break;
    case 270:
        return "RELOADING";
        break;
    case 4194301:
        return "SWIMMING";
        break;
    case 1033:
        return "RUN";
        break;
    case 131073:
        return "KNOCKED";
        break;
    case 524296:
        return "DRIVING";
        break;
    case 1114120:
        return "FIGHT MEDICINE";
        break;
    case 265:
        return "RELOADING";
        break;
    case 9:
        return "RUN";
        break;
    case 262144:
        return "SMOKE";
        break;
    case 8203:
        return "FIST";
        break;
    case 8202:
        return "SHOT";
        break;
    case 262152:
        return "DEATH";
        break;
    case 17416:
        return "THROW SOMETHING";
        break;
    case 17:
        return "SIT";
        break;
    case 11:
        return "RUN";
        break;
    case 65545:
        return "FIGHT MEDICINE";
        break;
    case 33554432:
        return "PLANE";
        break;
    case 19:
        return "SQUAT";
        break;
    case 8208:
        return "SHOT";
        break;
    case 8206:
        return "SHOT";
        break;
    case 8:
        return "STAND";
        break;
    case 16:
        return "SIT";
        break;
    case 13180:
        return "KNOCKED";
        break;
    case 4194310:
        return "SWIMMING";
        break;
    case 16393:
        return "THROW SOMETHING";
        break;
    case 4194309:
        return "SWIMMING";
        break;
    case 264:
        return "RELOADING";
        break;
    case 4194305:
        return "SWIMMING";
        break;
    case 8207:
        return "SHOT";
        break;
    case 4194307:
        return "SWIMMING";
        break;
    default:
        break;
    }
    return "";
}

std::string GetPackageName()
{
    std::unique_ptr<FILE, decltype(&fclose)> f(fopen("/proc/self/cmdline", "rb"), &fclose);
    if (f)
    {
        std::unique_ptr<char[]> buf(new char[64]);
        fread(buf.get(), sizeof(char), 64, f.get());
        return std::string(buf.get());
    }
    return ""; // Return a default package name if reading fails
}


FVector SubVec(FVector Src, FVector Dst)
{
    FVector Result;
    Result.X = Src.X - Dst.X;
    Result.Y = Src.Y - Dst.Y;
    Result.Z = Src.Z - Dst.Z;
    return Result;
}

float MagVec(FVector Vec)
{
    return sqrtf(Vec.X * Vec.X + Vec.Y * Vec.Y + Vec.Z * Vec.Z);
}
float GetDistVec(FVector Src, FVector Dst)
{
    FVector Result = SubVec(Src, Dst);
    return MagVec(Result);
}

struct D3DMatrix
{
    float _11, _12, _13, _14;
    float _21, _22, _23, _24;
    float _31, _32, _33, _34;
    float _41, _42, _43, _44;
};


SDK::UWorld *GetWorld();

D3DMatrix GetMatrix()
{
	static UCanvas *Canvas = nullptr;
	static UWorld *s_lastWorld = nullptr;
	UWorld *curWorld = GetWorld();
	if (curWorld != s_lastWorld)
	{
		Canvas = nullptr;
		s_lastWorld = curWorld;
	}

	if (Canvas == nullptr || !Tools::IsPtrValid(Canvas))
	{
		Canvas = UObject::FindObject<UCanvas>(OBFUSCATE("Canvas Transient.DebugCanvasObject"));
	}

	if (!Canvas || !Tools::IsPtrValid(Canvas))
	{
		return D3DMatrix{};
	}

	uintptr_t lodalele;

#if defined(__LP64__)
	lodalele = 0x270;
#else
	lodalele = 0x200;
#endif

	return *(D3DMatrix *)((uintptr_t)Canvas + lodalele);
}



void DrawLine(float x1, float y1, float x2, float y2, ImColor Color, float Thickness)
{
    if (GhopOverlay::g_ActiveRecorder)
    {
        GhopOverlay::g_ActiveRecorder->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), Color, Thickness);
        return;
    }
    pImGuiDraw = ImGui::GetBackgroundDrawList();
    pImGuiDraw->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), Color, Thickness);
}


void DrawFilledRectangle(float x, float y, float Width, float Height, ImColor Color)
{
    if (GhopOverlay::g_ActiveRecorder)
    {
        GhopOverlay::g_ActiveRecorder->AddRectFilled(ImVec2(x, y), ImVec2(x - Width, y - Height), Color);
        return;
    }
    pImGuiDraw = ImGui::GetBackgroundDrawList();
    pImGuiDraw->AddRectFilled(ImVec2(x, y), ImVec2(x - Width, y - Height), Color);
}

void DrawCircleFilledBullet(float X, float Y, float Radius, ImColor Color, float Thickness = 1)
{
    if (GhopOverlay::g_ActiveRecorder)
    {
        GhopOverlay::g_ActiveRecorder->AddCircleFilled(ImVec2(X, Y), Radius, Color, 0);
        return;
    }
    ImGui::GetBackgroundDrawList()->AddCircleFilled(ImVec2(X, Y), Radius, Color, 0);
}


std::string GetBulletType(std::string Name)
{
    if (Name.find("BP_PlayerRifleBulletImpact_C") != std::string::npos)
        return "Bullet";
    return "UnknownBullet";
}

void AddItem(const char *CheckboxName, bool *CheckboxbooleanPtr, float *sizefloatptr, float *colorfloatptr)
{
    ImGui::Checkbox(CheckboxName, CheckboxbooleanPtr);
    ImGui::SameLine();
    ImGui::SetCursorPosX({430});
    ImGui::SetNextItemWidth(195);
    std::string rdnamesldr = "##";
    rdnamesldr.append(CheckboxName);
    rdnamesldr.append("size");
    ImGui::SliderFloat(rdnamesldr.c_str(), sizefloatptr, 1, 30, "%.0f");
    ImGui::SameLine();
    ImGui::ColorEdit4(CheckboxName, colorfloatptr, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
    ImGui::Separator();
}
                                            
                                            
void DrawCorneredBox(float x, float y, float Width, float Height, ImColor Color, float Thickness)
{
    float lineW = (Width / 5);
    float lineH = (Height / 6);
    float lineT = 1;

    DrawLine(x - lineT, y - lineT, x + lineW, y - lineT, Color, Thickness); // top left
    DrawLine(x - lineT, y - lineT, x - lineT, y + lineH, Color, Thickness);
    DrawLine(x - lineT, y + Height - lineH, x - lineT, y + Height + lineT, Color, Thickness); // bot left
    DrawLine(x - lineT, y + Height + lineT, x + lineW, y + Height + lineT, Color, Thickness);
    DrawLine(x + Width - lineW, y - lineT, x + Width + lineT, y - lineT, Color, Thickness); // top right
    DrawLine(x + Width + lineT, y - lineT, x + Width + lineT, y + lineH, Color, Thickness);
    DrawLine(x + Width + lineT, y + Height - lineH, x + Width + lineT, y + Height + lineT, Color, Thickness); // bot right
    DrawLine(x + Width - lineW, y + Height + lineT, x + Width + lineT, y + Height + lineT, Color, Thickness);
}

bool WorldToScreenPlayer(FVector pos, FVector & screen, int* distance, D3DMatrix viewMatrix)
{
    screen = {};
    *distance = 0;

    float screenW = (viewMatrix._14 * pos.X) + (viewMatrix._24 * pos.Y) + (viewMatrix._34 * pos.Z + viewMatrix._44);
    if (screenW < 0.0001f)
        return false;

    *distance = (screenW / 100);
    float screenY = (viewMatrix._12 * pos.X) + (viewMatrix._22 * pos.Y) + (viewMatrix._32 * (pos.Z + 85) + viewMatrix._42);
    float screenX = (viewMatrix._11 * pos.X) + (viewMatrix._21 * pos.Y) + (viewMatrix._31 * pos.Z + viewMatrix._41);
    screen.Y = (glHeight / 2.f) - (glHeight / 2.f) * screenY / screenW;
    screen.X = (glWidth / 2.f) + (glWidth / 2.f) * screenX / screenW;
    float y1 = (glHeight / 2.f) - (viewMatrix._12 * pos.X + viewMatrix._22 * pos.Y + viewMatrix._32 * (pos.Z - 95) + viewMatrix._42) * (glHeight / 2.f) / screenW;
    screen.Z = y1 - screen.Y;

    return !(screen.X == 0 && screen.Y == 0 && screen.Z == 0);
}

bool WorldToScreenBone(D3DMatrix ViewMatrix, FVector Position, FVector &Screen, float *Distance)
{
    float ScreenW = (ViewMatrix._14 * Position.X) + (ViewMatrix._24 * Position.Y) + (ViewMatrix._34 * Position.Z + ViewMatrix._44);
    *Distance = (ScreenW / 100);
    if (ScreenW < 0.0001f)
        return false;

    ScreenW = 1 / ScreenW;
    float SightX = (glWidth / 2);
    float SightY = (glHeight / 2);

    Screen.X = SightX + (ViewMatrix._11 * Position.X + ViewMatrix._21 * Position.Y + ViewMatrix._31 * Position.Z + ViewMatrix._41) * ScreenW * SightX;
    Screen.Y = SightY - (ViewMatrix._12 * Position.X + ViewMatrix._22 * Position.Y + ViewMatrix._32 * Position.Z + ViewMatrix._42) * ScreenW * SightY;

    return true;
}


bool WorldToScreen(FVector Position, FVector &Screen, int *Distance, D3DMatrix ViewMatrix)
{
    float ScreenW = (ViewMatrix._14 * Position.X) + (ViewMatrix._24 * Position.Y) + (ViewMatrix._34 * Position.Z + ViewMatrix._44);
    *Distance = (ScreenW / 100);
    if (ScreenW < 0.0001f)
        return false;

    ScreenW = 1 / ScreenW;
    float SightX = (glWidth / 2);
    float SightY = (glHeight / 2);

    Screen.X = SightX + (ViewMatrix._11 * Position.X + ViewMatrix._21 * Position.Y + ViewMatrix._31 * Position.Z + ViewMatrix._41) * ScreenW * SightX;
    Screen.Y = SightY - (ViewMatrix._12 * Position.X + ViewMatrix._22 * Position.Y + ViewMatrix._32 * Position.Z + ViewMatrix._42) * ScreenW * SightY;

    return true;
}

void DrawCircle(float x, float y, float Radius, ImColor Color, float Thickness)
{
    if (GhopOverlay::g_ActiveRecorder)
    {
        GhopOverlay::g_ActiveRecorder->AddCircle(ImVec2(x, y), Radius, Color, 0, Thickness);
        return;
    }
	pImGuiDraw = ImGui::GetBackgroundDrawList();
	pImGuiDraw->AddCircle(ImVec2(x, y), Radius, Color, 0, Thickness);
}

void DrawBorderString(ImFont *pFont, float FontSize, const std::string &Text, float x, float y, ImColor Color, bool Center)
{
    if (GhopOverlay::g_ActiveRecorder)
    {
        int fontId = (pFont != nullptr && pFont == font2) ? 1 : 0;
        GhopOverlay::g_ActiveRecorder->AddBorderString(fontId, FontSize, Text, x, y, Color, Center, TextBorder);
        return;
    }
    pImGuiDraw = ImGui::GetBackgroundDrawList();
    if (Center)
    {
        ImVec2 TextSize = pFont->CalcTextSizeA(FontSize, FLT_MAX, 0.0f, Text.c_str());
        if (TextBorder)
        {
            pImGuiDraw->AddText(pFont, FontSize, ImVec2((x - TextSize.x / 2.0f) + 1.0f, y + 1.0f), IM_COL32(0, 0, 0, 255), Text.c_str());
            pImGuiDraw->AddText(pFont, FontSize, ImVec2((x - TextSize.x / 2.0f) - 1.0f, y - 1.0f), IM_COL32(0, 0, 0, 255), Text.c_str());
            pImGuiDraw->AddText(pFont, FontSize, ImVec2((x - TextSize.x / 2.0f) + 1.0f, y - 1.0f), IM_COL32(0, 0, 0, 255), Text.c_str());
            pImGuiDraw->AddText(pFont, FontSize, ImVec2((x - TextSize.x / 2.0f) - 1.0f, y + 1.0f), IM_COL32(0, 0, 0, 255), Text.c_str());

            pImGuiDraw->AddText(pFont, FontSize, ImVec2(x - TextSize.x / 2.0f, y), Color, Text.c_str());
        }
        else
        {
            pImGuiDraw->AddText(pFont, FontSize, ImVec2(x - TextSize.x / 2.0f, y), Color, Text.c_str());
            pImGuiDraw->AddText(pFont, FontSize, ImVec2(x - TextSize.x / 2.0f, y), Color, Text.c_str());
        }
    }
    else
    {
        if (TextBorder)
        {
            pImGuiDraw->AddText(pFont, FontSize, ImVec2(x - 1.0f, y - 1.0f), IM_COL32(0, 0, 0, 255), Text.c_str());
            pImGuiDraw->AddText(pFont, FontSize, ImVec2(x - 1.0f, y + 1.0f), IM_COL32(0, 0, 0, 255), Text.c_str());
            pImGuiDraw->AddText(pFont, FontSize, ImVec2(x + 1.0f, y - 1.0f), IM_COL32(0, 0, 0, 255), Text.c_str());
            pImGuiDraw->AddText(pFont, FontSize, ImVec2(x + 1.0f, y + 1.0f), IM_COL32(0, 0, 0, 255), Text.c_str());
        }
        pImGuiDraw->AddText(pFont, FontSize, ImVec2(x, y), Color, Text.c_str());
        pImGuiDraw->AddText(pFont, FontSize, ImVec2(x, y), Color, Text.c_str());
    }
}

