// FRC REBUILT 2026 Simulator

#include "Field/FieldSubsystem.h"
#include "Core/FieldCoordinates.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Components/PrimitiveComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogFRSimField, Log, All);

namespace
{
	template <typename TEnum>
	bool ParseEnumTag(const FString& Tag, const TCHAR* Prefix, TEnum& Out)
	{
		if (!Tag.StartsWith(Prefix))
		{
			return false;
		}
		const FString Value = Tag.RightChop(FCString::Strlen(Prefix));
		const int64 Raw = StaticEnum<TEnum>()->GetValueByNameString(Value);
		if (Raw == INDEX_NONE)
		{
			return false;
		}
		Out = static_cast<TEnum>(Raw);
		return true;
	}

	/**
	 * World bounds (cm) of an element: the actor plus every actor attached under it.
	 * The CAD parts are separate StaticMeshActors attached to the element root, so
	 * AActor::GetActorBounds alone would only see the (empty) root. Hidden-in-game
	 * actors (e.g. the oversized FloorCollision box) are left out.
	 */
	FBox ElementWorldBounds(const AActor* Root)
	{
		TArray<AActor*> Actors;
		Root->GetAttachedActors(Actors, /*bResetArray*/ true, /*bRecursivelyIncludeAttachedActors*/ true);
		Actors.Add(const_cast<AActor*>(Root));

		FBox Box(ForceInit);
		for (const AActor* A : Actors)
		{
			if (!A || A->IsHidden())
			{
				continue;
			}
			A->ForEachComponent<UPrimitiveComponent>(false, [&Box](const UPrimitiveComponent* C)
			{
				if (C->IsRegistered() && C->IsVisible())
				{
					Box += C->Bounds.GetBox();
				}
			});
		}
		if (!Box.IsValid)
		{
			Box = FBox(Root->GetActorLocation(), Root->GetActorLocation());
		}
		return Box;
	}
}

bool UFieldSubsystem::ParseTags(const TArray<FName>& Tags, FFieldElementInfo& OutInfo)
{
	bool bIsElement = false;
	for (const FName& TagName : Tags)
	{
		const FString Tag = TagName.ToString();
		if (ParseEnumTag(Tag, TEXT("FieldElement."), OutInfo.Type))
		{
			bIsElement = true;
		}
		else if (ParseEnumTag(Tag, TEXT("Alliance."), OutInfo.Alliance))
		{
		}
		else if (ParseEnumTag(Tag, TEXT("Side."), OutInfo.Side))
		{
		}
		else if (Tag.StartsWith(TEXT("AprilTagID.")))
		{
			OutInfo.AprilTagId = FCString::Atoi(*Tag.RightChop(11));
		}
	}
	return bIsElement && OutInfo.Type != EFieldElementType::Unknown;
}

void UFieldSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	const int32 Count = RebuildRegistry();
	UE_LOG(LogFRSimField, Log, TEXT("Field registry: %d elements"), Count);
}

int32 UFieldSubsystem::RebuildRegistry()
{
	Elements.Reset();
	UWorld* World = GetWorld();
	if (!World)
	{
		return 0;
	}

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		FFieldElementInfo Info;
		if (!ParseTags(Actor->Tags, Info))
		{
			continue;
		}
		Info.Actor = Actor;

		const FBox Bounds = ElementWorldBounds(Actor);
		// The Y flip swaps min and max, so take the component-wise min and max after converting.
		const FVector A = FFieldCoordinates::FromUnreal(Bounds.Min);
		const FVector B = FFieldCoordinates::FromUnreal(Bounds.Max);
		Info.MinMeters = A.ComponentMin(B);
		Info.MaxMeters = A.ComponentMax(B);

		Elements.Add(Info);
	}
	return Elements.Num();
}

TArray<FFieldElementInfo> UFieldSubsystem::FindElements(EFieldElementType Type, EFieldAlliance Alliance) const
{
	return Elements.FilterByPredicate([&](const FFieldElementInfo& E)
	{
		return E.Type == Type && (Alliance == EFieldAlliance::None || E.Alliance == Alliance);
	});
}

bool UFieldSubsystem::FindElement(EFieldElementType Type, EFieldAlliance Alliance, EFieldSide Side, FFieldElementInfo& OutElement) const
{
	for (const FFieldElementInfo& E : Elements)
	{
		if (E.Type == Type
			&& (Alliance == EFieldAlliance::None || E.Alliance == Alliance)
			&& (Side == EFieldSide::None || E.Side == Side))
		{
			OutElement = E;
			return true;
		}
	}
	return false;
}

bool UFieldSubsystem::FindAprilTag(int32 Id, FFieldElementInfo& OutElement) const
{
	for (const FFieldElementInfo& E : Elements)
	{
		if (E.Type == EFieldElementType::AprilTag && E.AprilTagId == Id)
		{
			OutElement = E;
			return true;
		}
	}
	return false;
}

bool UFieldSubsystem::FindElementForActor(const AActor* Actor, FFieldElementInfo& OutElement) const
{
	// Walk up the attachment chain: a CAD part -> its subassembly -> the element root.
	// The nearest tagged ancestor wins, so a part of an AprilTag on a HUB resolves to the tag.
	for (const AActor* A = Actor; A; A = A->GetAttachParentActor())
	{
		for (const FFieldElementInfo& E : Elements)
		{
			if (E.Actor == A)
			{
				OutElement = E;
				return true;
			}
		}
	}
	return false;
}

int32 UFieldSubsystem::LogRegistry() const
{
	TArray<FFieldElementInfo> Sorted = Elements;
	Sorted.Sort([](const FFieldElementInfo& A, const FFieldElementInfo& B)
	{
		if (A.Type != B.Type) return A.Type < B.Type;
		if (A.Alliance != B.Alliance) return A.Alliance < B.Alliance;
		if (A.Side != B.Side) return A.Side < B.Side;
		return A.AprilTagId < B.AprilTagId;
	});

	UE_LOG(LogFRSimField, Display, TEXT("---- Field registry: %d elements (field meters: x toward red, y left of blue DS) ----"), Sorted.Num());
	for (const FFieldElementInfo& E : Sorted)
	{
		const FVector C = E.CenterMeters();
		const FVector S = E.SizeMeters();
		UE_LOG(LogFRSimField, Display, TEXT("%-14s %-5s %-9s tag=%2d  center=(%6.3f, %6.3f, %6.3f)  size=(%5.3f, %5.3f, %5.3f)  %s"),
			*StaticEnum<EFieldElementType>()->GetNameStringByValue(static_cast<int64>(E.Type)),
			*StaticEnum<EFieldAlliance>()->GetNameStringByValue(static_cast<int64>(E.Alliance)),
			*StaticEnum<EFieldSide>()->GetNameStringByValue(static_cast<int64>(E.Side)),
			E.AprilTagId, C.X, C.Y, C.Z, S.X, S.Y, S.Z,
			E.Actor ? *E.Actor->GetActorNameOrLabel() : TEXT("<null>"));
	}
	return Sorted.Num();
}

static FAutoConsoleCommandWithWorld GFieldListCommand(
	TEXT("Field.List"),
	TEXT("Rebuild and print the field element registry (field meters)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (UFieldSubsystem* Field = World ? World->GetSubsystem<UFieldSubsystem>() : nullptr)
		{
			Field->RebuildRegistry();
			Field->LogRegistry();
		}
	}));
