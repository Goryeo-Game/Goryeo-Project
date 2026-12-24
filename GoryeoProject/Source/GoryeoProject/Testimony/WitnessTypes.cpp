#include "Testimony/WitnessTypes.h"

FText FWitnessTestimony::MakeRecordText(ERecordChoice Method, const TSet<FName>& Knowledge) const
{
	const bool bMasked = Method == ERecordChoice::Masked;
	TArray<FText> Sentences = { bMasked ? MaskedRecord : PlainRecord };
	if (Sentences[0].IsEmpty())
	{
		return FText::GetEmpty();
	}

	for (const FRecordAddition& Addition : RecordAdditions)
	{
		if (bMasked && Addition.bPlainOnly)
		{
			continue;
		}
		const bool bKnown = Addition.AnyOf.ContainsByPredicate([&Knowledge](const FName& KnowledgeId) { return Knowledge.Contains(KnowledgeId); });
		if (bKnown != Addition.bWhenMissing)
		{
			Sentences.Add(Addition.Text);
		}
	}
	return FText::Join(FText::FromString(TEXT(" ")), Sentences);
}
