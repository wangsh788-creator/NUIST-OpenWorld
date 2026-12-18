#include "NingliuMode.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "HAL/FileManager.h"

namespace {
constexpr auto Current = TEXT("Arrival.json");
constexpr auto Backup = TEXT("BeforeSandbox.json");
constexpr auto LastGood = TEXT("LastGood.json");
constexpr auto PreviousJourney = TEXT("PreviousJourney.json");

bool SafeWrite(const FString& Path, const FString& Value) {
    if (Path.IsEmpty() || Value.IsEmpty())
        return false;
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
    FString Tmp = Path + TEXT(".tmp");
    if (!FFileHelper::SaveStringToFile(Value, *Tmp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        return false;
    return IFileManager::Get().Move(*Path, *Tmp, true, false, false, true);
}

bool CommitJourney(const FString& Dir, const FString& Data) {
    if (Dir.IsEmpty() || !SafeWrite(Dir / Current, Data))
        return false;
    // Keep the same successful frame independently of sandbox and new-game
    // snapshots, which can refer to an older journey. A failed secondary
    // write leaves the committed primary slot readable.
    if (!SafeWrite(Dir / LastGood, Data))
        UE_LOG(LogTemp, Warning, TEXT("N219 could not update the recovery copy"));
    return true;
}
} // namespace

FString ANingliuMode::SaveDirectory() const {
    // A verification run may only use the newly generated test directory.
    if (bTest)
        return VerificationSlots;
    return FPaths::ProjectSavedDir() / TEXT("SaveGames");
}

bool ANingliuMode::HasSavedJourney() const {
    const FString dir = SaveDirectory();
    if (dir.IsEmpty())
        return false;
    return FPaths::FileExists(dir / Current) || FPaths::FileExists(dir / LastGood) ||
           FPaths::FileExists(dir / Backup) || FPaths::FileExists(dir / PreviousJourney);
}

void ANingliuMode::BeginJourney(bool bReplace) {
    if (Page != ENLPage::Profile || !Sim)
        return;
    const FString dir = SaveDirectory();
    if (bHasSave && !bReplace) {
        bConfirmJourney = true;
        PageChoice = nl::ui::CancelRestart;
        Clicks.Reset();
        KeyDelay = 0.25;
        ConfirmMessage.Reset();
        return;
    }
    if (bReplace && !dir.IsEmpty()) {
        // Preserve the first playable journey, using exactly the resume
        // validator. A damaged primary must never displace a good fallback.
        FString data;
        bool allUnreadable = false;
        for (const TCHAR* name : {Current, LastGood, Backup, PreviousJourney}) {
            const FString candidate = dir / name;
            if (!FPaths::FileExists(candidate))
                continue;
            allUnreadable = true;
            FString probe;
            if (!FFileHelper::LoadFileToString(probe, *candidate) || !LoadText(probe, true))
                continue;
            if (FCString::Strcmp(name, PreviousJourney) != 0)
                data = MoveTemp(probe);
            allUnreadable = false;
            break;
        }
        bool ok = data.IsEmpty() || SafeWrite(dir / PreviousJourney, data);
        if (allUnreadable) {
            // No recognised version was readable. Keep byte-for-byte originals,
            // including data from a possible newer version, before replacement.
            const FString recovered =
                dir / (TEXT("Unrecognized-") + FGuid::NewGuid().ToString(EGuidFormats::Digits));
            auto& fs = IFileManager::Get();
            ok = fs.MakeDirectory(*recovered, true);
            for (const TCHAR* name : {Current, LastGood, Backup, PreviousJourney}) {
                const FString slot = dir / name;
                if (!ok || !fs.FileExists(*slot))
                    continue;
                ok = fs.Copy(*(recovered / name), *slot, false) == COPY_OK;
            }
        }
        if (!ok) {
            ConfirmMessage = TEXT("备份未成功，请检查磁盘空间。原存档已保留。");
            return;
        }
    }
    bGameStarted = false;
    Start(false);
    if (!Save(false) && !bTest)
        Note(TEXT("旅程暂时无法保存。请检查本机目录和磁盘空间。"), 6.0);
}

bool ANingliuMode::Save(bool bFeedback) {
    const FString dir = SaveDirectory();
    if (dir.IsEmpty() || !bReady || !bGameStarted || !Sim)
        return false;
    if (bSandbox) {
        if (bFeedback)
            Note(TEXT("自由漫游不会写入主线存档。"));
        return false;
    }
    SyncTermClock();
    if (!Semester.valid(int(CurrentTime()))) {
        Note(TEXT("学期记录异常，已保留原存档。"), 4.0);
        return false;
    }
    // Validate exactly what will reach both slots before replacing either one.
    const FString candidate = SaveText();
    if (!LoadText(candidate, true)) {
        LastSave = Seconds;
        Note(TEXT("当前进度暂时无法保存，原存档已保留。请换个位置后按 F6 重试。"), 4.0);
        return false;
    }
    const bool ok = CommitJourney(dir, candidate);
    bHasSave |= ok;
    LastSave = Seconds;
    if (bFeedback)
        Note(ok ? TEXT("旅程已保存。") : TEXT("存档写入失败，请检查磁盘空间。"));
    return ok;
}

bool ANingliuMode::Resume() {
    const FString dir = SaveDirectory();
    if (dir.IsEmpty())
        return false;
    FString Data;
    if (FFileHelper::LoadFileToString(Data, *(dir / Current)) && LoadText(Data)) {
        if (!Toast.Contains(TEXT("返回校内")) && !Toast.Contains(TEXT("移回校内")))
            Note(TEXT("欢迎回来，") + Person.Name + TEXT("。"));
        return true;
    }
    if (FFileHelper::LoadFileToString(Data, *(dir / LastGood)) && LoadText(Data)) {
        Note(TEXT("已从最近一次保存的副本恢复进度。"));
        return true;
    }
    if (FFileHelper::LoadFileToString(Data, *(dir / Backup)) && LoadText(Data)) {
        Note(TEXT("已读取进入自由漫游之前的备份。"));
        return true;
    }
    if (FFileHelper::LoadFileToString(Data, *(dir / PreviousJourney)) && LoadText(Data)) {
        Note(TEXT("已从上一段旅程的备份恢复。"));
        return true;
    }
    Note(TEXT("没有可读取的存档。"));
    return false;
}

void ANingliuMode::Sandbox() {
    if (!bGameStarted || !Sim)
        return;
    if (!bSandbox) {
        FString candidate = SaveText();
        if (!LoadText(candidate, true)) {
            Note(TEXT("无法备份当前进度，已留在主线。请换个位置后按 F5 重试。"), 4.0);
            return;
        }
        StoryBackup = MoveTemp(candidate);
        const FString dir = SaveDirectory();
        bool saved = dir.IsEmpty();
        if (!dir.IsEmpty()) {
            const bool copy = SafeWrite(dir / Backup, StoryBackup);
            const bool active = CommitJourney(dir, StoryBackup);
            bHasSave |= copy || active;
            saved = copy && active;
            LastSave = Seconds;
        }
        EnableFreedom();
        Note(saved ? TEXT("自由漫游  ·  Q 漫游面板    Z 飞行    M 传送    F5 返回旅程")
                   : TEXT("已在内存保留当前旅程，磁盘备份未完整写入。"),
             6.1);
    } else {
        if (!StoryBackup.IsEmpty() && LoadText(StoryBackup)) {
            Note(TEXT("已恢复进入自由漫游前的旅程。"));
            return;
        }
        if (StoryBackup.IsEmpty() && !bHasSave) {
            LeaveSchool(false);
            Kit = {};
            Flight.reset();
            bSandbox = false;
            bGameStarted = false;
            Open(ENLPage::Profile);
            return;
        }
        if (!Resume()) {
            if (StoryBackup.IsEmpty()) {
                LeaveSchool(false);
                Kit = {};
                Flight.reset();
                bSandbox = false;
                bGameStarted = false;
                Open(ENLPage::Home);
                Note(TEXT("存档无法读取，可选新生报到。原文件仍保留。"), 7.0);
            } else {
                bSandbox = true;
                Note(TEXT("读取原进度失败，主线文件没有被改动。"));
            }
        }
    }
}

// The camera control belongs to the player, independent of story slots.
// In particular, returning from free play cannot undo an adjustment.
void ANingliuMode::ReadLookSetting() {
    // v1 stored a percentage of 0.00255 radians per mouse unit.
    // The new neutral point is exactly the v1 maximum. A legacy value
    // (including 300) must never be interpreted as another 3x multiplier.
    LookPercent = 100;
    const FString dir = bTest ? VerificationSlots : FPaths::ProjectSavedDir() / TEXT("Config");
    if (dir.IsEmpty())
        return;
    FString text;
    if (!FFileHelper::LoadFileToString(text, *(dir / TEXT("NingliuLook.txt"))))
        return;
    text.TrimStartAndEndInline();
    if (!text.RemoveFromStart(TEXT("v2/"), ESearchCase::CaseSensitive))
        return;
    const int value = FCString::Atoi(*text);
    if (value >= 50 && value <= 300 && value % 5 == 0 && text == FString::FromInt(value))
        LookPercent = value;
}

void ANingliuMode::AdjustLook(int Delta) {
    LookPercent = Delta ? FMath::Clamp(LookPercent + Delta, 50, 300) : 100;
    const FString dir = bTest ? VerificationSlots : FPaths::ProjectSavedDir() / TEXT("Config");
    if (!dir.IsEmpty() &&
        !SafeWrite(dir / TEXT("NingliuLook.txt"), TEXT("v2/") + FString::FromInt(LookPercent))) {
        Note(TEXT("本次已调整，暂时无法保存视角设置。"), 3.0);
        return;
    }
    Scene.Sound(TEXT("message"), 0.08 * SoundVolume);
}
