#include "pch.h"
#include "PowerPage.h"
#if __has_include("PowerPage.g.cpp")
#include "PowerPage.g.cpp"
#endif

#include <winrt/Windows.UI.Xaml.Automation.h>

namespace winrt
{
    using Windows::UI::Xaml::Automation::AutomationProperties;
}

namespace winrt::DiskInfoModern::implementation
{
    PowerPage::PowerPage(
        _In_opt_ HWND WindowHandle,
        SiO2::DiskInfo::DiskData const& Data,
        std::size_t Selected) :
        m_WindowHandle(WindowHandle), m_Data(Data), m_Selected(Selected)
    {
    }

    void PowerPage::InitializeComponent()
    {
        PowerPageT::InitializeComponent();
        auto& Data = this->m_Data;
        this->AamLabel().Text(Data.Text(L"AamApm", L"AUTOMATIC_ACOUSTIC_MANAGEMENT"));
        this->ApmLabel().Text(Data.Text(L"AamApm", L"ADVANCED_POWER_MANAGEMENT"));
        this->AamLow().Text(Data.Text(L"AamApm", L"AAM_LOW"));
        this->AamHigh().Text(Data.Text(L"AamApm", L"AAM_HIGH"));
        this->ApmLow().Text(Data.Text(L"AamApm", L"APM_LOW"));
        this->ApmHigh().Text(Data.Text(L"AamApm", L"APM_HIGH"));
        this->EnableAam().Content(winrt::box_value(Data.Text(L"TrayMenu", L"ENABLE")));
        this->DisableAam().Content(winrt::box_value(Data.Text(L"TrayMenu", L"DISABLE")));
        this->EnableApm().Content(winrt::box_value(Data.Text(L"TrayMenu", L"ENABLE")));
        this->DisableApm().Content(winrt::box_value(Data.Text(L"TrayMenu", L"DISABLE")));
        this->CloseButton().Content(winrt::box_value(Data.Text(L"Dialog", L"OK")));
        this->AamSlider().ValueChanged({ this->get_weak(), &PowerPage::OnValueChanged });
        this->ApmSlider().ValueChanged({ this->get_weak(), &PowerPage::OnValueChanged });
        winrt::AutomationProperties::SetName(this->DiskSelector(), Data.Text(L"DiskStatus", L"DISK"));
        for (std::size_t i = 0; i < Data.Count(); ++i)
        {
            this->DiskSelector().Items().Append(winrt::box_value(Data.DiskName(i)));
        }
        this->DiskSelector().SelectedIndex(static_cast<int>(this->m_Selected));
    }

    void PowerPage::UpdateValues()
    {
        auto Current = this->m_Data.Power(this->m_Selected);
        auto Status = [this](bool Supported, bool Enabled, int Value)
        {
            if (!Supported) return std::wstring(L"—");
            return std::format(L"{}  ·  {:02X}h", this->m_Data.Text(
                L"Dialog", Enabled ? L"ENABLED" : L"DISABLED"), Value);
        };
        auto Aam = Status(Current.AamSupported, Current.AamEnabled, Current.Aam);
        if (Current.AamSupported && Current.RecommendedAam)
        {
            Aam += std::format(L"    ·    {}: {:02X}h",
                this->m_Data.Text(L"AamApm", L"AAM_RECOMMEND"), Current.RecommendedAam);
        }
        this->AamStatus().Text(Aam);
        this->ApmStatus().Text(Status(Current.ApmSupported, Current.ApmEnabled, Current.Apm));
        this->AamSlider().IsEnabled(Current.AamSupported);
        this->ApmSlider().IsEnabled(Current.ApmSupported);
        this->EnableAam().IsEnabled(Current.AamSupported);
        this->EnableApm().IsEnabled(Current.ApmSupported);
        this->DisableAam().IsEnabled(Current.AamSupported && Current.AamEnabled);
        this->DisableApm().IsEnabled(Current.ApmSupported && Current.ApmEnabled);
        this->AamSlider().Value(Current.Aam >= 0x80 ? Current.Aam : 0xFE);
        this->ApmSlider().Value(Current.Apm ? Current.Apm : 0xFE);
        this->AamValue().Text(Current.AamSupported
            ? std::format(L"{:02X}h", static_cast<int>(this->AamSlider().Value())) : L"—");
        this->ApmValue().Text(Current.ApmSupported
            ? std::format(L"{:02X}h", static_cast<int>(this->ApmSlider().Value())) : L"—");
    }

    void PowerPage::OnSelectDisk(
        winrt::IInspectable const& sender,
        winrt::SelectionChangedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(e);
        int Index = this->DiskSelector().SelectedIndex();
        if (Index < 0) return;
        this->m_Selected = Index;
        this->ErrorText().Text(L"");
        this->UpdateValues();
    }

    void PowerPage::OnValueChanged(
        winrt::IInspectable const& sender,
        winrt::RangeBaseValueChangedEventArgs const& e)
    {
        auto Value = sender == this->AamSlider() ? this->AamValue() : this->ApmValue();
        Value.Text(std::format(L"{:02X}h", static_cast<int>(e.NewValue())));
    }

    void PowerPage::OnCommand(
        winrt::IInspectable const& sender,
        winrt::RoutedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(e);
        if (sender == this->CloseButton())
        {
            ::PostMessageW(this->m_WindowHandle, WM_CLOSE, 0, 0);
            return;
        }
        // Selecting a disk or moving a slider must never issue an ATA command.
        bool Acoustic = sender == this->EnableAam() || sender == this->DisableAam();
        bool Enable = sender == this->EnableAam() || sender == this->EnableApm();
        auto Slider = Acoustic ? this->AamSlider() : this->ApmSlider();
        bool Success = this->m_Data.SetPower(this->m_Selected, Acoustic,
            Enable, static_cast<int>(Slider.Value()));
        this->UpdateValues();
        this->ErrorText().Text(Success ? winrt::hstring() :
            winrt::hresult_error(HRESULT_FROM_WIN32(ERROR_IO_DEVICE)).message());
    }
}
