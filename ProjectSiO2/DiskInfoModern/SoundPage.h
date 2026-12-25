#pragma once

#include "SoundPage.g.h"
#include "DiskData.h"

namespace winrt
{
    using Windows::Foundation::IInspectable;
    using Windows::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs;
    using Windows::UI::Xaml::ExceptionRoutedEventArgs;
    using Windows::UI::Xaml::RoutedEventArgs;
}

namespace winrt::DiskInfoModern::implementation
{
    struct SoundPage : SoundPageT<SoundPage>
    {
    public:

        SoundPage(
            _In_opt_ HWND WindowHandle = nullptr,
            SiO2::DiskInfo::DiskData const& Data = {});

        void InitializeComponent();

        void OnVolumeChanged(
            winrt::IInspectable const& sender,
            winrt::RangeBaseValueChangedEventArgs const& e);

        void OnCommand(
            winrt::IInspectable const& sender,
            winrt::RoutedEventArgs const& e);

        void OnMediaFailed(
            winrt::IInspectable const& sender,
            winrt::ExceptionRoutedEventArgs const& e);

    private:

        HWND m_WindowHandle;
        SiO2::DiskInfo::DiskData m_Data;

        void UpdateVolume();
    };
}

namespace winrt::DiskInfoModern::factory_implementation
{
    struct SoundPage : SoundPageT<SoundPage, implementation::SoundPage>
    {
    };
}
