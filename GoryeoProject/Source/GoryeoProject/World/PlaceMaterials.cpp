#include "World/PlaceMaterials.h"
#include "Engine/SubsurfaceProfile.h"
#include "Engine/Texture2D.h"
#include "GoryeoProject.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "TextureResource.h"
#include "World/StoryPlaceData.h"

#if WITH_EDITOR
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionDepthFade.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionPixelDepth.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionTime.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#endif

namespace PlaceMaterials
{
	const FName AlbedoParameter(TEXT("Albedo"));
	const FName DetailParameter(TEXT("Detail"));
	const FName TintParameter(TEXT("Tint"));
	const FName SnowParameter(TEXT("Snow"));
	const FName RoughnessParameter(TEXT("RoughnessScale"));
	const FName EmissiveParameter(TEXT("Emissive"));
	const FName BumpParameter(TEXT("Bump"));
	const FName SpecularParameter(TEXT("Specular"));
	const FName MetallicParameter(TEXT("Metallic"));
	const FName FrameParameter(TEXT("Frame"));
	const FName NextFrameParameter(TEXT("NextFrame"));
	const FName PhaseParameter(TEXT("Phase"));
	const FName SpeedParameter(TEXT("Speed"));
	const FName DaylightParameter(TEXT("Daylight"));
	const FName FaceMotionParameter(TEXT("FaceMotion"));
	const FName HeadMotionParameter(TEXT("HeadMotion"));
	const FName BodyMotionParameter(TEXT("BodyMotion"));
	const FName PersonForwardParameter(TEXT("PersonForward"));
	const FName PersonRightParameter(TEXT("PersonRight"));
	const FName PivotHeightParameter(TEXT("PivotHeight"));
	const FName EyeAmountParameter(TEXT("EyeAmount"));

	/** 가로세로를 반으로 줄인 그림. 멀리 있는 표면이 반짝거리지 않게 한다. */
	TArray64<uint8> HalveImage(const TArray64<uint8>& Source, int32 SourceWidth, int32 SourceHeight)
	{
		const int32 Width = FMath::Max(SourceWidth / 2, 1);
		const int32 Height = FMath::Max(SourceHeight / 2, 1);
		TArray64<uint8> Result;
		Result.SetNumUninitialized(static_cast<int64>(Width) * Height * 4);
		for (int32 Y = 0; Y < Height; ++Y)
		{
			const int64 Row0 = static_cast<int64>(FMath::Min(Y * 2, SourceHeight - 1)) * SourceWidth;
			const int64 Row1 = static_cast<int64>(FMath::Min(Y * 2 + 1, SourceHeight - 1)) * SourceWidth;
			for (int32 X = 0; X < Width; ++X)
			{
				const int64 Column0 = FMath::Min(X * 2, SourceWidth - 1);
				const int64 Column1 = FMath::Min(X * 2 + 1, SourceWidth - 1);
				for (int64 Channel = 0; Channel < 4; ++Channel)
				{
					const int32 Sum = Source[(Row0 + Column0) * 4 + Channel] + Source[(Row0 + Column1) * 4 + Channel]
						+ Source[(Row1 + Column0) * 4 + Channel] + Source[(Row1 + Column1) * 4 + Channel];
					Result[(static_cast<int64>(Y) * Width + X) * 4 + Channel] = static_cast<uint8>((Sum + 2) / 4);
				}
			}
		}
		return Result;
	}

	void WriteMip(FTexture2DMipMap& Mip, const TArray64<uint8>& Pixels)
	{
		Mip.BulkData.Lock(LOCK_READ_WRITE);
		void* Destination = Mip.BulkData.Realloc(Pixels.Num());
		FMemory::Memcpy(Destination, Pixels.GetData(), Pixels.Num());
		Mip.BulkData.Unlock();
	}

	UTexture2D* LoadTexture(const FString& FileName, bool bColor)
	{
		// 한 번 읽은 질감은 편집기를 닫을 때까지 다시 쓴다.
		static TMap<FString, UTexture2D*> LoadedTextures;
		if (UTexture2D* const* FoundTexture = LoadedTextures.Find(FileName))
		{
			return *FoundTexture;
		}

		const FString FilePath = FPaths::ProjectDir() / TEXT("SceneData") / FileName;
		FImage Image;
		if (!FImageUtils::LoadImage(*FilePath, Image))
		{
			UE_LOG(LogGoryeoProject, Error, TEXT("질감 파일을 읽을 수 없습니다: %s"), *FilePath);
			return nullptr;
		}
		if (Image.Format != ERawImageFormat::BGRA8)
		{
			Image.ChangeFormat(ERawImageFormat::BGRA8, Image.GammaSpace);
		}

		int32 Width = Image.SizeX;
		int32 Height = Image.SizeY;
		UTexture2D* Texture = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8);
		if (!Texture)
		{
			return nullptr;
		}
		Texture->SRGB = bColor;
		Texture->Filter = TF_Trilinear;
		Texture->NeverStream = true;

		TArray64<uint8> Pixels = MoveTemp(Image.RawData);
		FTexturePlatformData* PlatformData = Texture->GetPlatformData();
		WriteMip(PlatformData->Mips[0], Pixels);
		while (Width > 1 || Height > 1)
		{
			Pixels = HalveImage(Pixels, Width, Height);
			Width = FMath::Max(Width / 2, 1);
			Height = FMath::Max(Height / 2, 1);
			FTexture2DMipMap* Mip = new FTexture2DMipMap(Width, Height, 1);
			PlatformData->Mips.Add(Mip);
			WriteMip(*Mip, Pixels);
		}
		Texture->UpdateResource();
		Texture->AddToRoot();
		LoadedTextures.Add(FileName, Texture);
		return Texture;
	}

#if WITH_EDITOR
	template <typename ExpressionType>
	ExpressionType* AddExpression(UMaterial* Material)
	{
		ExpressionType* Expression = NewObject<ExpressionType>(Material);
		Expression->Material = Material;
		Material->GetExpressionCollection().AddExpression(Expression);
		return Expression;
	}

	UMaterialExpressionScalarParameter* AddScalar(UMaterial* Material, FName ParameterName, float DefaultValue)
	{
		UMaterialExpressionScalarParameter* Expression = AddExpression<UMaterialExpressionScalarParameter>(Material);
		Expression->ParameterName = ParameterName;
		Expression->ExpressionGUID = FGuid::NewGuid();
		Expression->DefaultValue = DefaultValue;
		return Expression;
	}

	UMaterialExpressionTextureSampleParameter2D* AddTexture(UMaterial* Material, FName ParameterName, UTexture2D* Texture, EMaterialSamplerType SamplerType)
	{
		UMaterialExpressionTextureSampleParameter2D* Expression = AddExpression<UMaterialExpressionTextureSampleParameter2D>(Material);
		Expression->ParameterName = ParameterName;
		Expression->ExpressionGUID = FGuid::NewGuid();
		Expression->Texture = Texture;
		Expression->SamplerType = SamplerType;
		return Expression;
	}

	void AddCustomInput(UMaterialExpressionCustom* Custom, FName InputName, int32 OutputIndex, UMaterialExpression* Source)
	{
		FCustomInput& NewInput = Custom->Inputs.AddDefaulted_GetRef();
		NewInput.InputName = InputName;
		NewInput.Input.Connect(OutputIndex, Source);
	}

	UMaterialExpressionVectorParameter* AddVector(UMaterial* Material, FName ParameterName, const FLinearColor& DefaultValue)
	{
		UMaterialExpressionVectorParameter* Expression = AddExpression<UMaterialExpressionVectorParameter>(Material);
		Expression->ParameterName = ParameterName;
		Expression->ExpressionGUID = FGuid::NewGuid();
		Expression->DefaultValue = DefaultValue;
		return Expression;
	}

	UMaterialExpressionTextureCoordinate* AddCoordinate(UMaterial* Material, int32 CoordinateIndex)
	{
		UMaterialExpressionTextureCoordinate* Expression = AddExpression<UMaterialExpressionTextureCoordinate>(Material);
		Expression->CoordinateIndex = CoordinateIndex;
		return Expression;
	}

	UMaterialExpressionCustom* AddCustom(UMaterial* Material, ECustomMaterialOutputType OutputType, const FString& Code)
	{
		UMaterialExpressionCustom* Custom = AddExpression<UMaterialExpressionCustom>(Material);
		Custom->OutputType = OutputType;
		Custom->Code = Code;
		Custom->Inputs.Reset();
		return Custom;
	}

	/** 정점에 담긴 움직임으로 얼굴과 몸을 움직이고, 돌아간 고개에 맞게 요철의 방향도 돌린다. */
	void AddPersonMotion(UMaterial* Material, UMaterialExpressionTextureSampleParameter2D* Albedo, UMaterialExpressionCustom* SurfaceNormal)
	{
		constexpr int32 RGBAOutput = 5;
		UMaterialExpressionVectorParameter* FaceMotion = AddVector(Material, FaceMotionParameter, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
		UMaterialExpressionVectorParameter* HeadMotion = AddVector(Material, HeadMotionParameter, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
		UMaterialExpressionVectorParameter* BodyMotion = AddVector(Material, BodyMotionParameter, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
		UMaterialExpressionVectorParameter* Forward = AddVector(Material, PersonForwardParameter, FLinearColor(1.0f, 0.0f, 0.0f));
		UMaterialExpressionVectorParameter* Right = AddVector(Material, PersonRightParameter, FLinearColor(0.0f, 1.0f, 0.0f));
		UMaterialExpressionScalarParameter* PivotHeight = AddScalar(Material, PivotHeightParameter, 140.0f);
		UMaterialExpressionScalarParameter* EyeAmount = AddScalar(Material, EyeAmountParameter, 0.0f);

		// 눈동자는 눈알의 그림을 밀어서 움직인다. 그림의 가로가 위아래, 세로가 좌우다.
		UMaterialExpressionCustom* EyeUV = AddCustom(Material, CMOT_Float2, TEXT("return SheetUV - float2(sin(Turn.w), sin(Turn.z)) * 0.5 * EyeAmount;"));
		AddCustomInput(EyeUV, TEXT("SheetUV"), 0, AddCoordinate(Material, 0));
		AddCustomInput(EyeUV, TEXT("Turn"), RGBAOutput, HeadMotion);
		AddCustomInput(EyeUV, TEXT("EyeAmount"), 0, EyeAmount);
		Albedo->Coordinates.Connect(0, EyeUV);

		UMaterialExpressionTextureCoordinate* Packed[5];
		for (int32 Index = 0; Index < 5; ++Index)
		{
			Packed[Index] = AddCoordinate(Material, Index + 1);
		}

		UMaterialExpressionCustom* Offset = AddCustom(Material, CMOT_Float3, TEXT(
			"float3 Rel = float3(MotionD.y, MotionE.x, MotionE.y);\n"
			"float3 FaceDelta = float3(MotionA.x, MotionA.y, MotionB.x) * Face.x + float3(MotionB.y, MotionC.x, MotionC.y) * Face.y;\n"
			"float3 P = Rel + FaceDelta;\n"
			"float SP = sin(Turn.y); float CP = cos(Turn.y); float SY = sin(Turn.x); float CY = cos(Turn.x);\n"
			"float2 XZ = float2(P.x * CP - P.z * SP, P.x * SP + P.z * CP);\n"
			"float3 Turned = float3(XZ.x * CY - P.y * SY, XZ.x * SY + P.y * CY, XZ.y);\n"
			"float3 Moved = FaceDelta + (Turned - P) * MotionD.x;\n"
			"float Chest = (Rel.z + 24.0) / 13.0;\n"
			"Moved.xy += Rel.xy / max(length(Rel.xy), 4.0) * exp(-Chest * Chest) * Face.z * 0.30 * (1.0 - MotionD.x);\n"
			"Moved.z += smoothstep(-55.0, -12.0, Rel.z) * Face.z * 0.22;\n"
			"float Height = Rel.z + PivotHeight; float Hip = PivotHeight * 0.585;\n"
			"float LegSide = smoothstep(-5.0, 5.0, Rel.y) * 2.0 - 1.0; float Swing = sin(Walk.x) * LegSide * Walk.y;\n"
			"float Down = saturate(1.0 - Height / Hip);\n"
			"Moved.x += Down * Hip * 0.36 * Swing;\n"
			"Moved.z += Down * max(cos(Walk.x) * LegSide, 0.0) * 9.0 * Walk.y + abs(cos(Walk.x)) * 1.6 * Walk.y;\n"
			"float Arm = smoothstep(14.0, 21.0, abs(Rel.y)) * saturate(-(Rel.z + 14.0) / 45.0) * saturate(1.0 - Down * 2.5);\n"
			"Moved.x -= Arm * 11.0 * Swing;\n"
			"float Lean = pow(saturate(Height / 160.0), 1.5) * Face.w;\n"
			"Moved.xy += float2(0.35, 1.0) * Lean;\n"
			"return ForwardAxis * Moved.x + RightAxis * Moved.y + float3(0.0, 0.0, Moved.z);"));
		const TCHAR* PackedNames[] = { TEXT("MotionA"), TEXT("MotionB"), TEXT("MotionC"), TEXT("MotionD"), TEXT("MotionE") };
		for (int32 Index = 0; Index < 5; ++Index)
		{
			AddCustomInput(Offset, PackedNames[Index], 0, Packed[Index]);
		}
		AddCustomInput(Offset, TEXT("Face"), RGBAOutput, FaceMotion);
		AddCustomInput(Offset, TEXT("Turn"), RGBAOutput, HeadMotion);
		AddCustomInput(Offset, TEXT("Walk"), RGBAOutput, BodyMotion);
		AddCustomInput(Offset, TEXT("ForwardAxis"), 0, Forward);
		AddCustomInput(Offset, TEXT("RightAxis"), 0, Right);
		AddCustomInput(Offset, TEXT("PivotHeight"), 0, PivotHeight);

		UMaterialExpressionCustom* TurnedNormal = AddCustom(Material, CMOT_Float3, TEXT(
			"float3 W = mul(FlatNormal, (float3x3)Parameters.TangentToWorld);\n"
			"float3 P = float3(dot(W, ForwardAxis), dot(W, RightAxis), W.z);\n"
			"float Yaw = Turn.x * HeadWeight.x; float Pitch = Turn.y * HeadWeight.x;\n"
			"float2 XZ = float2(P.x * cos(Pitch) - P.z * sin(Pitch), P.x * sin(Pitch) + P.z * cos(Pitch));\n"
			"float3 Q = float3(XZ.x * cos(Yaw) - P.y * sin(Yaw), XZ.x * sin(Yaw) + P.y * cos(Yaw), XZ.y);\n"
			"W = ForwardAxis * Q.x + RightAxis * Q.y + float3(0.0, 0.0, Q.z);\n"
			"return normalize(mul((float3x3)Parameters.TangentToWorld, W));"));
		AddCustomInput(TurnedNormal, TEXT("FlatNormal"), 0, SurfaceNormal);
		AddCustomInput(TurnedNormal, TEXT("Turn"), RGBAOutput, HeadMotion);
		AddCustomInput(TurnedNormal, TEXT("HeadWeight"), 0, Packed[3]);
		AddCustomInput(TurnedNormal, TEXT("ForwardAxis"), 0, Forward);
		AddCustomInput(TurnedNormal, TEXT("RightAxis"), 0, Right);

		UMaterialEditorOnlyData* Inputs = Material->GetEditorOnlyData();
		Inputs->WorldPositionOffset.Connect(0, Offset);
		Inputs->Normal.Connect(0, TurnedNormal);
	}

	UMaterial* BuildMaster(UTexture2D* DefaultAlbedo, UTexture2D* DefaultDetail, bool bSkin, bool bPerson)
	{
		UMaterial* Material = NewObject<UMaterial>(GetTransientPackage(), NAME_None, RF_Transient);
		if (bSkin)
		{
			// 엔진의 기본값이 사람 살갗에 맞춰져 있다.
			USubsurfaceProfile* SkinProfile = NewObject<USubsurfaceProfile>(GetTransientPackage(), NAME_None, RF_Transient);
			SkinProfile->AddToRoot();
			Material->SubsurfaceProfile = SkinProfile;
			Material->SetShadingModel(MSM_SubsurfaceProfile);
		}

		// 색 그림의 투명도에는 높낮이가, 요철 그림의 투명도에는 거칠기가 들어 있다.
		constexpr int32 RGBOutput = 0;
		constexpr int32 AlphaOutput = 4;
		constexpr int32 RGBAOutput = 5;
		UMaterialExpressionTextureSampleParameter2D* Albedo = AddTexture(Material, AlbedoParameter, DefaultAlbedo, SAMPLERTYPE_Color);
		UMaterialExpressionTextureSampleParameter2D* Detail = AddTexture(Material, DetailParameter, DefaultDetail, SAMPLERTYPE_LinearColor);

		UMaterialExpressionVectorParameter* Tint = AddExpression<UMaterialExpressionVectorParameter>(Material);
		Tint->ParameterName = TintParameter;
		Tint->ExpressionGUID = FGuid::NewGuid();
		Tint->DefaultValue = FLinearColor::White;

		UMaterialExpressionScalarParameter* Snow = AddScalar(Material, SnowParameter, 0.0f);
		UMaterialExpressionScalarParameter* RoughnessScale = AddScalar(Material, RoughnessParameter, 1.0f);
		UMaterialExpressionScalarParameter* Emissive = AddScalar(Material, EmissiveParameter, 0.0f);
		UMaterialExpressionScalarParameter* Bump = AddScalar(Material, BumpParameter, 1.0f);
		UMaterialExpressionScalarParameter* Metallic = AddScalar(Material, MetallicParameter, 0.0f);
		UMaterialExpressionScalarParameter* Specular = AddScalar(Material, SpecularParameter, 0.5f);

		// 위를 보는 면에 눈을 얹고, 질감의 높낮이로 가장자리를 흩뜨린다.
		UMaterialExpressionCustom* SnowMask = AddExpression<UMaterialExpressionCustom>(Material);
		SnowMask->OutputType = CMOT_Float1;
		SnowMask->Code = TEXT("float Edge = 1.62 - Amount; return Amount > 0.0 ? smoothstep(Edge, Edge + 0.22, Height * 0.55 + SurfaceUp.z) : 0.0;");
		SnowMask->Inputs.Reset();
		AddCustomInput(SnowMask, TEXT("SurfaceUp"), 0, AddExpression<UMaterialExpressionVertexNormalWS>(Material));
		AddCustomInput(SnowMask, TEXT("Height"), AlphaOutput, Albedo);
		AddCustomInput(SnowMask, TEXT("Amount"), 0, Snow);

		UMaterialExpressionMultiply* TintedColor = AddExpression<UMaterialExpressionMultiply>(Material);
		TintedColor->A.Connect(RGBOutput, Albedo);
		TintedColor->B.Connect(0, Tint);

		UMaterialExpressionConstant3Vector* SnowColor = AddExpression<UMaterialExpressionConstant3Vector>(Material);
		SnowColor->Constant = FLinearColor(0.62f, 0.67f, 0.74f);

		UMaterialExpressionLinearInterpolate* FinalColor = AddExpression<UMaterialExpressionLinearInterpolate>(Material);
		FinalColor->A.Connect(0, TintedColor);
		FinalColor->B.Connect(0, SnowColor);
		FinalColor->Alpha.Connect(0, SnowMask);

		UMaterialExpressionCustom* SurfaceNormal = AddExpression<UMaterialExpressionCustom>(Material);
		SurfaceNormal->OutputType = CMOT_Float3;
		SurfaceNormal->Code = TEXT("float3 N = Packed.xyz * 2.0 - 1.0; N.xy *= Strength * lerp(1.0, 0.45, SnowCover); return normalize(N);");
		SurfaceNormal->Inputs.Reset();
		AddCustomInput(SurfaceNormal, TEXT("Packed"), RGBAOutput, Detail);
		AddCustomInput(SurfaceNormal, TEXT("Strength"), 0, Bump);
		AddCustomInput(SurfaceNormal, TEXT("SnowCover"), 0, SnowMask);

		UMaterialExpressionMultiply* FinalRoughness = AddExpression<UMaterialExpressionMultiply>(Material);
		FinalRoughness->A.Connect(AlphaOutput, Detail);
		FinalRoughness->B.Connect(0, RoughnessScale);

		UMaterialExpressionMultiply* FinalEmissive = AddExpression<UMaterialExpressionMultiply>(Material);
		FinalEmissive->A.Connect(0, TintedColor);
		FinalEmissive->B.Connect(0, Emissive);

		UMaterialEditorOnlyData* Inputs = Material->GetEditorOnlyData();
		Inputs->BaseColor.Connect(0, FinalColor);
		Inputs->Normal.Connect(0, SurfaceNormal);
		Inputs->Roughness.Connect(0, FinalRoughness);
		Inputs->Metallic.Connect(0, Metallic);
		Inputs->Specular.Connect(0, Specular);
		Inputs->EmissiveColor.Connect(0, FinalEmissive);

		if (bPerson)
		{
			AddPersonMotion(Material, Albedo, SurfaceNormal);
		}
		Material->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
		Material->PostEditChange();
		Material->AddToRoot();
		return Material;
	}

	/** 가로 8칸, 세로 8칸에 담긴 64장의 그림을 차례로 보여 주는 재질. 앞뒤 두 장을 섞어 부드럽게 잇는다. */
	UMaterial* BuildSpriteMaster(UTexture2D* DefaultBook, bool bSmoke)
	{
		UMaterial* Material = NewObject<UMaterial>(GetTransientPackage(), NAME_None, RF_Transient);
		Material->BlendMode = bSmoke ? BLEND_Translucent : BLEND_Additive;
		Material->SetShadingModel(MSM_Unlit);
		Material->TwoSided = true;
		Material->bComputeFogPerPixel = true;

		UMaterialExpressionTextureCoordinate* SheetUV = AddExpression<UMaterialExpressionTextureCoordinate>(Material);
		UMaterialExpressionTime* Clock = AddExpression<UMaterialExpressionTime>(Material);
		UMaterialExpressionScalarParameter* Phase = AddScalar(Material, PhaseParameter, 0.0f);
		UMaterialExpressionScalarParameter* Speed = AddScalar(Material, SpeedParameter, 24.0f);

		const FString FrameCode = TEXT("float FrameNumber = frac(Clock * Speed / 64.0 + Phase) * 64.0; ");
		auto AddFrame = [&](FName ParameterName, const TCHAR* FrameStep)
		{
			UMaterialExpressionCustom* CellUV = AddCustom(Material, CMOT_Float2, FrameCode + FString::Printf(
				TEXT("float CellIndex = fmod(floor(FrameNumber) + %s, 64.0); float2 Cell = float2(fmod(CellIndex, 8.0), floor(CellIndex / 8.0)); return (Cell + clamp(SheetUV, 0.003, 0.997)) / 8.0;"), FrameStep));
			AddCustomInput(CellUV, TEXT("SheetUV"), 0, SheetUV);
			AddCustomInput(CellUV, TEXT("Clock"), 0, Clock);
			AddCustomInput(CellUV, TEXT("Speed"), 0, Speed);
			AddCustomInput(CellUV, TEXT("Phase"), 0, Phase);

			UMaterialExpressionTextureSampleParameter2D* Frame = AddTexture(Material, ParameterName, DefaultBook, SAMPLERTYPE_Color);
			Frame->Coordinates.Connect(0, CellUV);
			return Frame;
		};
		UMaterialExpressionTextureSampleParameter2D* Frame = AddFrame(FrameParameter, TEXT("0.0"));
		UMaterialExpressionTextureSampleParameter2D* NextFrame = AddFrame(NextFrameParameter, TEXT("1.0"));

		constexpr int32 RGBAOutput = 5;
		UMaterialExpressionCustom* Blended = AddCustom(Material, CMOT_Float4, FrameCode + TEXT("return lerp(FrameColor, NextColor, frac(FrameNumber));"));
		AddCustomInput(Blended, TEXT("FrameColor"), RGBAOutput, Frame);
		AddCustomInput(Blended, TEXT("NextColor"), RGBAOutput, NextFrame);
		AddCustomInput(Blended, TEXT("Clock"), 0, Clock);
		AddCustomInput(Blended, TEXT("Speed"), 0, Speed);
		AddCustomInput(Blended, TEXT("Phase"), 0, Phase);

		// 연기의 아래쪽은 불빛을 받아 붉고, 위로 갈수록 검다.
		UMaterialExpressionCustom* GlowColor = AddCustom(Material, CMOT_Float3, bSmoke
			? TEXT("float3 FireLit = lerp(float3(0.17, 0.058, 0.021), float3(0.017, 0.012, 0.0115), saturate((1.0 - SheetUV.y) / 0.75)); return SpriteColor.rgb * lerp(FireLit, float3(0.46, 0.49, 0.53), Daylight);")
			: TEXT("return SpriteColor.rgb * 2.0;"));
		AddCustomInput(GlowColor, TEXT("SpriteColor"), 0, Blended);
		AddCustomInput(GlowColor, TEXT("SheetUV"), 0, SheetUV);
		if (bSmoke)
		{
			AddCustomInput(GlowColor, TEXT("Daylight"), 0, AddScalar(Material, DaylightParameter, 0.0f));
		}

		// 눈앞에 닿은 그림이 화면을 덮지 않게 가까울수록 옅어진다.
		UMaterialExpressionCustom* Opacity = AddCustom(Material, CMOT_Float1, bSmoke
			? TEXT("return SpriteColor.a * 0.86 * saturate((ViewDepth - 90.0) / 260.0);")
			: TEXT("return saturate((ViewDepth - 40.0) / 110.0);"));
		AddCustomInput(Opacity, TEXT("SpriteColor"), 0, Blended);
		AddCustomInput(Opacity, TEXT("ViewDepth"), 0, AddExpression<UMaterialExpressionPixelDepth>(Material));

		UMaterialEditorOnlyData* Inputs = Material->GetEditorOnlyData();
		Inputs->EmissiveColor.Connect(0, GlowColor);
		Inputs->Opacity.Connect(0, Opacity);

		// 벽이나 땅과 만나는 곳이 칼로 자른 것처럼 보이지 않게 한다. 이 표현식은 엔진 밖으로 공개되어 있지 않아 이름으로 찾는다.
		if (UClass* DepthFadeClass = FindObject<UClass>(nullptr, TEXT("/Script/Engine.MaterialExpressionDepthFade")))
		{
			UMaterialExpression* NewExpression = NewObject<UMaterialExpression>(Material, DepthFadeClass);
			NewExpression->Material = Material;
			Material->GetExpressionCollection().AddExpression(NewExpression);
			UMaterialExpressionDepthFade* SoftEdge = static_cast<UMaterialExpressionDepthFade*>(NewExpression);
			SoftEdge->InOpacity.Connect(0, Opacity);
			SoftEdge->FadeDistanceDefault = bSmoke ? 120.0f : 30.0f;
			Inputs->Opacity.Connect(0, SoftEdge);
		}

		Material->PostEditChange();
		Material->AddToRoot();
		return Material;
	}
#endif

	UMaterialInstanceDynamic* CreateSprite(UObject* Outer, const FPlaceSprite& Sprite)
	{
#if WITH_EDITOR
		if (UTexture2D* Book = LoadTexture(Sprite.bSmoke ? TEXT("Textures/smoke_book.png") : TEXT("Textures/fire_book.png"), true))
		{
			static UMaterial* FireMaster = nullptr;
			static UMaterial* SmokeMaster = nullptr;
			UMaterial*& MasterMaterial = Sprite.bSmoke ? SmokeMaster : FireMaster;
			if (!MasterMaterial)
			{
				MasterMaterial = BuildSpriteMaster(Book, Sprite.bSmoke);
			}

			// 큰 불과 큰 연기일수록 느리게 움직인다.
			const float NaturalSpeed = Sprite.bSmoke ? 16.0f * FMath::Sqrt(420.0f / FMath::Max(Sprite.Height, 1.0f)) : 24.0f * FMath::Sqrt(220.0f / FMath::Max(Sprite.Height, 1.0f));

			UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(MasterMaterial, Outer);
			Instance->SetTextureParameterValue(FrameParameter, Book);
			Instance->SetTextureParameterValue(NextFrameParameter, Book);
			Instance->SetScalarParameterValue(PhaseParameter, Sprite.Phase);
			Instance->SetScalarParameterValue(DaylightParameter, Sprite.bDaylight ? 1.0f : 0.0f);
			Instance->SetScalarParameterValue(SpeedParameter, FMath::Clamp(NaturalSpeed, 7.0f, 30.0f));
			return Instance;
		}
#endif
		return nullptr;
	}

	UTexture2D* LoadPicture(const FString& RelativePath)
	{
		if (!FPaths::FileExists(FPaths::ProjectDir() / TEXT("SceneData") / RelativePath))
		{
			return nullptr;
		}
		return LoadTexture(RelativePath, true);
	}

	UMaterialInstanceDynamic* CreateFromSurface(UObject* Outer, const FPlaceSurface& Surface, bool bPerson)
	{
		UTexture2D* Albedo = LoadTexture(TEXT("Textures/") + Surface.TextureName + TEXT("_A.png"), true);
		UTexture2D* Detail = LoadTexture(TEXT("Textures/") + Surface.TextureName + TEXT("_N.png"), false);

#if WITH_EDITOR
		if (Albedo && Detail)
		{
			static UMaterial* Masters[2][2] = {};
			UMaterial*& MasterMaterial = Masters[Surface.bSkin ? 1 : 0][bPerson ? 1 : 0];
			if (!MasterMaterial)
			{
				MasterMaterial = BuildMaster(Albedo, Detail, Surface.bSkin, bPerson);
			}

			UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(MasterMaterial, Outer);
			Instance->SetTextureParameterValue(AlbedoParameter, Albedo);
			Instance->SetTextureParameterValue(DetailParameter, Detail);
			Instance->SetVectorParameterValue(TintParameter, Surface.Tint);
			Instance->SetScalarParameterValue(SnowParameter, Surface.Snow);
			Instance->SetScalarParameterValue(RoughnessParameter, Surface.RoughnessScale);
			Instance->SetScalarParameterValue(EmissiveParameter, Surface.Emissive);
			Instance->SetScalarParameterValue(BumpParameter, Surface.Bump);
			Instance->SetScalarParameterValue(MetallicParameter, Surface.Metallic);
			// 마른 먹과 숯은 빛을 거의 되비치지 않아 불빛 아래에서도 검게 남는다.
			const bool bDrawnMark = Surface.Name == TEXT("ink") || Surface.Name == TEXT("charcoal");
			Instance->SetScalarParameterValue(SpecularParameter, bDrawnMark ? 0.06f : 0.5f);
			return Instance;
		}
#endif

		// 재질을 만들 수 없을 때는 단색으로라도 보이게 한다.
		UMaterialInterface* PlainMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		UMaterialInstanceDynamic* PlainInstance = UMaterialInstanceDynamic::Create(PlainMaterial, Outer);
		if (PlainInstance)
		{
			PlainInstance->SetVectorParameterValue(TEXT("Color"), Surface.Tint * 0.3f);
		}
		return PlainInstance;
	}

	UMaterialInstanceDynamic* Create(UObject* Outer, const FPlaceSurface& Surface)
	{
		return CreateFromSurface(Outer, Surface, false);
	}

	UMaterialInstanceDynamic* CreateForPerson(UObject* Outer, const FPlaceSurface& Surface, const FTransform& PersonTransform, float PivotHeight)
	{
		UMaterialInstanceDynamic* Instance = CreateFromSurface(Outer, Surface, true);
		if (Instance)
		{
			SetPersonFacing(*Instance, PersonTransform);
			Instance->SetScalarParameterValue(PivotHeightParameter, PivotHeight);
			Instance->SetScalarParameterValue(EyeAmountParameter, Surface.TextureName == TEXT("eye") ? 1.0f : 0.0f);
		}
		return Instance;
	}

	void SetPersonMotion(UMaterialInstanceDynamic& Material, const FPersonMotion& Motion)
	{
		Material.SetVectorParameterValue(FaceMotionParameter, FLinearColor(Motion.Blink, Motion.Mouth, Motion.Breath, Motion.Sway));
		Material.SetVectorParameterValue(HeadMotionParameter, FLinearColor(Motion.HeadYaw, Motion.HeadPitch, Motion.EyeYaw, Motion.EyePitch));
		Material.SetVectorParameterValue(BodyMotionParameter, FLinearColor(Motion.WalkPhase, Motion.WalkAmount, 0.0f, 0.0f));
	}

	void SetPersonFacing(UMaterialInstanceDynamic& Material, const FTransform& PersonTransform)
	{
		Material.SetVectorParameterValue(PersonForwardParameter, FLinearColor(PersonTransform.GetUnitAxis(EAxis::X)));
		Material.SetVectorParameterValue(PersonRightParameter, FLinearColor(PersonTransform.GetUnitAxis(EAxis::Y)));
	}
}
