#include "Story/StoryFonts.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"

namespace StoryFonts
{
	const TCHAR* const Book = TEXT("SongMyung-Regular.ttf");
	const TCHAR* const Brush = TEXT("NanumBrushScript-Regular.ttf");

	FSlateFontInfo Make(const TCHAR* FileName, float FontSize)
	{
		static TMap<FString, TSharedPtr<const FCompositeFont>> LoadedFonts;
		TSharedPtr<const FCompositeFont>& LoadedFont = LoadedFonts.FindOrAdd(FileName);
		if (!LoadedFont.IsValid())
		{
			const FString FontPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("SceneData/Fonts") / FileName);
			if (!FPaths::FileExists(FontPath))
			{
				return FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), FontSize);
			}
			LoadedFont = MakeShared<FCompositeFont>(NAME_None, FontPath, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
		}
		return FSlateFontInfo(LoadedFont, FontSize);
	}
}
