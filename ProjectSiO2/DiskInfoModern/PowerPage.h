#pragma once

#include "PowerPage.g.h"
#include "DiskData.h"

namespace winrt
{
    using Windows::Foundation::IInspectable;
    using Windows::UI::Xaml::Controls::SelectionChangedEventArgs;
    using Windows::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs;
    using Windows::UI::Xaml::RoutedEventArgs;
}

namespace winrt::DiskInfoModern::implementation
{
    struct PowerPage : PowerPageT<PowerPage>
    {
    public:

        PowerPage(
            _In_opt_ HWND WindowHandle = nullptr,
            SiO2::DiskInfo::DiskData const& Data = {},
            std::size_t Selected = 0);

        void InitializeComponent();

        void OnSelectDisk(
            winrt::IInspectable const& sender,
            winrt::SelectionChangedEventArgs const& e);

        void OnValueChanged(
            winrt::IInspectable const& sender,
            winrt::RangeBaseValueChangedEventArgs const& e);

        void OnCommand(
            winrt::IInspectable const& sender,
            winrt::RoutedEventArgs const& e);

    private:

        HWND m_WindowHandle;
        SiO2::DiskInfo::DiskData m_Data;
        std::size_t m_Selected;

        void UpdateValues();
    };
}

namespace winrt::DiskInfoModern::factory_implementation
{
    struct PowerPage : PowerPageT<PowerPage, implementation::PowerPage>
    {
    };
}
