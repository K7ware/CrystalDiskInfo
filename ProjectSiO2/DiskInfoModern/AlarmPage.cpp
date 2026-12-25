#include "pch.h"
#include "AlarmPage.h"
#if __has_include("AlarmPage.g.cpp")
#include "AlarmPage.g.cpp"
#endif

#include "DiskInfoDefaults.h"
#include <winrt/Windows.UI.Xaml.Automation.h>

namespace winrt
{
    using Windows::UI::Xaml::Automation::AutomationProperties;
    using Windows::UI::Xaml::Controls::Border;
    using Windows::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs;
    using Windows::UI::Xaml::Controls::TextBlock;
    using Windows::UI::Xaml::Controls::ToolTipService;
    using Windows::UI::Xaml::DataTemplate;
    using Windows::UI::Xaml::Visibility;
}

namespace winrt::DiskInfoModern::implementation
{
    AlarmPage::AlarmPage(
        _In_opt_ HWND WindowHandle,
        SiO2::DiskInfo::DiskData const& Data,
        std::size_t Selected,
        bool Temperature) :
        m_WindowHandle(WindowHandle), m_Data(Data),
        m_Selected(Selected), m_Temperature(Temperature)
    {
    }

    void AlarmPage::InitializeComponent()
    {
        AlarmPageT::InitializeComponent();
        auto& Data = this->m_Data;
        this->DefaultButton().Content(winrt::box_value(Data.Text(L"HealthStatus", L"DEFAULT")));
        this->ApplyButton().Content(winrt::box_value(Data.Text(L"HealthStatus", L"APPLY")));
        if (this->m_Temperature)
        {
            this->Caption().Visibility(winrt::Visibility::Collapsed);
        }
        else
        {
            this->Caption().Text(Data.Text(L"HealthStatus", L"THRESHOLD_OF_CAUTION") +
                L"  ·  " + Data.Text(L"Dialog", L"LIST_RAW_VALUES"));
        }

        auto Template = this->Resources().Lookup(
            winrt::box_value(L"AlarmRow")).as<winrt::DataTemplate>();
        auto Count = this->m_Temperature ? 1 : std::size(SiO2::DiskInfo::CautionThresholds);
        for (std::size_t i = 0; i < Count; ++i)
        {
            auto const& Threshold = SiO2::DiskInfo::CautionThresholds[i];
            auto Card = Template.LoadContent().as<winrt::Border>();
            auto Label = Card.FindName(L"Label").as<winrt::TextBlock>();
            auto Level = Card.FindName(L"Level").as<winrt::Slider>();
            auto Readout = Card.FindName(L"Readout").as<winrt::TextBlock>();
            Label.Text(this->m_Temperature ? Data.Text(L"Dialog", L"TEMPERATURE") :
                std::format(L"[{}]  {}", Threshold.Id, Data.Text(i == 3 ? L"SmartSsd" : L"Smart", Threshold.Id)));
            winrt::ToolTipService::SetToolTip(Label, winrt::box_value(Label.Text()));
            winrt::AutomationProperties::SetName(Level, Label.Text());
            winrt::AutomationProperties::SetAutomationId(Level,
                this->m_Temperature ? L"AlarmTemperature" : std::wstring(L"Threshold") + Threshold.Id);
            Level.Maximum(this->m_Temperature ? SiO2::DiskInfo::MaximumAlarmTemperature : Threshold.Maximum);
            Level.Minimum(this->m_Temperature ? SiO2::DiskInfo::MinimumAlarmTemperature : 0);
            Level.LargeChange(this->m_Temperature ? 5 : 8);
            auto Update = [Readout, Temperature = this->m_Temperature, i](int Value)
            {
                Readout.Text(Temperature
                    ? std::format(L"{} °C   /   {} °F", Value, Value * 9 / 5 + 32)
                    : std::format(L"{}{}   ·   {:02X}h", Value, i == 3 ? L" %" : L"", Value));
            };
            Update(static_cast<int>(Level.Value()));
            Level.ValueChanged([Update](winrt::IInspectable const&,
                winrt::RangeBaseValueChangedEventArgs const& e)
            {
                Update(static_cast<int>(e.NewValue()));
            });
            this->m_Sliders.push_back(Level);
            this->Rows().Children().Append(Card);
        }
        winrt::AutomationProperties::SetName(this->DiskSelector(), Data.Text(L"DiskStatus", L"DISK"));
        for (std::size_t i = 0; i < Data.Count(); ++i)
        {
            this->DiskSelector().Items().Append(winrt::box_value(Data.DiskName(i)));
        }
        this->DiskSelector().SelectedIndex(static_cast<int>(this->m_Selected));
    }

    void AlarmPage::UpdateValues(bool Defaults)
    {
        auto Settings = this->m_Data.Alarms(this->m_Selected);
        if (Defaults)
        {
            Settings.Temperature = SiO2::DiskInfo::DefaultAlarmTemperature(Settings.IsSsd);
            for (std::size_t i = 0; i < Settings.Thresholds.size(); ++i)
                Settings.Thresholds[i] = SiO2::DiskInfo::CautionThresholds[i].Default;
        }
        for (UINT i = 0; i < this->m_Sliders.size(); ++i)
        {
            bool Enabled = this->m_Temperature || (Settings.IsSsd ? i == 3 && Settings.HasLife : i != 3);
            auto Row = this->Rows().Children().GetAt(i).as<winrt::Border>();
            Row.Opacity(Enabled ? 1.0 : 0.5);
            Row.FindName(L"Readout").as<winrt::TextBlock>().Visibility(
                Enabled ? winrt::Visibility::Visible : winrt::Visibility::Collapsed);
            this->m_Sliders[i].IsEnabled(Enabled);
            this->m_Sliders[i].Value(this->m_Temperature ? Settings.Temperature : Settings.Thresholds[i]);
        }
        bool Editable = this->m_Temperature || !Settings.IsSsd || Settings.HasLife;
        this->DefaultButton().IsEnabled(Editable);
        this->ApplyButton().IsEnabled(Editable);
        this->ErrorText().Text(L"");
    }

    void AlarmPage::OnSelectDisk(
        winrt::IInspectable const& sender,
        winrt::SelectionChangedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(e);
        int Index = this->DiskSelector().SelectedIndex();
        if (Index < 0) return;
        this->m_Selected = Index;
        this->UpdateValues(false);
    }

    void AlarmPage::OnCommand(
        winrt::IInspectable const& sender,
        winrt::RoutedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(e);
        if (sender == this->DefaultButton())
        {
            this->UpdateValues(true);
            return;
        }
        auto Settings = this->m_Data.Alarms(this->m_Selected);
        if (this->m_Temperature)
        {
            Settings.Temperature = static_cast<int>(this->m_Sliders[0].Value());
        }
        else
        {
            for (std::size_t i = 0; i < this->m_Sliders.size(); ++i)
            {
                Settings.Thresholds[i] = static_cast<int>(this->m_Sliders[i].Value());
            }
        }
        if (!this->m_Data.SetAlarms(this->m_Selected, Settings, this->m_Temperature))
        {
            this->ErrorText().Text(winrt::hresult_error(HRESULT_FROM_WIN32(ERROR_WRITE_FAULT)).message());
            return;
        }
        ::PostMessageW(this->m_WindowHandle, WM_CLOSE, 0, 0);
    }
}
