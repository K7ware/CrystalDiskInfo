#pragma once

#include "FontPage.g.h"
#include "DiskData.h"
#include "Settings.h"

namespace winrt
{
    using Windows::Foundation::IInspectable;
    using Windows::UI::Xaml::Controls::SelectionChangedEventArgs;
    using Windows::UI::Xaml::RoutedEventArgs;
}

namespace winrt::DiskInfoModern::implementation
{
    struct FontPage : FontPageT<FontPage>
    {
    public:

        FontPage(
            _In_opt_ HWND WindowHandle = nullptr,
            SiO2::DiskInfo::DiskData const& Data = {});

        void InitializeComponent();

        void OnSelectionChanged(
            winrt::IInspectable const& sender,
            winrt::SelectionChangedEventArgs const& e);

        void OnCommand(
            winrt::IInspectable const& sender,
            winrt::RoutedEventArgs const& e);

    private:

        HWND m_WindowHandle;
        SiO2::DiskInfo::DiskData m_Data;
        SiO2::DiskInfo::FontSettings m_Font;
    };
}

namespace winrt::DiskInfoModern::factory_implementation
{
    struct FontPage : FontPageT<FontPage, implementation::FontPage>
    {
    };
}
