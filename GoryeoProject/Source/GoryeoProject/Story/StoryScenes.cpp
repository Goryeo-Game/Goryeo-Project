#include "Story/StoryScenes.h"
#include "Rescue/GaegyeongRescue.h"

#define LOCTEXT_NAMESPACE "StoryScenes"

namespace StoryScenes
{
	TArray<FStorySceneInfo> GetAll()
	{
		const FText Alley = LOCTEXT("Episode_Alley", "1-1  임금이 떠난 골목");
		const FText March = LOCTEXT("Episode_March", "1-2  끌려가는 길");
		const FText Yeori = LOCTEXT("Episode_Yeori", "1-2  여리참의 하루");
		return {
			{ EStoryScene::Departure, Alley, LOCTEXT("Departure", "떠나는 밤"), LOCTEXT("Departure_Summary", "임금이 도성을 떠나는 밤, 골목에 남은 네 사람의 이야기를 듣습니다."), TEXT("Departure.jpg") },
			{ EStoryScene::Burning, Alley, LOCTEXT("Burning", "불타는 골목"), LOCTEXT("Burning_Summary", "불길 속에서 이웃들을 찾아 큰길로 데리고 나옵니다."), TEXT("Burning.jpg") },
			{ EStoryScene::Morning, Alley, LOCTEXT("Morning", "불이 꺼진 뒤"), LOCTEXT("Morning_Summary", "재만 남은 골목으로 돌아와, 종이 두 장에 남길 이야기를 고릅니다."), TEXT("Morning.jpg") },
			{ EStoryScene::MarchFirstDay, March, LOCTEXT("MarchFirstDay", "첫째 날"), LOCTEXT("MarchFirstDay_Summary", "줄에 묶여 북쪽으로 걷기 시작합니다."), TEXT("MarchFirstDay.jpg") },
			{ EStoryScene::MarchFirstNight, March, LOCTEXT("MarchFirstNight", "첫째 밤"), LOCTEXT("MarchFirstNight_Summary", "막동과 곱단, 솔이의 이름을 듣고 외웁니다."), TEXT("MarchFirstNight.jpg") },
			{ EStoryScene::MarchSecondDay, March, LOCTEXT("MarchSecondDay", "이튿날"), LOCTEXT("MarchSecondDay_Summary", "뒤처지는 솔이에게 걸음을 맞춥니다."), TEXT("MarchSecondDay.jpg") },
			{ EStoryScene::MarchSecondNight, March, LOCTEXT("MarchSecondNight", "둘째 밤"), LOCTEXT("MarchSecondNight_Summary", "한돌과, 이름을 말하지 않는 사내를 만납니다."), TEXT("MarchSecondNight.jpg") },
			{ EStoryScene::MarchThirdDay, March, LOCTEXT("MarchThirdDay", "사흘째"), LOCTEXT("MarchThirdDay_Summary", "갈림길의 돌무더기를 지나 계속 걷습니다."), TEXT("MarchThirdDay.jpg") },
			{ EStoryScene::MarchThirdNight, March, LOCTEXT("MarchThirdNight", "셋째 밤"), LOCTEXT("MarchThirdNight_Summary", "바우와 막동의 이야기를 듣습니다. 1-1에서 아들의 이름을 물었는지에 따라 말이 달라집니다."), TEXT("MarchThirdNight.jpg") },
			{ EStoryScene::MarchLastMorning, March, LOCTEXT("MarchLastMorning", "빈 자리"), LOCTEXT("MarchLastMorning_Summary", "기침 소리가 멎은 아침, 외운 이름을 떠올립니다."), TEXT("MarchLastMorning.jpg") },
			{ EStoryScene::YeoriDawn, Yeori, LOCTEXT("YeoriDawn", "새벽"), LOCTEXT("YeoriDawn_Summary", "안개 속에서 화살이 쏟아집니다. 칼을 주워 줄을 끊습니다."), TEXT("YeoriDawn.jpg") },
			{ EStoryScene::YeoriNoon, Yeori, LOCTEXT("YeoriNoon", "낮"), LOCTEXT("YeoriNoon_Summary", "안개가 걷힌 들판에서 묶인 사람들을 풀어 줍니다."), TEXT("YeoriNoon.jpg") },
			{ EStoryScene::YeoriEvening, Yeori, LOCTEXT("YeoriEvening", "저녁"), LOCTEXT("YeoriEvening_Summary", "눈보라 치는 숲에서 끝쇠의 발자국을 따라갑니다."), TEXT("YeoriEvening.jpg") } };
	}

	FEarlierStory GetEarlierStory(EStoryScene Scene, bool bAskedMuch)
	{
		FEarlierStory Story;
		auto Heard = [&Story](std::initializer_list<const TCHAR*> WitnessIds)
		{
			for (const TCHAR* WitnessId : WitnessIds)
			{
				Story.HeardWitnessIds.Add(FName(WitnessId));
			}
		};
		auto Know = [&Story](std::initializer_list<const TCHAR*> Names)
		{
			for (const TCHAR* KnownName : Names)
			{
				Story.Knowledge.Add(FName(KnownName));
			}
		};

		// 떠나는 밤에는 네 사람의 이야기를 모두 들은 것으로 한다. 물어볼 말은 실제로 한 번에 들을 수 있는 만큼만 넣는다.
		if (Scene > EStoryScene::Departure)
		{
			Heard({ TEXT("JiChaemun"), TEXT("OpenGateGrandmother"), TEXT("GranaryKeeper"), TEXT("ChildLearningLetters") });
		}
		if (Scene > EStoryScene::Departure && bAskedMuch)
		{
			Know({ TEXT("JiChaemun.People"), TEXT("OpenGateGrandmother.Son"), TEXT("OpenGateGrandmother.Stay"), TEXT("GranaryKeeper.Why"), TEXT("GranaryKeeper.Ledger"),
				TEXT("ChildLearningLetters.Stone"), TEXT("ChildLearningLetters.Home") });
		}
		if (Scene > EStoryScene::Burning)
		{
			Know({ TEXT("Fire.Begun"), TEXT("Fire.GateWritten"), TEXT("Fire.Over") });
			for (const FRescueNeighbor& Neighbor : GaegyeongRescue::GetNeighbors())
			{
				const bool bSaved = bAskedMuch || Neighbor.bStoryPerson;
				Story.Knowledge.Add(FName(*((bSaved ? TEXT("Fire.Saved.") : TEXT("Fire.Lost.")) + Neighbor.NeighborId.ToString())));
				if (bSaved)
				{
					Story.Knowledge.Add(FName(*(TEXT("Fire.Met.") + Neighbor.NeighborId.ToString())));
				}
			}
			for (int32 PaperNumber = 1; bAskedMuch && PaperNumber <= GaegyeongRescue::GetPapers().Num(); ++PaperNumber)
			{
				Story.Knowledge.Add(FName(*FString::Printf(TEXT("Fire.Paper%d"), PaperNumber)));
			}
		}
		if (Scene > EStoryScene::Morning && bAskedMuch)
		{
			Know({ TEXT("After.StoneName") });
		}

		// 끌려가는 길에서는 밤마다 모두의 이름을 들어야 넘어가므로, 이름은 언제나 안다.
		if (Scene > EStoryScene::MarchFirstDay && bAskedMuch)
		{
			Know({ TEXT("March.Bowed") });
		}
		if (Scene > EStoryScene::MarchFirstNight)
		{
			Heard({ TEXT("Makdong1"), TEXT("Gopdan1"), TEXT("Soli1") });
			if (bAskedMuch)
			{
				Know({ TEXT("Makdong1.Whom"), TEXT("Gopdan1.Why"), TEXT("Soli1.Sister") });
			}
		}
		if (Scene > EStoryScene::MarchSecondDay && bAskedMuch)
		{
			Know({ TEXT("March.SoliHelped") });
		}
		if (Scene > EStoryScene::MarchSecondNight)
		{
			Heard({ TEXT("Handol2"), TEXT("Kkeutsoe2") });
			if (bAskedMuch)
			{
				Know({ TEXT("Handol2.Arm"), TEXT("Kkeutsoe2.Road") });
			}
		}
		if (Scene > EStoryScene::MarchThirdNight)
		{
			Heard({ TEXT("Bau3"), TEXT("Makdong3") });
			Know({ bAskedMuch ? TEXT("Bau3.Known") : TEXT("Bau3.Unknown") });
			if (bAskedMuch)
			{
				Know({ TEXT("Bau3.Letter"), TEXT("Makdong3.Daughter") });
			}
		}
		if (Scene > EStoryScene::MarchLastMorning)
		{
			Heard({ TEXT("Gopdan4") });
			Know({ bAskedMuch ? TEXT("Gopdan4.Right") : TEXT("Gopdan4.Other") });
		}
		if (Scene > EStoryScene::YeoriNoon && bAskedMuch)
		{
			Know({ TEXT("Yeori.AllFreed") });
		}
		return Story;
	}
}

#undef LOCTEXT_NAMESPACE
