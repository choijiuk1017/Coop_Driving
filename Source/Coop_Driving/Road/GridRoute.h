#pragma once

#include "CoreMinimal.h"

namespace GridRoute
{
    constexpr int32 CellSize = 16000;
    enum class EShape { Start, Straight, Left, Right, Finish };

    struct FTile
    {
        FIntPoint Cell;
        EShape Shape;
        int32 Yaw;
    };

    // Start at the origin facing +X. Local entry is always -X, positive yaw turns right.
    inline bool Generate(FIntPoint Size, int32 Length, FRandomStream& Random, TArray<FTile>& Out)
    {
        Out.Reset();
        if (Size.X < 2 || Size.Y < 1 || Size.X > 32 || Size.Y > 32 ||
            Length < 2 || Length > Size.X * Size.Y || Length > 128) return false;

        TArray<FIntPoint> Path = { FIntPoint::ZeroValue, FIntPoint(1,0) };
        int32 Budget = 50000;
        auto Search = [&](auto&& Self) -> bool
        {
            if (Path.Num() == Length) return true;
            if (--Budget < 0) return false;
            FIntPoint Steps[] = { {1,0}, {0,1}, {-1,0}, {0,-1} };
            for (int32 I = 3; I >= 0; --I)
            {
                Swap(Steps[I], Steps[Random.RandRange(0, I)]);
                const FIntPoint Next = Path.Last() + Steps[I];
                if (Next.X < 0 || Next.Y < 0 || Next.X >= Size.X || Next.Y >= Size.Y || Path.Contains(Next)) continue;
                Path.Add(Next);
                if (Self(Self)) return true;
                Path.Pop(EAllowShrinking::No);
            }
            return false;
        };
        if (!Search(Search)) return false;

        Out.Add(FTile{Path[0], EShape::Start, 0});
        for (int32 I = 1; I < Length; ++I)
        {
            const FIntPoint In = Path[I] - Path[I-1];
            const int32 Yaw = In.X ? (In.X > 0 ? 0 : 180) : In.Y * 90;
            EShape Shape = EShape::Finish;
            if (I+1 < Length)
            {
                const FIntPoint Exit = Path[I+1] - Path[I];
                const int32 Cross = In.X * Exit.Y - In.Y * Exit.X;
                Shape = Cross == 0 ? EShape::Straight : Cross > 0 ? EShape::Right : EShape::Left;
            }
            Out.Add(FTile{Path[I], Shape, Yaw});
        }
        return true;
    }
}
