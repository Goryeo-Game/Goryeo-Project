#include "World/StoryPlaceData.h"
#include "GoryeoProject.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"

namespace StoryPlaceFile
{
	constexpr int32 PackedMagic = 0x5A435347;
	constexpr int32 Magic = 0x4E435347;
	constexpr int32 Version = 2;
	constexpr int32 MaxUnpackedBytes = 512 * 1024 * 1024;
	constexpr int32 FloatsPerTransform = 10;

	/** 파일은 zlib으로 눌러 담겨 있다. 앞의 8바이트는 표시와 원래 크기다. */
	bool Unpack(const TArray<uint8>& PackedBytes, TArray<uint8>& OutBytes)
	{
		constexpr int32 HeaderBytes = 8;
		if (PackedBytes.Num() <= HeaderBytes)
		{
			return false;
		}

		FMemoryReader Reader(PackedBytes);
		int32 FileMagic = 0;
		int32 UnpackedBytes = 0;
		Reader << FileMagic << UnpackedBytes;
		if (FileMagic != PackedMagic || UnpackedBytes <= 0 || UnpackedBytes > MaxUnpackedBytes)
		{
			return false;
		}

		OutBytes.SetNumUninitialized(UnpackedBytes);
		return FCompression::UncompressMemory(NAME_Zlib, OutBytes.GetData(), UnpackedBytes, PackedBytes.GetData() + HeaderBytes, PackedBytes.Num() - HeaderBytes);
	}

	bool ReadCount(FArchive& Reader, int32& OutCount)
	{
		OutCount = 0;
		Reader << OutCount;
		if (Reader.IsError() || OutCount < 0 || OutCount > Reader.TotalSize())
		{
			Reader.SetError();
			OutCount = 0;
			return false;
		}
		return true;
	}

	/** 위치 3, 회전 4, 크기 3 순서로 적힌 배열 */
	void ReadTransforms(FArchive& Reader, TArray<FTransform>& OutTransforms)
	{
		TArray<float> Values;
		Reader << Values;
		if (Reader.IsError())
		{
			return;
		}

		const int32 TransformCount = Values.Num() / FloatsPerTransform;
		OutTransforms.Reserve(TransformCount);
		for (int32 Index = 0; Index < TransformCount; ++Index)
		{
			const float* Item = Values.GetData() + Index * FloatsPerTransform;
			FQuat Rotation(Item[3], Item[4], Item[5], Item[6]);
			Rotation.Normalize();
			OutTransforms.Emplace(Rotation, FVector(Item[0], Item[1], Item[2]), FVector(Item[7], Item[8], Item[9]));
		}
	}

	void ReadVector(FArchive& Reader, FVector& OutVector)
	{
		FVector3f Value = FVector3f::ZeroVector;
		Reader << Value;
		OutVector = FVector(Value);
	}

	void ReadColor(FArchive& Reader, FLinearColor& OutColor)
	{
		Reader << OutColor.R << OutColor.G << OutColor.B;
		OutColor.A = 1.0f;
	}
}

bool FStoryPlaceData::LoadFromFile(const FString& FilePath)
{
	using namespace StoryPlaceFile;

	TArray<uint8> PackedBytes;
	if (!FFileHelper::LoadFileToArray(PackedBytes, *FilePath))
	{
		UE_LOG(LogGoryeoProject, Error, TEXT("장면 파일을 찾을 수 없습니다: %s"), *FilePath);
		return false;
	}

	TArray<uint8> Bytes;
	if (!Unpack(PackedBytes, Bytes))
	{
		UE_LOG(LogGoryeoProject, Error, TEXT("장면 파일을 풀 수 없습니다: %s"), *FilePath);
		return false;
	}

	FMemoryReader Reader(Bytes);
	int32 FileMagic = 0;
	int32 FileVersion = 0;
	Reader << FileMagic << FileVersion;
	if (FileMagic != Magic || FileVersion != Version)
	{
		UE_LOG(LogGoryeoProject, Error, TEXT("장면 파일의 형식이 다릅니다: %s"), *FilePath);
		return false;
	}

	int32 Count = 0;
	ReadCount(Reader, Count);
	for (int32 Index = 0; Index < Count && !Reader.IsError(); ++Index)
	{
		FPlaceSurface& Surface = Surfaces.AddDefaulted_GetRef();
		Reader << Surface.Name << Surface.TextureName;
		ReadColor(Reader, Surface.Tint);
		Reader << Surface.RoughnessScale << Surface.Snow << Surface.Emissive << Surface.Bump << Surface.Metallic;
		int32 SkinFlag = 0;
		Reader << SkinFlag;
		Surface.bSkin = SkinFlag != 0;
	}

	ReadCount(Reader, Count);
	for (int32 Index = 0; Index < Count && !Reader.IsError(); ++Index)
	{
		FPlaceMesh& Mesh = Meshes.AddDefaulted_GetRef();
		int32 FlickerFlag = 0;
		int32 ShadowFlag = 0;
		Reader << Mesh.Name << Mesh.SurfaceIndex << FlickerFlag << ShadowFlag;
		Reader << Mesh.Positions << Mesh.Normals << Mesh.Tangents << Mesh.UVs << Mesh.Indices;
		ReadTransforms(Reader, Mesh.Instances);
		Mesh.bFlicker = FlickerFlag != 0;
		Mesh.bCastShadow = ShadowFlag != 0;
	}

	ReadTransforms(Reader, SolidBoxes);

	ReadCount(Reader, Count);
	for (int32 Index = 0; Index < Count && !Reader.IsError(); ++Index)
	{
		FPlaceLight& Light = Lights.AddDefaulted_GetRef();
		int32 ShadowFlag = 0;
		ReadVector(Reader, Light.Location);
		ReadColor(Reader, Light.Color);
		Reader << Light.Candela << Light.Radius << Light.Flicker << Light.SourceRadius << ShadowFlag;
		Light.bCastShadow = ShadowFlag != 0;
	}

	ReadCount(Reader, Count);
	for (int32 Index = 0; Index < Count && !Reader.IsError(); ++Index)
	{
		FPlaceMark& Mark = Marks.AddDefaulted_GetRef();
		Reader << Mark.Name;
		ReadVector(Reader, Mark.Location);
		Reader << Mark.Yaw;
	}

	if (Reader.IsError())
	{
		UE_LOG(LogGoryeoProject, Error, TEXT("장면 파일이 손상되었습니다: %s"), *FilePath);
		return false;
	}
	return true;
}
