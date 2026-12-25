#include "pch.h"
#include "GraphPage.h"
#if __has_include("GraphPage.g.cpp")
#include "GraphPage.g.cpp"
#endif

#include "DiskInfoDefaults.h"
#include "GraphOptionsPage.h"
#include "Settings.h"

#include <algorithm>
#include <cmath>
#include <winrt/Windows.UI.Xaml.Automation.h>
#include <winrt/Windows.UI.Xaml.Media.Imaging.h>

namespace winrt
{
    using Windows::UI::Xaml::Automation::AutomationProperties;
    using Windows::UI::Xaml::Controls::StackPanel;
    using Windows::UI::Xaml::Controls::Orientation;
    using Windows::UI::Xaml::HorizontalAlignment;
    using Windows::UI::Xaml::VerticalAlignment;
    using Windows::UI::Xaml::TextTrimming;
    using Windows::UI::Xaml::Shapes::Rectangle;
    using Windows::UI::Xaml::Controls::Canvas;
    using Windows::UI::Xaml::Controls::Primitives::ToggleButton;
    using Windows::UI::Xaml::Controls::TextBlock;
    using Windows::UI::Xaml::Controls::ToolTipService;
    using Windows::UI::Xaml::DataTemplate;
    using Windows::UI::Xaml::Media::Brush;
    using Windows::UI::Xaml::Media::Imaging::BitmapImage;
    using Windows::UI::Xaml::Media::SolidColorBrush;
    using Windows::UI::Xaml::Shapes::Ellipse;
    using Windows::UI::Xaml::Shapes::Line;
    using Windows::UI::Xaml::Shapes::Polyline;
    using Windows::UI::Xaml::Visibility;
}

namespace SiO2::DiskInfo
{
    static std::wstring FormatTime(std::time_t Time, LPCWSTR Format)
    {
        std::tm Date = {};
        ::localtime_s(&Date, &Time);
        WCHAR Buffer[32] = {};
        std::wcsftime(Buffer, ARRAYSIZE(Buffer), Format, &Date);
        return Buffer;
    }
}

namespace winrt::DiskInfoModern::implementation
{
    GraphPage::GraphPage(
        _In_opt_ HWND WindowHandle,
        SiO2::DiskInfo::DiskData const& Data,
        std::size_t Selected) :
        m_WindowHandle(WindowHandle), m_Data(Data), m_Selected(Selected)
    {
    }

    void GraphPage::InitializeComponent()
    {
        GraphPageT::InitializeComponent();
        auto& Data = this->m_Data;
        this->AllOn().Content(winrt::box_value(Data.Text(L"Graph", L"ALL_ON")));
        this->AllOff().Content(winrt::box_value(Data.Text(L"Graph", L"ALL_OFF")));
        this->CustomizeLabel().Text(Data.Text(L"WindowTitle", L"CUSTOMIZE"));
        this->EmptyText().Text(Data.Text(L"Graph", L"PLEASE_SELECT_ITEM"));
        winrt::AutomationProperties::SetName(this->MetricSelector(), Data.Text(L"Dialog", L"LIST_ATTRIBUTE_NAME"));
        winrt::AutomationProperties::SetName(this->Timeline(), Data.Text(L"WindowTitle", L"GRAPH"));
        auto Template = this->Resources().Lookup(winrt::box_value(L"SeriesButton")).as<winrt::DataTemplate>();
        for (std::size_t i = 0; i < Data.Count(); ++i)
        {
            auto Button = Template.LoadContent().as<winrt::ToggleButton>();
            Button.IsChecked(i == this->m_Selected);
            auto Name = Data.DiskName(i);
            auto Drive = Data.Summary(i).Drives;
            Button.Tag(winrt::box_value(Drive.empty() ? std::to_wstring(i + 1) : Drive));
            winrt::AutomationProperties::SetName(Button, Name);
            winrt::ToolTipService::SetToolTip(Button, winrt::box_value(Name));
            Button.Click({ this->get_weak(), &GraphPage::OnCommand });
            this->SeriesBar().Children().Append(Button);
        }
        this->LoadOptions();
        this->InitializeMenus();
        this->LoadMetrics();
    }

    void GraphPage::InitializeMenus()
    {
        using SiO2::DiskInfo::ConfigureChoices;
        using SiO2::DiskInfo::MenuChoice;
        auto Weak = this->get_weak();
        auto Menu = [this](LPCWSTR Key) { return this->m_Data.MenuText(Key); };
        this->FileMenu().Title(Menu(L"FILE"));
        this->CustomizeItem().Text(Menu(L"CUSTOMIZE"));
        this->ExitItem().Text(Menu(L"EXIT"));
        this->OptionMenu().Title(Menu(L"OPTION"));
        this->LegendMenu().Text(Menu(L"LEGEND_POSITION"));
        this->PointsMenu().Text(Menu(L"MAX_PLOT_POINT"));
        this->FormatMenu().Text(Menu(L"TIME_FORMAT"));
        this->AttributeMenu().Text(Menu(L"ATTRIBUTE"));
        this->WeekendItem().Text(Menu(L"PAINT_WEEKEND"));
        this->WeekendItem().IsChecked(SiO2::DiskInfo::ReadFlag(SiO2::DiskInfo::Flags::PaintWeekend));
        this->m_Legend = ConfigureChoices(this->LegendMenu(), L"LegendPosition", 2,
            { { 0, Menu(L"NORTH_WEST") }, { 1, Menu(L"NORTH_EAST") },
              { 2, Menu(L"SOUTH_WEST") }, { 3, Menu(L"SOUTH_EAST") } }, [Weak](int Value)
            {
                if (auto Page = Weak.get())
                {
                    Page->m_Legend = Value;
                    Page->Draw();
                }
            });
        std::vector<MenuChoice> Points;
        for (int Limit : SiO2::DiskInfo::GraphPointLimits) Points.push_back({ Limit, std::to_wstring(Limit) });
        Points.push_back({ 0, Menu(L"ALL") });
        this->m_MaxPoints = ConfigureChoices(this->PointsMenu(), L"MaxPlotPoint", 100, Points, [Weak](int Value)
        {
            if (auto Page = Weak.get())
            {
                Page->m_MaxPoints = Value;
                Page->OnSelectMetric(nullptr, nullptr);
            }
        });
        std::vector<MenuChoice> Formats;
        for (auto const& Format : SiO2::DiskInfo::GraphTimeFormats)
            Formats.push_back({ static_cast<int>(Formats.size()), Format.Label });
        this->m_TimeFormat = ConfigureChoices(this->FormatMenu(), L"TimeFormat", 0, Formats,
            [Weak](int Value)
            {
                if (auto Page = Weak.get())
                {
                    Page->m_TimeFormat = Value;
                    Page->Draw();
                }
            });
        std::vector<MenuChoice> Vendors = { { -1, Menu(L"AUTO") } };
        auto Sections = SiO2::DiskInfo::DiskData::Attributes();
        for (std::size_t i = 0; i < Sections.size(); ++i)
        {
            auto Label = Sections[i].substr(5);
            if (Label == L"JMicron") continue; // The language tables distinguish 60x, 61x and 66x.
            if (Label == L"Ssd") Label = L"ATA";
            Vendors.push_back({ static_cast<int>(i), Label.empty() ? L"HDD" : L"SSD - " + Label });
        }
        this->m_Attribute = ConfigureChoices(this->AttributeMenu(), L"Attribute", -1, Vendors, [Weak](int Value)
        {
            if (auto Page = Weak.get())
            {
                Page->m_Attribute = Value;
                Page->LoadMetrics();
            }
        });
    }

    void GraphPage::LoadMetrics()
    {
        int Selected = this->MetricSelector().SelectedIndex();
        this->MetricSelector().Items().Clear();
        this->m_Metrics = this->m_Data.Metrics(this->m_Attribute);
        for (auto const& Metric : this->m_Metrics)
        {
            this->MetricSelector().Items().Append(winrt::box_value(Metric.Name));
        }
        if (!this->m_Metrics.empty()) this->MetricSelector().SelectedIndex(
            Selected >= 0 && Selected < static_cast<int>(this->m_Metrics.size()) ? Selected : 0);
    }

    void GraphPage::LoadOptions()
    {
        this->m_Colors.clear();
        this->m_Colors.push_back(SiO2::DiskInfo::GraphColor(0));
        auto Buttons = this->SeriesBar().Children();
        for (UINT i = 0; i < Buttons.Size(); ++i)
        {
            auto Button = Buttons.GetAt(i).as<winrt::ToggleButton>();
            auto Color = SiO2::DiskInfo::GraphColor(i + 1);
            this->m_Colors.push_back(Color);
            Button.FindName(L"Dot").as<winrt::Ellipse>().Fill(winrt::SolidColorBrush(Color));
        }
        this->GraphImage().Source(nullptr);
        auto Image = SiO2::DiskInfo::ReadSetting(L"GraphImage");
        if (!Image.empty())
        {
            try
            {
                winrt::BitmapImage Bitmap;
                Bitmap.DecodePixelWidth(1600);
                Bitmap.SetSource(SiO2::DiskInfo::OpenFileStream(Image.c_str()));
                this->GraphImage().Source(Bitmap);
            }
            catch (winrt::hresult_error const& Error)
            {
                ::OutputDebugStringW(Error.message().c_str());
            }
        }
    }

    void GraphPage::OnSelectMetric(
        winrt::IInspectable const& sender,
        winrt::SelectionChangedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(e);
        int Index = this->MetricSelector().SelectedIndex();
        if (Index < 0) return;
        auto& Metric = this->m_Metrics[Index];
        this->m_Series.clear();
        auto Buttons = this->SeriesBar().Children();
        bool Selected = false;
        winrt::ToggleButton First{ nullptr };
        for (UINT i = 0; i < Buttons.Size(); ++i)
        {
            auto Button = Buttons.GetAt(i).as<winrt::ToggleButton>();
            this->m_Series.push_back(this->m_Data.Series(i, Metric.Key, this->m_MaxPoints));
            bool Available = !this->m_Series.back().Samples.empty();
            Button.IsEnabled(Available);
            if (Available && !First) First = Button;
            if (Available && Button.IsChecked().Value()) Selected = true;
        }
        if (!Selected && First) First.IsChecked(true);
        this->Timeline().Value(1000);
        this->Draw();
    }

    void GraphPage::Draw()
    {
        auto Plot = this->Plot();
        auto Shapes = Plot.Children();
        Shapes.Clear();
        double Width = Plot.ActualWidth() - 130;
        double Height = Plot.ActualHeight() - 70;
        if (Width <= 0 || Height <= 0) return;
        constexpr double Left = 86;
        constexpr double Top = 26;
        auto Buttons = this->SeriesBar().Children();
        std::vector<UINT> Active;
        double Min = 0, Max = 0;
        this->m_Start = this->m_End = 0;
        for (UINT i = 0; i < this->m_Series.size(); ++i)
        {
            auto const& Samples = this->m_Series[i].Samples;
            if (Samples.empty() || !Buttons.GetAt(i).as<winrt::ToggleButton>().IsChecked().Value()) continue;
            if (Active.empty())
            {
                this->m_Start = Samples.front().Time;
                Min = Max = Samples.front().Value;
            }
            Active.push_back(i);
            this->m_Start = (std::min)(this->m_Start, Samples.front().Time);
            this->m_End = (std::max)(this->m_End, Samples.back().Time);
            for (auto const& Sample : Samples)
            {
                Min = (std::min)(Min, static_cast<double>(Sample.Value));
                Max = (std::max)(Max, static_cast<double>(Sample.Value));
            }
        }
        this->Legend().Visibility(Active.empty() ? winrt::Visibility::Collapsed : winrt::Visibility::Visible);
        this->Legend().HorizontalAlignment(this->m_Legend % 2 ? winrt::HorizontalAlignment::Right : winrt::HorizontalAlignment::Left);
        this->Legend().VerticalAlignment(this->m_Legend < 2 ? winrt::VerticalAlignment::Top : winrt::VerticalAlignment::Bottom);
        auto Entries = this->LegendEntries().Children();
        Entries.Clear();
        for (auto i : Active)
        {
            winrt::StackPanel Row;
            Row.Orientation(winrt::Orientation::Horizontal);
            Row.Spacing(6);
            winrt::Ellipse Dot;
            Dot.Width(8);
            Dot.Height(8);
            Dot.Fill(winrt::SolidColorBrush(this->m_Colors[i + 1]));
            Row.Children().Append(Dot);
            winrt::TextBlock Name;
            Name.Text(this->m_Data.DiskName(i));
            Name.FontSize(12);
            Name.MaxWidth(260);
            Name.TextTrimming(winrt::TextTrimming::CharacterEllipsis);
            Row.Children().Append(Name);
            Entries.Append(Row);
        }
        this->EmptyText().Visibility(Active.empty() ? winrt::Visibility::Visible : winrt::Visibility::Collapsed);
        this->Timeline().IsEnabled(this->m_End > this->m_Start);
        this->UpdateReadout();
        if (Active.empty()) return;
        int Threshold = Active.size() == 1 ? this->m_Series[Active.front()].Threshold : -1;
        if (Threshold > 0)
        {
            Min = (std::min)(Min, static_cast<double>(Threshold));
            Max = (std::max)(Max, static_cast<double>(Threshold));
        }
        double Step = (std::max)(1.0, std::ceil((Max - Min) / 4));
        Min = std::floor(Min / Step) * Step;
        Max = (std::max)(Min + 4 * Step, std::ceil(Max / Step) * Step);
        auto X = [&](std::time_t Time)
        {
            return Left + Width * (this->m_Start == this->m_End ? 0.5 :
                static_cast<double>(Time - this->m_Start) / (this->m_End - this->m_Start));
        };
        auto Y = [&](double Value) { return Top + Height * (Max - Value) / (Max - Min); };
        auto Label = [&](double x, double y, std::wstring const& Text, double Alignment)
        {
            winrt::TextBlock Block;
            Block.Text(Text);
            Block.FontSize(12);
            Block.Opacity(0.75);
            Block.Measure({ 240, 40 });
            double Position = x - Block.DesiredSize().Width * Alignment;
            winrt::Canvas::SetLeft(Block, (std::min)(Position, Plot.ActualWidth() - Block.DesiredSize().Width - 4));
            winrt::Canvas::SetTop(Block, y);
            Shapes.Append(Block);
        };
        auto Rule = [&](double y, winrt::Brush const& Brush, bool Dashed)
        {
            winrt::Line Line;
            Line.X1(Left);
            Line.X2(Left + Width);
            Line.Y1(y);
            Line.Y2(y);
            Line.Stroke(Brush);
            Line.Opacity(Dashed ? 1 : 0.14);
            if (Dashed)
            {
                Line.StrokeDashArray().Append(5);
                Line.StrokeDashArray().Append(4);
                winrt::ToolTipService::SetToolTip(Line, winrt::box_value(std::format(
                    L"{}: {}", this->m_Data.Text(L"Dialog", L"LIST_THRESHOLD"), Threshold)));
            }
            Shapes.Append(Line);
        };
        auto Span = this->m_End - this->m_Start;
        if (this->WeekendItem().IsChecked() && Span && Span < Width * 7 * 86400)
        {
            // Advance by calendar days, not 86400 seconds across a DST change.
            std::tm Date = {};
            ::localtime_s(&Date, &this->m_Start);
            Date.tm_mday -= (Date.tm_wday + 1) % 7;
            Date.tm_hour = Date.tm_min = Date.tm_sec = 0;
            Date.tm_isdst = -1;
            auto Saturday = std::mktime(&Date);
            while (Saturday >= 0 && Saturday < this->m_End)
            {
                Date.tm_mday += 2;
                Date.tm_isdst = -1;
                auto Monday = std::mktime(&Date);
                if (Monday <= Saturday) break;
                double Start = X((std::max)(Saturday, this->m_Start));
                double End = X((std::min)(Monday, this->m_End));
                if (End > Start)
                {
                    winrt::Rectangle Band;
                    Band.Fill(this->Foreground());
                    Band.Opacity(0.06);
                    Band.Width(End - Start);
                    Band.Height(Height);
                    winrt::Canvas::SetLeft(Band, Start);
                    winrt::Canvas::SetTop(Band, Top);
                    Shapes.Append(Band);
                }
                Date.tm_mday += 5;
                Date.tm_isdst = -1;
                Saturday = std::mktime(&Date);
            }
        }
        for (double Value = Min; Value <= Max; Value += Step)
        {
            Rule(Y(Value), this->Foreground(), false);
            Label(Left - 12, Y(Value) - 9, std::format(L"{:.0f}", Value), 1);
        }
        if (Threshold > 0) Rule(Y(Threshold), winrt::SolidColorBrush(this->m_Colors[0]), true);
        auto Pattern = SiO2::DiskInfo::GraphTimeFormats[this->m_TimeFormat].Pattern;
        for (int i = 0; i <= 4; ++i)
        {
            auto Time = this->m_Start + Span * i / 4;
            Label(X(Time), Top + Height + 12, SiO2::DiskInfo::FormatTime(Time, Pattern), 0.5);
            if (!Span) break;
        }
        for (UINT i : Active)
        {
            auto Brush = winrt::SolidColorBrush(this->m_Colors[i + 1]);
            winrt::Polyline Line;
            Line.Stroke(Brush);
            Line.StrokeThickness(2.5);
            auto Points = Line.Points();
            auto const& Samples = this->m_Series[i].Samples;
            float Previous = 0;
            for (auto const& Sample : Samples)
            {
                float x = static_cast<float>(X(Sample.Time));
                float y = static_cast<float>(Y(Sample.Value));
                if (&Sample != &Samples.front()) Points.Append({ x, Previous });
                Points.Append({ x, y });
                Previous = y;
            }
            Shapes.Append(Line);
            winrt::Ellipse Dot;
            Dot.Width(9);
            Dot.Height(9);
            Dot.Fill(Brush);
            winrt::Canvas::SetLeft(Dot, X(Samples.back().Time) - 4.5);
            winrt::Canvas::SetTop(Dot, Y(Samples.back().Value) - 4.5);
            Shapes.Append(Dot);
        }
    }

    void GraphPage::UpdateReadout()
    {
        double Fraction = this->Timeline().Value() / 1000;
        auto Time = this->m_Start + static_cast<std::time_t>((this->m_End - this->m_Start) * Fraction);
        bool ShowMarker = this->m_End > this->m_Start && Fraction < 1;
        this->TimeMarker().Visibility(ShowMarker ? winrt::Visibility::Visible : winrt::Visibility::Collapsed);
        this->TimeMarker().Margin({ 86 + (this->Plot().ActualWidth() - 130) * Fraction, 26, 0, 44 });
        this->Timestamp().Text(Time ? SiO2::DiskInfo::FormatTime(Time, L"%Y/%m/%d  %H:%M:%S") : L"—");
        auto Buttons = this->SeriesBar().Children();
        for (UINT i = 0; i < this->m_Series.size(); ++i)
        {
            auto const& Samples = this->m_Series[i].Samples;
            auto Next = std::upper_bound(Samples.begin(), Samples.end(), Time,
                [](std::time_t t, auto const& Sample) { return t < Sample.Time; });
            auto Button = Buttons.GetAt(i).as<winrt::ToggleButton>();
            std::wstring Name = winrt::unbox_value<winrt::hstring>(Button.Tag()).c_str();
            if (Next != Samples.begin())
            {
                Name += L"   " + std::to_wstring(std::prev(Next)->Value);
                auto const& Key = this->m_Metrics[this->MetricSelector().SelectedIndex()].Key;
                if (Key == L"Temperature") Name += this->m_Data.Fahrenheit ? L" °F" : L" °C";
                if (Key == L"Life") Name += L" %";
            }
            Button.FindName(L"Label").as<winrt::TextBlock>().Text(Name);
        }
    }

    void GraphPage::OnTimeChanged(
        winrt::IInspectable const& sender,
        winrt::RangeBaseValueChangedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(e);
        if (!this->m_Series.empty()) this->UpdateReadout();
    }

    void GraphPage::OnSizeChanged(
        winrt::IInspectable const& sender,
        winrt::SizeChangedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(e);
        this->Draw();
    }

    void GraphPage::OnCommand(
        winrt::IInspectable const& sender,
        winrt::RoutedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(e);
        if (sender == this->ExitItem())
        {
            ::PostMessageW(this->m_WindowHandle, WM_CLOSE, 0, 0);
            return;
        }
        if (sender == this->WeekendItem())
        {
            bool Paint = this->WeekendItem().IsChecked();
            if (!SiO2::DiskInfo::WriteFlag(SiO2::DiskInfo::Flags::PaintWeekend, Paint))
                this->WeekendItem().IsChecked(!Paint);
        }
        if (sender == this->CustomizeButton() || sender == this->CustomizeItem())
        {
            this->Customize();
            return;
        }
        if (sender == this->AllOn() || sender == this->AllOff())
        {
            for (auto const& Child : this->SeriesBar().Children())
            {
                Child.as<winrt::ToggleButton>().IsChecked(sender == this->AllOn());
            }
        }
        this->Draw();
    }

    winrt::fire_and_forget GraphPage::Customize()
    {
        auto Strong = this->get_strong();
        auto Create = [Data = this->m_Data](HWND WindowHandle)
        {
            return winrt::make<GraphOptionsPage>(WindowHandle, Data);
        };
        co_await SiO2::DiskInfo::ShowXamlDialog(this->m_WindowHandle,
            this->CustomizeLabel().Text(), 480, 650, Create);
        this->LoadOptions();
        this->Draw();
    }
}
