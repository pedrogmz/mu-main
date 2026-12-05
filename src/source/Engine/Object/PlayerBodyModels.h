#pragma once

#include "Core/Globals/_enum.h"

#include <array>
#include <string>

namespace Engine::Object
{
// The original body models, and the improved ones that replace them when the S6 player models are off.
inline constexpr const wchar_t* OriginalPlayerModelFolder = L"Data\\Player\\";
inline constexpr const wchar_t* ImprovedPlayerModelFolder = L"Data\\Player\\Updated\\";

struct PlayerBodyPart
{
    int firstSlot;
    const wchar_t* filePrefix;
};

inline constexpr std::array<PlayerBodyPart, 5> PlayerBodyParts{{
    {MODEL_BODY_HELM, L"HelmClass"},
    {MODEL_BODY_ARMOR, L"ArmorClass"},
    {MODEL_BODY_PANTS, L"PantClass"},
    {MODEL_BODY_GLOVES, L"GloveClass"},
    {MODEL_BODY_BOOTS, L"BootClass"},
}};

// The body of a form of a class of a later season: its own files `<part>Class<fileNumber>` in
// LaterClassBodyFolder, opened into the slots of the form's skin. The files are not published with the game;
// without them the form wears the body of its stand-in (CCharacterManager::GetModelStandInClass).
inline constexpr const wchar_t* LaterClassBodyFolder = L"Data\\Player\\NewClasses\\";
inline constexpr const wchar_t* LaterClassBodyTextureFolder = L"Player\\NewClasses\\";

struct LaterClassBody
{
    CLASS_TYPE characterClass;
    const wchar_t* fileNumber;
};

// The numbers are the ones of the season 22 bodies. There is no second Grow Lancer body: the Mirage Lancer wears
// the first.
inline constexpr std::array<LaterClassBody, 9> LaterClassBodies{{
    {CLASS_GROWLANCER, L"08"},
    {CLASS_MIRAGELANCER, L"08"},
    {CLASS_SHININGLANCER, L"308"},
    {CLASS_RUNEWIZARD, L"09"},
    {CLASS_RUNESPELLMASTER, L"209"},
    {CLASS_GRANDRUNEMASTER, L"309"},
    {CLASS_ILLUSIONKNIGHT, L"14"},
    {CLASS_MIRAGEKNIGHT, L"214"},
    {CLASS_ILLUSIONMASTER, L"314"},
}};

// The create-screen face of a class of a later season: its season 22 file NewFace<fileNumber> in
// LaterClassFaceFolder, opened into the class's MODEL_FACE slot. The files are not published with the game; without
// one the class shows the face of its stand-in.
inline constexpr const wchar_t* LaterClassFaceFolder = L"Data\\Logo\\NewClasses\\";
inline constexpr const wchar_t* LaterClassFaceTextureFolder = L"Logo\\NewClasses\\";

struct LaterClassFace
{
    CLASS_TYPE characterClass;
    int fileNumber;
};

inline constexpr std::array<LaterClassFace, 3> LaterClassFaces{{
    {CLASS_GROWLANCER, 8},
    {CLASS_RUNEWIZARD, 9},
    {CLASS_ILLUSIONKNIGHT, 14},
}};

// The file stem, e.g. HelmClass201 for the second form of the Dark Wizard.
std::wstring PlayerBodyFileName(int stage, const PlayerBodyPart& part, int baseClass);
bool HasPlayerBodyForm(int stage, int baseClass);

// Opens the five unequipped body parts into the slots of one class form. Each part comes from
// the improved folder when present and from the original otherwise. Textures are opened later.
void OpenPlayerBodyParts(int stage, int baseClass, bool useS6PlayerModels);
void OpenPlayerClassBodyParts(int baseClass, bool useS6PlayerModels);

// Uses the normal Player texture lookup; an improved part with an unresolved texture is replaced
// by its original, without a missing-texture dialog for the optional improved part.
void OpenPlayerBodyTextures(int stage, int baseClass);

// Opens the bodies of the forms of the classes of later seasons, after the Season 6 bodies: a part without its file
// shares the model of the stand-in's part.
void OpenLaterClassBodyParts();
// Opens the textures of the parts that have their own file.
void OpenLaterClassBodyTextures();
} // namespace Engine::Object
