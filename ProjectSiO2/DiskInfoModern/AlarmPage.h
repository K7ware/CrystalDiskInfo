#pragma once

#include "AlarmPage.g.h"
#include "DiskData.h"

namespace winrt
{
    using Windows::Foundation::IInspectable;
    using Windows::UI::Xaml::Controls::SelectionChangedEventArgs;
    using Windows::UI::Xaml::Controls::Slider;
    using Windows::UI::Xaml::RoutedEventArgs;
}

namespace winrt::DiskInfoModern::implementation
{
    struct AlarmPage : AlarmPageT<AlarmPage>
    {
    public:

        AlarmPage(
            _In_opt_ HWND WindowHandle = nullptr,
            SiO2::DiskInfo::DiskData const& Data = {},
            std::size_t Selected = 0,
            bool Temperature = false);

        void InitializeComponent();

        void OnSelectDisk(
            winrt::IInspectable const& sender,
            winrt::SelectionChangedEventArgs const& e);

        void OnCommand(
            winrt::IInspectable const& sender,
            winrt::RoutedEventArgs const& e);

    private:

        HWND m_WindowHandle;
        SiO2::DiskInfo::DiskData m_Data;
        std::size_t m_Selected;
        bool m_Temperature;
        std::vector<winrt::Slider> m_Sliders;

        void UpdateValues(bool Defaults);
    };
}

namespace winrt::DiskInfoModern::factory_implementation
{
    struct AlarmPage : AlarmPageT<AlarmPage, implementation::AlarmPage>
    {
    };
}
