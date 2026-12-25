#pragma once

#include "GraphOptionsPage.g.h"
#include "DiskData.h"
#include "Utils.h"

namespace winrt
{
    using Windows::Foundation::IInspectable;
    using Windows::UI::Xaml::Controls::SelectionChangedEventArgs;
    using Windows::UI::Xaml::RoutedEventArgs;
}

namespace winrt::DiskInfoModern::implementation
{
    struct GraphOptionsPage : GraphOptionsPageT<GraphOptionsPage>
    {
    public:

        GraphOptionsPage(
            _In_opt_ HWND WindowHandle = nullptr,
            SiO2::DiskInfo::DiskData const& Data = {});

        void InitializeComponent();

        void OnSelectLine(
            winrt::IInspectable const& sender,
            winrt::SelectionChangedEventArgs const& e);

        void OnCommand(
            winrt::IInspectable const& sender,
            winrt::RoutedEventArgs const& e);

    private:

        HWND m_WindowHandle;
        SiO2::DiskInfo::DiskData m_Data;
        int m_Line = -1;
        std::vector<winrt::Color> m_Colors;
    };
}

namespace winrt::DiskInfoModern::factory_implementation
{
    struct GraphOptionsPage : GraphOptionsPageT<GraphOptionsPage, implementation::GraphOptionsPage>
    {
    };
}
