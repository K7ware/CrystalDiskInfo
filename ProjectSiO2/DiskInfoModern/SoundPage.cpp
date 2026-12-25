#include "pch.h"
#include "SoundPage.h"
#if __has_include("SoundPage.g.cpp")
#include "SoundPage.g.cpp"
#endif

#include "Settings.h"
#include "Utils.h"

#include <winrt/Windows.UI.Xaml.Automation.h>

namespace winrt
{
    using Windows::UI::Xaml::Automation::AutomationProperties;
    using Windows::UI::Xaml::Controls::ToolTipService;
}

namespace winrt::DiskInfoModern::implementation
{
    SoundPage::SoundPage(
        _In_opt_ HWND WindowHandle,
        SiO2::DiskInfo::DiskData const& Data) :
        m_WindowHandle(WindowHandle), m_Data(Data)
    {
    }

    void SoundPage::InitializeComponent()
    {
        SoundPageT::InitializeComponent();
        auto& Data = this->m_Data;
        auto Default = Data.Text(L"Dialog", L"DEFAULT");
        auto Sound = Data.Text(L"Menu", L"ALERT_SOUND");
        auto Browse = Data.Text(L"Customize", L"SUPPORTED_SOUND_FORMAT") + L"  ·  WAV, MP3, Opus";
        this->DefaultButton().Content(winrt::box_value(Default));
        this->SaveButton().Content(winrt::box_value(Data.Text(L"Dialog", L"OK")));
        this->FilePath().Header(winrt::box_value(Sound));
        this->FilePath().PlaceholderText(Default);
        this->FilePath().Text(SiO2::DiskInfo::ReadSetting(L"AlertSoundPath"));
        winrt::AutomationProperties::SetName(this->BrowseButton(), Browse);
        winrt::ToolTipService::SetToolTip(this->BrowseButton(), winrt::box_value(Browse));
        winrt::AutomationProperties::SetName(this->PlayButton(), Sound);
        winrt::ToolTipService::SetToolTip(this->PlayButton(), winrt::box_value(Sound));
        winrt::AutomationProperties::SetName(this->VolumeSlider(), Sound + L" (%)");
        this->VolumeSlider().Value(SiO2::DiskInfo::ReadNumber(L"Setting", L"AlertSoundVolume", 80, 0, 100));
        this->UpdateVolume();
    }

    void SoundPage::UpdateVolume()
    {
        int Volume = static_cast<int>(this->VolumeSlider().Value());
        this->VolumeText().Text(std::format(L"{} %", Volume));
        this->VolumeIcon().Glyph(Volume > 66 ? L"\xE995" : Volume > 33 ? L"\xE994" :
            Volume > 0 ? L"\xE993" : L"\xE74F");
        this->Preview().Volume(Volume / 100.0);
    }

    void SoundPage::OnVolumeChanged(
        winrt::IInspectable const& sender,
        winrt::RangeBaseValueChangedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(e);
        this->UpdateVolume();
    }

    void SoundPage::OnMediaFailed(
        winrt::IInspectable const& sender,
        winrt::ExceptionRoutedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(sender);
        if (!SiO2::DiskInfo::TryFallbackAlert(this->Preview()))
        {
            this->ErrorText().Text(e.ErrorMessage());
        }
    }

    void SoundPage::OnCommand(
        winrt::IInspectable const& sender,
        winrt::RoutedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(e);
        this->ErrorText().Text(L"");
        try
        {
            this->Preview().Stop();
            if (sender == this->DefaultButton())
            {
                this->FilePath().Text(L"");
                this->VolumeSlider().Value(80);
            }
            else if (sender == this->BrowseButton())
            {
                auto Path = SiO2::DiskInfo::SelectFile(this->m_WindowHandle,
                    this->m_Data.Text(L"Customize", L"SUPPORTED_SOUND_FORMAT").c_str(),
                    L"*.wav;*.mp3;*.opus");
                if (!Path.empty()) this->FilePath().Text(Path);
            }
            else if (sender == this->PlayButton())
            {
                SiO2::DiskInfo::PlayAlert(this->Preview(), this->FilePath().Text().c_str(),
                    static_cast<int>(this->VolumeSlider().Value()));
            }
            else if (sender == this->SaveButton())
            {
                auto Volume = std::to_wstring(static_cast<int>(this->VolumeSlider().Value()));
                if (!SiO2::DiskInfo::WriteSetting(L"Setting", L"AlertSoundPath", this->FilePath().Text().c_str()) ||
                    !SiO2::DiskInfo::WriteSetting(L"Setting", L"AlertSoundVolume", Volume))
                {
                    throw winrt::hresult_error(HRESULT_FROM_WIN32(ERROR_WRITE_FAULT));
                }
                ::PostMessageW(this->m_WindowHandle, WM_CLOSE, 0, 0);
            }
        }
        catch (winrt::hresult_error const& Error)
        {
            this->ErrorText().Text(Error.message());
        }
    }
}
