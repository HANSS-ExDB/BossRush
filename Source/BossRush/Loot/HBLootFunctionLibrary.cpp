#include "Loot/HBLootFunctionLibrary.h"
#include "Loot/HBDropRow.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"


TArray<FHBItemStack> UHBLootFunctionLibrary::RollLoot(
	AActor* AuthorityActor,
	UDataTable* DropTable,
	int32 RollCount)
{
	// 최종적으로 획득한 아이템을 저장하는 배열
	TArray<FHBItemStack> Results;

	// ==========================================
	// 1. 서버 권한 확인
	// ==========================================

	// 보상 추첨은 서버에서만 실행한다.
	// 싱글 플레이 테스트 환경에서도 실행할 수 있다.
	if (!IsValid(AuthorityActor) ||
		!AuthorityActor->GetWorld() ||
		AuthorityActor->GetWorld()->GetNetMode() == NM_Client ||
		!AuthorityActor->HasAuthority())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("RollLoot : No Server Authority"));

		return Results;
	}


	// ==========================================
	// 2. 드롭 테이블 유효성 검사
	// ==========================================

	// 드롭 테이블이 없거나 잘못된 구조체를 사용하면 종료한다.
	if (!IsValid(DropTable) ||
		DropTable->GetRowStruct() != FHBDropRow::StaticStruct())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("RollLoot : Invalid DropTable"));

		return Results;
	}

	// 추첨 횟수가 0 이하라면 종료한다.
	if (RollCount <= 0)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("RollLoot : Invalid RollCount"));

		return Results;
	}


	// ==========================================
	// 3. 드롭 테이블 데이터 가져오기
	// ==========================================

	// 드롭 테이블의 모든 행을 가져온다.
	TArray<FHBDropRow*> Rows;

	DropTable->GetAllRows<FHBDropRow>(
		TEXT("UHBLootFunctionLibrary::RollLoot"),
		Rows);

	// 정상적으로 추첨할 수 있는 행만 저장한다.
	TArray<const FHBDropRow*> ValidRows;

	// 전체 아이템의 가중치 합계
	int32 TotalWeight = 0;


	// ==========================================
	// 4. 유효한 아이템 및 전체 가중치 계산
	// ==========================================

	for (const FHBDropRow* Row : Rows)
	{
		// 잘못된 데이터는 추첨 대상에서 제외한다.
		if (Row == nullptr ||
			Row->ItemId.IsNone() ||
			Row->Weight <= 0 ||
			Row->MinCount < 1 ||
			Row->MaxCount < Row->MinCount)
		{
			continue;
		}

		// 가중치 합계가 int32 범위를 넘어가는 것을 방지한다.
		if (Row->Weight > MAX_int32 - TotalWeight)
		{
			UE_LOG(LogTemp, Warning,
				TEXT("RollLoot : Weight Overflow"));

			return Results;
		}

		// 유효한 행을 추첨 목록에 추가한다.
		ValidRows.Add(Row);

		// 전체 가중치에 현재 아이템의 가중치를 더한다.
		TotalWeight += Row->Weight;
	}

	// 추첨 가능한 아이템이 없다면 종료한다.
	if (TotalWeight <= 0)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("RollLoot : No Valid Drop Items"));

		return Results;
	}


	// ==========================================
	// 5. 가중치 기반 랜덤 아이템 추첨
	// ==========================================

	// 지정된 횟수만큼 아이템을 추첨한다.
	for (int32 RollIndex = 0; RollIndex < RollCount; ++RollIndex)
	{
		// 1부터 전체 가중치 사이의 난수를 생성한다.
		int32 RandomValue = FMath::RandRange(1, TotalWeight);

		// 각 아이템의 가중치를 순서대로 차감한다.
		for (const FHBDropRow* Row : ValidRows)
		{
			RandomValue -= Row->Weight;

			// 난수가 0 이하가 되면 해당 아이템에 당첨된다.
			if (RandomValue <= 0)
			{
				// 결과 배열에 새로운 아이템을 추가한다.
				FHBItemStack& NewItem = Results.AddDefaulted_GetRef();

				// 당첨된 아이템 ID를 저장한다.
				NewItem.ItemId = Row->ItemId;

				// 최소 수량과 최대 수량 사이에서
				// 실제 지급할 수량을 랜덤으로 결정한다.
				NewItem.Count = FMath::RandRange(
					Row->MinCount,
					Row->MaxCount);

				// 개별 드롭 결과는 상세 디버깅이 필요할 때만 출력한다.
				UE_LOG(LogTemp, Verbose,
					TEXT("Loot [%d/%d] Item : %s / Count : %d"),
					RollIndex + 1,
					RollCount,
					*NewItem.ItemId.ToString(),
					NewItem.Count);

				// 한 번의 추첨이 끝났으므로 반복문을 종료한다.
				break;
			}
		}
	}


	// ==========================================
	// 6. 드롭 결과 통계 출력 (개발 테스트용)
	// ==========================================

#if !UE_BUILD_SHIPPING

// 100회 이상 추첨하는 경우에만 통계를 출력한다.
	if (RollCount >= 100)
	{
		// 아이템별 당첨 횟수를 저장한다.
		TMap<FName, int32> DropCounts;

		for (const FHBItemStack& Item : Results)
		{
			DropCounts.FindOrAdd(Item.ItemId)++;
		}

		// 전체 추첨 횟수를 출력한다.
		UE_LOG(LogTemp, Log,
			TEXT("===== Drop Statistics (%d Rolls) ====="),
			Results.Num());

		// 아이템별 당첨 횟수와 당첨 비율을 출력한다.
		for (const TPair<FName, int32>& Pair : DropCounts)
		{
			const float Percentage =
				static_cast<float>(Pair.Value)
				/ Results.Num() * 100.0f;

			UE_LOG(LogTemp, Log,
				TEXT("DropStats : %s / Count : %d / Rate : %.2f%%"),
				*Pair.Key.ToString(),
				Pair.Value,
				Percentage);
		}
	}

#endif

	// ==========================================
	// 7. 최종 추첨 결과 반환
	// ==========================================

	return Results;
}
