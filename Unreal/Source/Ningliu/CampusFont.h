#pragma once
#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"

// Use the installed Chinese typefaces. No system font is redistributed.
inline FSlateFontInfo CampusFont(float Points, bool Bold = false) {
    auto Load = [](const TCHAR* Name) {
        FString Face = FString(TEXT("C:/Windows/Fonts/")) + Name;
        if (!FPaths::FileExists(Face))
            Face = FPaths::EngineContentDir() / TEXT("Slate/Fonts/DroidSansFallback.ttf");
        return MakeShared<FCompositeFont>(FName(TEXT("Regular")), Face, EFontHinting::Default,
                                          EFontLoadingPolicy::LazyLoad);
    };
    static auto Regular = Load(TEXT("msyh.ttc")), Heavy = Load(TEXT("msyhbd.ttc"));
    return FSlateFontInfo(Bold ? Heavy : Regular, Points);
}
