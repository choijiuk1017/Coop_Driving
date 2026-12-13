#include "Vehicle/DrivingHUD.h"
#include "Vehicle/DrivingPlayerController.h"
#include "Vehicle/CoopVehicle.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace CoopDashboard
{
using Color = FLinearColor;
using Point = FVector2f;
const Color Ink = Color::FromSRGBColor(FColor(29, 44, 73));
const Color Deep = Color::FromSRGBColor(FColor(15, 26, 50));
const Color Cream = Color::FromSRGBColor(FColor(255, 249, 229));
const Color Yellow = Color::FromSRGBColor(FColor(255, 201, 55));
const Color Mint = Color::FromSRGBColor(FColor(87, 228, 178));
const Color Coral = Color::FromSRGBColor(FColor(255, 122, 104));
const Color Sky = Color::FromSRGBColor(FColor(123, 211, 255));
const Color Muted = Color::FromSRGBColor(FColor(173, 194, 218));

struct FPainter
{
    const FGeometry& Area;
    FSlateWindowElementList& List;
    int32 Layer;
    float Scale;
    const FSlateFontMeasure& Fonts;

    void Box(float X, float Y, float W, float H, float Radius, Color Fill)
    {
        const FSlateRoundedBoxBrush Brush(Color::White, Radius);
        FSlateDrawElement::MakeBox(List, Layer++, Area.ToPaintGeometry(Point(W,H),
            FSlateLayoutTransform(Scale, Point(X,Y)*Scale)), &Brush, ESlateDrawEffect::None, Fill);
    }

    void Card(float X, float Y, float W, float H)
    {
        Box(X, Y+5, W, H, 23, Color(0.012f,0.018f,0.04f,0.43f));
        Box(X, Y, W, H, 23, Cream);
        Box(X+3, Y+3, W-6, H-6, 20, Ink);
    }

    void Label(const FString& Text, float X, float Y, int32 Size, Color Tint)
    {
        const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", Size);
        const Point Extent(Fonts.Measure(Text, Font));
        const Point Origin = (Point(X,Y)-Extent*0.5f)*Scale;
        FSlateDrawElement::MakeText(List, Layer++, Area.ToPaintGeometry(Extent, FSlateLayoutTransform(Scale,Origin)),
            Text, Font, ESlateDrawEffect::None, Tint);
    }

    void Stroke(TArray<Point> Points, Color Tint, float Width)
    {
        for (Point& P : Points) P *= Scale;
        FSlateDrawElement::MakeLines(List, Layer++, Area.ToPaintGeometry(), MoveTemp(Points),
            ESlateDrawEffect::None, Tint, true, Width*Scale);
    }

    void Triangle(Point A, Point B, Point C, Color Tint)
    {
        const auto& Transform = Area.GetAccumulatedRenderTransform();
        const auto& White = *FCoreStyle::Get().GetBrush("WhiteBrush");
        const auto Resource = FSlateApplication::Get().GetRenderer()->GetResourceHandle(White);
        TArray<FSlateVertex> Vertices;
        Vertices.Reserve(3);
        for (const Point P : {A,B,C})
            Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
                Transform, P*Scale, Point(0.5f,0.5f), Tint.ToFColor(true)));
        FSlateDrawElement::MakeCustomVerts(List,Layer++,Resource,Vertices,{0,1,2},nullptr,0,0);
    }

    void Penguin(float X, float Y)
    {
        Box(X-35,Y-31,70,70,35,Deep);
        Box(X-35,Y-35,70,70,35,Cream);
        Box(X-32,Y-32,64,64,32,Color::FromSRGBColor(FColor(52,43,57)));
        Box(X-17,Y+14,34,16,8,Cream);
        for (int32 Side : {-1,1})
        {
            const float Eye = X+Side*15, H = Y-10-Side*2;
            Box(Eye-7,H-7,14,14,7,Color::White);
            Box(Eye-4+Side*1.5f,H-4+Side,8,8,4,Color::Black);
        }
        const Color Orange = Color::FromSRGBColor(FColor(255,143,13));
        Box(X-11,Y-4,22,22,11,Orange);
        Box(X-8,Y+3,16,12,6,Color::FromSRGBColor(FColor(87,26,34)));
        Box(X-5,Y+10,10,5,2.5f,Coral);
        Box(X-9,Y-5,18,8,4,Yellow);
        Triangle({X-11,Y+3},{X+11,Y+3},{X-2,Y+7},Yellow);
    }

    void RoleBadge(EDrivingRole Role)
    {
        FString Name, Info;
        switch (Role)
        {
        case EDrivingRole::Solo: Name=TEXT("혼자 운전"); Info=TEXT("A / D  조향     W  가속     SPACE  연타 제동"); break;
        case EDrivingRole::Steering: Name=TEXT("핸들 담당"); Info=TEXT("A  왼쪽     D  오른쪽"); break;
        case EDrivingRole::Pedals: Name=TEXT("페달 담당"); Info=TEXT("W  가속     SPACE  연타 제동"); break;
        case EDrivingRole::Gear: Name=TEXT("기어 담당"); Info=TEXT("방향키로 변속 패턴 입력"); break;
        case EDrivingRole::Briefing: Name=TEXT("안내 담당"); Info=TEXT("팀원에게 길을 안내하세요"); break;
        default: Name=TEXT("탑승 대기"); Info=TEXT("팀원을 기다리고 있어요"); break;
        }
        Card(43,30,163,48);
        Label(Name,140,53,16,Yellow);
        Penguin(60,54);
        const float W = Fonts.Measure(Info,FCoreStyle::GetDefaultFontStyle("Bold",12)).X + 32;
        Box(26,98,W,32,15,Ink);
        Label(Info,26+W/2,113,12,Cream);
    }

    void Instruments(const ACoopVehicle& Truck, float Y)
    {
        const int32 Gear = Truck.GetSelectedGear();
        const int32 Speed = FMath::RoundToInt(Truck.GetVelocity().Size2D()*0.036);
        const float Pressure = FMath::Clamp(Truck.GetBrakePressure(),0.f,1.f);
        Card(26,Y,254,134);
        Box(39,Y+13,72,70,17,Gear < 0 ? Coral : Yellow);
        Label(TEXT("GEAR"),75,Y+27,11,Ink);
        Label(Gear < 0 ? TEXT("R") : Gear == 0 ? TEXT("N") : FString::FromInt(Gear),75,Y+56,31,Ink);
        Label(FString::FromInt(Speed),193,Y+38,36,Cream);
        Label(TEXT("km/h"),193,Y+72,12,Sky);
        Label(TEXT("제동"),58,Y+107,12,Cream);
        for (int32 I=0; I<10; ++I)
        {
            const float X=91+I*13;
            Box(X,Y+100,10,16,4,Deep);
            if (Pressure*10.f>I) Box(X,Y+100,10,16,4,I<7 ? Mint : Coral);
        }
        Label(FString::Printf(TEXT("%.0f%%"),Pressure*100.f),246,Y+107,11,Cream);
        const float Power = Truck.GetLaunchThrottleScale();
        if (Power < 1.f)
        {
            Box(26,Y-44,254,34,15,Power <= 0.f ? Coral : Yellow);
            Label(Power <= 0.f ? TEXT("출발하려면 기어를 낮추세요") : TEXT("가속 제한 · 저단으로 변속"),153,Y-28,12,Ink);
        }
    }

    void Arrow(float X, float Y, EGearArrow Key, Color Tint)
    {
        Point D(0,-1);
        switch (Key)
        {
        case EGearArrow::Down: D=Point(0,1); break;
        case EGearArrow::Left: D=Point(-1,0); break;
        case EGearArrow::Right: D=Point(1,0); break;
        default: break;
        }
        const Point C(X,Y), Side(-D.Y,D.X);
        const Point Tail = C-D*5.f;
        const float W = D.X == 0 ? 8.f : 12.f;
        const float H = D.X == 0 ? 12.f : 8.f;
        Box(Tail.X-W/2,Tail.Y-H/2,W,H,2,Tint);
        const Point Base = C-D*2.f;
        Triangle(C+D*12.f, Base+Side*11.f, Base-Side*11.f, Tint);
    }

    void Row(float X, float Y, const FString& Name, Color Accent, const TArray<EGearArrow>& Keys,
        const TArray<EGearArrow>& Progress)
    {
        const bool Active = FGearPatternState::IsPrefix(Progress,Keys);
        const float Alpha = Active || Progress.IsEmpty() ? 1.f : .38f;
        Box(X,Y,68,31,10,Accent.CopyWithNewOpacity(Alpha));
        Label(Name,X+34,Y+15,13,Ink);
        if (Keys.IsEmpty()) Label(TEXT("MAX"),X+112,Y+15,13,Muted);
        for (int32 I=0; I<Keys.Num(); ++I)
        {
            const bool Done = Active && I<Progress.Num();
            const bool Next = Active && !Progress.IsEmpty() && I==Progress.Num();
            const float Left=X+78+I*38;
            const float Top=Y+(Done ? 3 : Next ? -3 : 0);
            if (!Done) Box(Left,Y+3,32,32,9,Deep);
            const Color Fill = Done ? Mint : Next ? Yellow : Cream;
            Box(Left,Top,32,32,9,Fill.CopyWithNewOpacity(Alpha));
            if (Done)
                Stroke({Point(Left+8,Top+16),Point(Left+14,Top+22),Point(Left+25,Top+10)},Ink,4);
            else Arrow(Left+16,Top+16,Keys[I],Ink);
        }
    }

    void Shifter(const ADrivingPlayerController& PC, float Width, float Height, bool ShowFeedback)
    {
        const auto& Progress = PC.GetGearProgress();
        const int32 Count = FMath::Max(4,PC.GetUpPattern().Num());
        const float W = 104+Count*38, X=Width-26-W, Y=Height-178;
        Card(X,Y,W,149);
        Row(X+16,Y+14,TEXT("상향"),Mint,PC.GetUpPattern(),Progress);
        Row(X+16,Y+57,TEXT("하향"),Sky,PC.GetDownPattern(),Progress);
        Row(X+16,Y+100,TEXT("R / D"),Coral,PC.GetReversePattern(),Progress);
        if (ShowFeedback)
        {
            Box(X,Y-44,W,34,14,Yellow);
            Label(PC.GetGearFeedback(),X+W/2,Y-28,12,Ink);
        }
    }
};

class STruckDashboard final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(STruckDashboard) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, ADrivingHUD* InHUD)
    {
        Owner = InHUD;
        SetVisibility(EVisibility::HitTestInvisible);
        ForceVolatile(true);
    }

    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

    virtual void Tick(const FGeometry&, double Now, float) override
    {
        const auto* PC = Owner.IsValid() ? Cast<ADrivingPlayerController>(Owner->GetOwningPlayerController()) : nullptr;
        if (PC && Revision != PC->GetPatternRevision())
        {
            Revision = PC->GetPatternRevision();
            FeedbackUntil = Now+1.6;
        }
    }

    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Area, const FSlateRect&, FSlateWindowElementList& List,
        int32 Layer, const FWidgetStyle&, bool) const override
    {
        if (!Owner.IsValid() || !Owner->bShowHUD) return Layer;
        const auto* PC = Cast<ADrivingPlayerController>(Owner->GetOwningPlayerController());
        if (!PC) return Layer;
        const Point Size(Area.GetLocalSize());
        const float Scale = FMath::Min(Size.X/1440.f, Size.Y/740.f);
        if (Scale <= 0) return Layer;
        const float W=Size.X/Scale, H=Size.Y/Scale;
        FPainter P{Area,List,Layer,Scale,*FSlateApplication::Get().GetRenderer()->GetFontMeasureService()};
        const auto Role = PC->GetDrivingRole();
        P.RoleBadge(Role);
        const ACoopVehicle* Truck = PC->GetSharedVehicle();
        if (!IsValid(Truck) || Truck->IsDrivingDisabled() || Role == EDrivingRole::None)
        {
            P.Card(W/2-200,H/2-36,400,72);
            P.Label(!IsValid(Truck) ? TEXT("트럭을 준비하고 있어요") : Truck->IsDrivingDisabled()
                ? TEXT("트럭이 잡혔어요! 운전 종료") : TEXT("4명이 모이면 출발합니다"),W/2,H/2,19,Cream);
        }
        else
        {
            P.Instruments(*Truck,H-163);
            if (Role == EDrivingRole::Gear || Role == EDrivingRole::Solo)
                P.Shifter(*PC,W,H,!PC->GetGearFeedback().IsEmpty() && FSlateApplication::Get().GetCurrentTime()<FeedbackUntil);
        }
        return P.Layer;
    }

private:
    TWeakObjectPtr<ADrivingHUD> Owner;
    uint32 Revision = 0;
    double FeedbackUntil = 0;
};
}

void ADrivingHUD::BeginPlay()
{
    Super::BeginPlay();
    APlayerController* PC = GetOwningPlayerController();
    ULocalPlayer* Player = PC ? PC->GetLocalPlayer() : nullptr;
    UGameViewportClient* Viewport = Player ? Player->ViewportClient : nullptr;
    if (!Viewport) return;
    DashboardPlayer = Player;
    DashboardViewport = Viewport;
    Dashboard = SNew(CoopDashboard::STruckDashboard, this);
    Viewport->AddViewportWidgetForPlayer(Player, Dashboard.ToSharedRef(), 1);
}

void ADrivingHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Dashboard.IsValid() && DashboardViewport.IsValid())
        DashboardViewport->RemoveViewportWidgetForPlayer(DashboardPlayer.Get(), Dashboard.ToSharedRef());
    Dashboard.Reset();
    Super::EndPlay(Reason);
}
