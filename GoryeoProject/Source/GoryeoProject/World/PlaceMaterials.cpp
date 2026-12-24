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
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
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
	const FName MetallicParameter(TEXT("Metallic"));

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

	UMaterial* BuildMaster(UTexture2D* DefaultAlbedo, UTexture2D* DefaultDetail, bool bSkin)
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
		Inputs->EmissiveColor.Connect(0, FinalEmissive);

		Material->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
		Material->PostEditChange();
		Material->AddToRoot();
		return Material;
	}
#endif

	UTexture2D* LoadPicture(const FString& RelativePath)
	{
		if (!FPaths::FileExists(FPaths::ProjectDir() / TEXT("SceneData") / RelativePath))
		{
			return nullptr;
		}
		return LoadTexture(RelativePath, true);
	}

	UMaterialInstanceDynamic* Create(UObject* Outer, const FPlaceSurface& Surface)
	{
		UTexture2D* Albedo = LoadTexture(TEXT("Textures/") + Surface.TextureName + TEXT("_A.png"), true);
		UTexture2D* Detail = LoadTexture(TEXT("Textures/") + Surface.TextureName + TEXT("_N.png"), false);

#if WITH_EDITOR
		if (Albedo && Detail)
		{
			static UMaterial* PlainMaster = nullptr;
			static UMaterial* SkinMaster = nullptr;
			UMaterial*& MasterMaterial = Surface.bSkin ? SkinMaster : PlainMaster;
			if (!MasterMaterial)
			{
				MasterMaterial = BuildMaster(Albedo, Detail, Surface.bSkin);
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
}
