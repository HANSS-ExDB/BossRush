#include "Boss/HBBossDataAsset.h"

const FHBBossPartConfig* UHBBossDataAsset::FindPart(FName PartId) const
{
	return Parts.FindByPredicate([PartId](const FHBBossPartConfig& Part) { return Part.PartId == PartId; });
}
