#include "Rescue/GaegyeongRescue.h"

#define LOCTEXT_NAMESPACE "GaegyeongRescue"

// 아래 대사와 글은 모두 지어낸 것이다. 이야기의 전체 흐름은 docs/02_에피소드_1-1_이야기.md에 있다.
// 글을 고치면 펼친 종이 그림도 다시 만들어야 한다. (tools/scene/papers.py)
// 목소리 파일의 이름은 대사의 키와 같다. (예: NeighborWoman_Call_1.wav)

TArray<FRescueNeighbor> GaegyeongRescue::GetNeighbors()
{
	TArray<FRescueNeighbor> Neighbors;

	{
		FRescueNeighbor& Woman = Neighbors.AddDefaulted_GetRef();
		Woman.NeighborId = TEXT("NeighborWoman");
		Woman.DisplayName = LOCTEXT("NeighborWoman_Name", "길을 잃은 아낙");
		Woman.UnseenName = LOCTEXT("NeighborWoman_Unseen", "연기 속의 목소리");
		Woman.Calls = {
			LOCTEXT("NeighborWoman_Call_1", "여기요! 여기 사람 있어요!"),
			LOCTEXT("NeighborWoman_Call_2", "콜록, 콜록. 누구 없어요? 아무것도 안 보여요!"),
			LOCTEXT("NeighborWoman_Call_3", "저 여기 있어요! 그냥 가지 마세요!") };
		Woman.FoundLine = LOCTEXT("NeighborWoman_Found_1", "아이고, 살았다. 손 좀 잡아 주세요. 앞이 하나도 안 보여요.");
		Woman.SafeLine = LOCTEXT("NeighborWoman_Safe_1", "이제야 숨이 쉬어지네. 고마워요, 정말 고마워요.");
		Woman.SavedNote = LOCTEXT("NeighborWoman_Saved", "연기 속에서 길을 잃은 아낙이 큰길로 나갔다.");
		Woman.LostNote = LOCTEXT("NeighborWoman_Lost", "연기 속에서 부르던 아낙의 목소리가 멎었다.");
		Woman.WalkSpeed = 290.0f;
		Woman.EnduranceSeconds = 210.0f;
		Woman.AbsentIfKnown = TEXT("GranaryKeeper.Tell");
	}

	{
		FRescueNeighbor& Youth = Neighbors.AddDefaulted_GetRef();
		Youth.NeighborId = TEXT("NeighborYouth");
		Youth.DisplayName = LOCTEXT("NeighborYouth_Name", "다리를 다친 청년");
		Youth.UnseenName = LOCTEXT("NeighborYouth_Unseen", "들보 너머의 목소리");
		Youth.Calls = {
			LOCTEXT("NeighborYouth_Call_1", "이쪽이요, 이쪽! 들보에 막혀서 못 나가요!"),
			LOCTEXT("NeighborYouth_Call_2", "거기 누구 있죠? 나 아직 여기 있어요!"),
			LOCTEXT("NeighborYouth_Call_3", "콜록, 콜록. 연기가 자꾸 들어와요!") };
		Youth.FoundLine = LOCTEXT("NeighborYouth_Found_1", "다리를 좀 다쳤어요. 걸을 수는 있으니까, 천천히만 가 주세요.");
		Youth.SafeLine = LOCTEXT("NeighborYouth_Safe_1", "하마터면 저기서 못 나올 뻔했네. 이 은혜는 안 잊을게요.");
		Youth.SavedNote = LOCTEXT("NeighborYouth_Saved", "들보에 갇힌 청년이 다리를 끌며 걸어 나갔다.");
		Youth.LostNote = LOCTEXT("NeighborYouth_Lost", "들보 너머에서 청년이 더는 대답하지 않았다.");
		Youth.WalkSpeed = 185.0f;
		Youth.EnduranceSeconds = 330.0f;
	}

	{
		FRescueNeighbor& Elder = Neighbors.AddDefaulted_GetRef();
		Elder.NeighborId = TEXT("NeighborElder");
		Elder.DisplayName = LOCTEXT("NeighborElder_Name", "불에 갇힌 노인");
		Elder.UnseenName = LOCTEXT("NeighborElder_Unseen", "불길 너머의 목소리");
		Elder.Calls = {
			LOCTEXT("NeighborElder_Call_1", "거기 누구 없나! 불 때문에 나갈 수가 없네!"),
			LOCTEXT("NeighborElder_Call_2", "콜록, 콜록. 나는 놔두고 젊은 사람들부터 챙기게."),
			LOCTEXT("NeighborElder_Call_3", "물 좀 없나! 불이 자꾸 이쪽으로 오네!") };
		Elder.FoundLine = LOCTEXT("NeighborElder_Found_1", "허, 여기까지 들어왔나. 나 같은 늙은이가 뭐라고. 그래, 가세.");
		Elder.SafeLine = LOCTEXT("NeighborElder_Safe_1", "가만, 오늘이 설이지. 이 나이에 새해를 또 보네.");
		Elder.SavedNote = LOCTEXT("NeighborElder_Saved", "불에 갇힌 노인이 새해 첫날을 살아서 보았다.");
		Elder.LostNote = LOCTEXT("NeighborElder_Lost", "젊은 사람들부터 챙기라던 노인을 끝내 찾지 못했다.");
		Elder.WalkSpeed = 210.0f;
		Elder.EnduranceSeconds = 470.0f;
		Elder.BlockingFires = { 10, 11 };
	}

	return Neighbors;
}

TArray<FRescuePaper> GaegyeongRescue::GetPapers()
{
	return {
		{ LOCTEXT("Paper_1_Title", "꾸어 온 쌀"),
			LOCTEXT("Paper_1_Body", "설에 쓸 떡쌀 두 되를 옆집에서 꾸었다. 봄에 갚기로 했다. 잊지 말 것.") },
		{ LOCTEXT("Paper_2_Title", "부치지 못한 편지"),
			LOCTEXT("Paper_2_Body", "통주에 있는 조카에게. 솜옷을 보낸다. 받거든 받았다는 말만이라도 전해 다오.") },
		{ LOCTEXT("Paper_3_Title", "집을 고친 날"),
			LOCTEXT("Paper_3_Body", "지붕을 새로 이었다. 다섯 사람이 하루를 꼬박 일했다. 이제 십 년은 걱정이 없겠다.") },
		{ LOCTEXT("Paper_4_Title", "글씨 연습"),
			LOCTEXT("Paper_4_Body", "편안할 안(安). 같은 글자가 스무 번 적혀 있다. 뒤로 갈수록 반듯하고, 마지막 글자는 타 버렸다.") },
	};
}

#undef LOCTEXT_NAMESPACE
