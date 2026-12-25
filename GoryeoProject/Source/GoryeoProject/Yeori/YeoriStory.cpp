#include "Yeori/YeoriStory.h"
#include "March/NorthMarch.h"
#include "Story/PassingDaysActor.h"

#define LOCTEXT_NAMESPACE "YeoriStory"

// 1011년 음력 1월 22일 여리참에서 하루에 세 번 싸워 1,000여 명을 되찾은 일은 『고려사절요』에 있다. (docs/03 2장)
// 목소리 파일의 이름은 대사의 키와 같다.
namespace YeoriText
{
	struct FNamedLine
	{
		const TCHAR* Name;
		FText Text;
	};

	const TArray<FNamedLine>& GetLines()
	{
		static const TArray<FNamedLine> Lines =
		{
			// 새벽: 화살이 날아오기 전
			{ TEXT("Gopdan_Fog_1"), LOCTEXT("Gopdan_Fog_1", "왜 멈췄을까요. 아직 해도 안 떴는데.") },
			{ TEXT("Handol_Fog_1"), LOCTEXT("Handol_Fog_1", "조용히 해 봐. 새가 안 울어.") },
			{ TEXT("Soli_Fog_1"), LOCTEXT("Soli_Fog_1", "저기 누가 서 있어요. 아까부터 계속요.") },
			{ TEXT("Handol_Fog_2"), LOCTEXT("Handol_Fog_2", "엎드려!") },
			// 새벽: 화살이 쏟아지는 동안
			{ TEXT("Bau_Arrow_1"), LOCTEXT("Bau_Arrow_1", "머리 드시면 안 됩니다. 수레 뒤로 붙으십시오.") },
			{ TEXT("Bau_Arrow_2"), LOCTEXT("Bau_Arrow_2", "숙이십시오!") },
			{ TEXT("Soli_Knife_1"), LOCTEXT("Soli_Knife_1", "저기 칼이요! 눈 위에 떨어졌어요.") },
			{ TEXT("Handol_Knife_1"), LOCTEXT("Handol_Knife_1", "화살이 멎으면 가. 휘파람 소리가 나면 바로 엎드리고.") },
			// 새벽: 줄을 끊을 때
			{ TEXT("Handol_Cut_1"), LOCTEXT("Handol_Cut_1", "됐어. 나는 됐으니까 저쪽부터 끊어 줘.") },
			{ TEXT("Gopdan_Cut_1"), LOCTEXT("Gopdan_Cut_1", "또 문이 열렸네요. 이번에도 열렸어요.") },
			{ TEXT("Soli_Cut_1"), LOCTEXT("Soli_Cut_1", "손이 이상해요. 제 손이 아닌 것 같아요.") },
			{ TEXT("Bau_Cut_1"), LOCTEXT("Bau_Cut_1", "고맙습니다. 솔이는 제가 업고 가겠습니다.") },
			{ TEXT("Soldier_Dawn_1"), LOCTEXT("Soldier_Dawn_1", "고려 사람이오! 일어날 수 있으면 뛰시오!") },
			// 새벽: 끝쇠가 길을 막아선다
			{ TEXT("Kkeutsoe_Way_1"), LOCTEXT("Kkeutsoe_Way_1", "그쪽은 안 되오. 거란 말이 돌아오는 길이오.") },
			{ TEXT("Handol_Way_1"), LOCTEXT("Handol_Way_1", "네가 그걸 어떻게 알아.") },
			{ TEXT("Kkeutsoe_Way_2"), LOCTEXT("Kkeutsoe_Way_2", "내가 가르쳐 준 길이니까.") },
			{ TEXT("Kkeutsoe_Way_3"), LOCTEXT("Kkeutsoe_Way_3", "개울 건너에 숲이 있소. 거긴 아직 아무한테도 말하지 않았소.") },

			// 낮: 들판
			{ TEXT("Handol_Field_1"), LOCTEXT("Handol_Field_1", "안개가 걷혔어. 저기, 아직 묶인 사람들이 있어.") },
			{ TEXT("Bau_Field_1"), LOCTEXT("Bau_Field_1", "아이부터 숲에 데려다 놓겠습니다. 칼은 갖고 계십시오.") },
			{ TEXT("Handol_Horse_1"), LOCTEXT("Handol_Horse_1", "말이 온다! 눈 속에 엎드려!") },
			{ TEXT("Handol_Horse_2"), LOCTEXT("Handol_Horse_2", "괜찮아? 땅이 울리면 바로 엎드려야 해.") },
			{ TEXT("Woman_Free_1"), LOCTEXT("Woman_Free_1", "우리 아이가 앞줄에 있었어요. 아이 못 보셨어요?") },
			{ TEXT("Man_Free_1"), LOCTEXT("Man_Free_1", "저 북소리, 우리 편입니까? 정말 우리 편이에요?") },
			{ TEXT("Youth_Free_1"), LOCTEXT("Youth_Free_1", "다리에 힘이 안 들어가요. 조금만, 조금만 있다가요.") },
			{ TEXT("Old_Free_1"), LOCTEXT("Old_Free_1", "나는 됐네. 젊은 사람부터 풀어 주게.") },
			{ TEXT("Old_Free_2"), LOCTEXT("Old_Free_2", "허, 고집은. 그래, 같이 가세.") },
			{ TEXT("Man_Far_1"), LOCTEXT("Man_Far_1", "여기까지 올 줄은 몰랐소. 다들 그냥 지나갔거든.") },
			{ TEXT("Youth_Far_1"), LOCTEXT("Youth_Far_1", "형이 저기 쓰러져 있어요. 아니, 말하지 마세요. 저도 알아요.") },
			{ TEXT("Soldier_Noon_1"), LOCTEXT("Soldier_Noon_1", "여기는 우리가 막겠소! 숲으로 가시오, 어서!") },
			// 낮: 숲 앞에서
			{ TEXT("Handol_Trust_1"), LOCTEXT("Handol_Trust_1", "저자를 어떻게 믿고 따라가.") },
			{ TEXT("Kkeutsoe_Trust_1"), LOCTEXT("Kkeutsoe_Trust_1", "믿지 말고, 발자국만 따라오게.") },
			{ TEXT("Gopdan_Trust_1"), LOCTEXT("Gopdan_Trust_1", "저 사람 신발을 봐요. 우리 중에 제일 먼저 젖었어요.") },
			{ TEXT("Handol_Trust_2"), LOCTEXT("Handol_Trust_2", "길이 틀리면 그때는 내가 가만 안 둬.") },
			{ TEXT("Kkeutsoe_Trust_2"), LOCTEXT("Kkeutsoe_Trust_2", "그러시오. 앞장설 테니 뒤에서 보고 있으시오.") },

			// 저녁: 눈보라 치는 숲
			{ TEXT("Kkeutsoe_Snow_1"), LOCTEXT("Kkeutsoe_Snow_1", "내가 밟은 자리만 밟으시오. 옆은 허리까지 빠지오.") },
			{ TEXT("Kkeutsoe_Snow_2"), LOCTEXT("Kkeutsoe_Snow_2", "여기서부터는 말하지 마시오. 소리가 골짜기로 내려가오.") },
			{ TEXT("Kkeutsoe_Patrol_1"), LOCTEXT("Kkeutsoe_Patrol_1", "불빛이오. 엎드리시오. 움직이지 말고.") },
			{ TEXT("Handol_Patrol_1"), LOCTEXT("Handol_Patrol_1", "저놈이 돌을 던졌어. 우리한테 오는 걸 저쪽으로 돌린 거야.") },
			{ TEXT("Kkeutsoe_Patrol_2"), LOCTEXT("Kkeutsoe_Patrol_2", "지나갔소. 일어나시오.") },
			{ TEXT("Bau_Lost_1"), LOCTEXT("Bau_Lost_1", "이쪽입니다! 발자국이 여기 있습니다!") },
			{ TEXT("Handol_Count_1"), LOCTEXT("Handol_Count_1", "잠깐. 하나가 비어. 맨 뒤에 오던 할머니가 없어.") },
			{ TEXT("Bau_Count_1"), LOCTEXT("Bau_Count_1", "이름을 아는 분 계십니까? 불러 보게요.") },
			{ TEXT("Gopdan_Count_1"), LOCTEXT("Gopdan_Count_1", "아무도 안 물어봤어요. 사흘을 같이 걸었는데.") },
			{ TEXT("Kkeutsoe_Count_1"), LOCTEXT("Kkeutsoe_Count_1", "눈이 발자국을 덮고 있소. 되돌아갈 거면 지금이오.") },
			// 저녁: 되돌아가 찾았을 때
			{ TEXT("Deokgeum_Call_1"), LOCTEXT("Deokgeum_Call_1", "거기 누구 있소? 나는 못 가니 그냥들 가시오.") },
			{ TEXT("Deokgeum_Found_1"), LOCTEXT("Deokgeum_Found_1", "왜 왔소. 늙은이 하나 없다고 표도 안 날 텐데.") },
			{ TEXT("Deokgeum_Name_1"), LOCTEXT("Deokgeum_Name_1", "덕금이오. 붙잡히고 나서 내 이름 물어본 사람은 처음이네.") },
			{ TEXT("Deokgeum_Name_2"), LOCTEXT("Deokgeum_Name_2", "불러 봐요. 대답할 테니. 그래, 여기 있소.") },
			{ TEXT("Handol_Back_1"), LOCTEXT("Handol_Back_1", "찾았구나. 하나도 안 비었어. 다 왔어.") },
			// 저녁: 그대로 갔을 때
			{ TEXT("Kkeutsoe_Back_1"), LOCTEXT("Kkeutsoe_Back_1", "먼저들 가시오. 저 바위까지는 곧은 길이오.") },
			{ TEXT("Handol_Alone_1"), LOCTEXT("Handol_Alone_1", "도망간 거 아니야? 저럴 줄 알았어.") },
			{ TEXT("Kkeutsoe_Late_1"), LOCTEXT("Kkeutsoe_Late_1", "늦었소. 할머니 걸음이 느려서.") },
			{ TEXT("Handol_Late_1"), LOCTEXT("Handol_Late_1", "그래. 맞는 길로 왔네.") },
			// 저녁: 바위 아래
			{ TEXT("Gopdan_Rock_1"), LOCTEXT("Gopdan_Rock_1", "북소리가 그쳤어요. 이긴 걸까요?") },
			{ TEXT("Soldier_Rock_1"), LOCTEXT("Soldier_Rock_1", "거기 고려 사람이오? 모두 몇 명이오?") },
			{ TEXT("Bau_Rock_1"), LOCTEXT("Bau_Rock_1", "세어 보겠습니다. 하나도 빠뜨리지 않고요.") },
		};
		return Lines;
	}

	FStoryDay MakeEntry(const FText& EntryName, const TArray<FText>& Rows)
	{
		FStoryDay Entry;
		Entry.DayName = EntryName;
		Entry.Rows = Rows;
		return Entry;
	}
}

namespace YeoriStory
{
	FText GetTitle(EYeoriStage Stage)
	{
		switch (Stage)
		{
		case EYeoriStage::Dawn:
			return LOCTEXT("Title_Dawn", "여리참, 새벽");
		case EYeoriStage::Noon:
			return LOCTEXT("Title_Noon", "여리참, 낮");
		default:
			return LOCTEXT("Title_Evening", "여리참, 저녁");
		}
	}

	FSceneLine GetLine(const TCHAR* LineName)
	{
		FSceneLine Line;
		Line.VoiceName = LineName;
		Line.VoiceName.Split(TEXT("_"), &Line.SpeakerId, nullptr);
		const TArray<YeoriText::FNamedLine>& Lines = YeoriText::GetLines();
		const YeoriText::FNamedLine* Found = Lines.FindByPredicate([LineName](const YeoriText::FNamedLine& Candidate) { return FCString::Strcmp(Candidate.Name, LineName) == 0; });
		ensureMsgf(Found, TEXT("No line named %s"), LineName);
		if (Found)
		{
			Line.Text = Found->Text;
		}
		return Line;
	}

	FText GetSpeakerName(const FString& SpeakerId, const TSet<FName>& Knowledge)
	{
		if (SpeakerId == TEXT("Deokgeum"))
		{
			return Knowledge.Contains(TEXT("Yeori.Deokgeum")) ? LOCTEXT("Deokgeum", "덕금") : LOCTEXT("Deokgeum_Unknown", "맨 뒤에 오던 할머니");
		}
		if (SpeakerId == TEXT("Soldier"))
		{
			return LOCTEXT("Soldier", "고려 군사");
		}
		if (SpeakerId == TEXT("Woman"))
		{
			return LOCTEXT("Woman", "묶인 아낙");
		}
		if (SpeakerId == TEXT("Man"))
		{
			return LOCTEXT("Man", "묶인 사내");
		}
		if (SpeakerId == TEXT("Youth"))
		{
			return LOCTEXT("Youth", "묶인 젊은이");
		}
		if (SpeakerId == TEXT("Old"))
		{
			return LOCTEXT("Old", "묶인 노인");
		}
		return NorthMarch::GetSpeakerName(SpeakerId, Knowledge);
	}

	FPassingDaysScene GetPassage(EYeoriStage Stage)
	{
		using namespace YeoriText;

		FPassingDaysScene Scene;
		Scene.CoverSeconds = 2.4f;
		switch (Stage)
		{
		case EYeoriStage::Dawn:
			// 앞 장면의 마지막 화면이 이미 어둡다.
			Scene.CoverSeconds = 0.05f;
			Scene.Days = { MakeEntry(LOCTEXT("Passage_Dawn", "여리참, 새벽"), {
				LOCTEXT("Passage_Dawn_1", "안개가 짙어 앞사람의 등도 흐렸다."),
				LOCTEXT("Passage_Dawn_2", "줄이 멈춘 까닭을 아무도 몰랐다.") }) };
			break;
		case EYeoriStage::Noon:
			Scene.Days = { MakeEntry(LOCTEXT("Passage_Noon", "낮"), {
				LOCTEXT("Passage_Noon_1", "안개가 걷히자, 숨을 곳 없는 들판이 드러났다."),
				LOCTEXT("Passage_Noon_2", "두 번째 북이 울렸다.") }) };
			break;
		default:
			Scene.Days = { MakeEntry(LOCTEXT("Passage_Evening", "저녁"), {
				LOCTEXT("Passage_Evening_1", "세 번째 북이 울릴 때 눈보라가 쳤다."),
				LOCTEXT("Passage_Evening_2", "앞사람이 보이지 않아, 발자국을 보고 걸었다.") }) };
			break;
		}
		return Scene;
	}

	FPassingDaysScene GetClosing(const TSet<FName>& Knowledge)
	{
		using namespace YeoriText;

		const bool bNameKnown = Knowledge.Contains(TEXT("Yeori.Deokgeum"));
		FPassingDaysScene Scene;
		Scene.CoverDelay = 1.5f;
		Scene.CoverSeconds = 3.5f;
		Scene.SecondsPerLetter = 0.075f;
		Scene.bEnding = true;
		Scene.Days = {
			MakeEntry(LOCTEXT("Closing_Night", "그날 밤"), { bNameKnown
				? LOCTEXT("Closing_Night_Known", "이름 하나를 더 외웠다. 덕금.")
				: LOCTEXT("Closing_Night_Lost", "맨 뒤에 오던 할머니의 이름은 끝내 묻지 못했다.") }),
			MakeEntry(LOCTEXT("Closing_Recorded", "사료에 남은 일"), {
				LOCTEXT("Closing_Recorded_1", "1011년 음력 1월 22일, 양규는 여리참에서 하루에 세 번 싸워 모두 이겼다."),
				LOCTEXT("Closing_Recorded_2", "되찾은 사람은 1,000여 명이라고 한다.") }),
			MakeEntry(LOCTEXT("Closing_Imagined", "지어낸 이야기"), {
				LOCTEXT("Closing_Imagined_1", "숲으로 난 길과, 그 길을 안내한 사내는 지어낸 것이다."),
				LOCTEXT("Closing_Imagined_2", "되찾은 1,000여 명의 이름은 전하지 않는다.") }),
			MakeEntry(LOCTEXT("Closing_Next", "다음 장면"), { LOCTEXT("Closing_Next_1", "모닥불.") }) };
		return Scene;
	}
}

#undef LOCTEXT_NAMESPACE
