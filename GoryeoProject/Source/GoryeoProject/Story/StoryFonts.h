#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"

/** SceneData/Fonts 폴더의 글꼴 */
namespace StoryFonts
{
	/** 옛 책의 활자를 닮은 송명체 (SIL OFL 1.1) */
	extern const TCHAR* const Book;
	/** 기록자의 붓글씨. 나눔손글씨 붓 (SIL OFL 1.1) */
	extern const TCHAR* const Brush;

	/** 파일이 없으면 기본 글꼴을 쓴다. */
	FSlateFontInfo Make(const TCHAR* FileName, float FontSize);
}
