#pragma once

#include "GraphPage.g.h"
#include "DiskData.h"
#include "Utils.h"

namespace winrt
{
    using Windows::Foundation::IInspectable;
    using Windows::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs;
    using Windows::UI::Xaml::Controls::SelectionChangedEventArgs;
    using Windows::UI::Xaml::RoutedEventArgs;
    using Windows::UI::Xaml::SizeChangedEventArgs;
}

namespace winrt::DiskInfoModern::implementation
{
    struct GraphPage : GraphPageT<GraphPage>
    {
    public:

        GraphPage(
            _In_opt_ HWND WindowHandle = nullptr,
            SiO2::DiskInfo::DiskData const& Data = {},
            std::size_t Selected = 0);

        void InitializeComponent();

        void OnSelectMetric(
            winrt::IInspectable const& sender,
            winrt::SelectionChangedEventArgs const& e);

        void OnCommand(
            winrt::IInspectable const& sender,
            winrt::RoutedEventArgs const& e);

        void OnSizeChanged(
            winrt::IInspectable const& sender,
            winrt::SizeChangedEventArgs const& e);

        void OnTimeChanged(
            winrt::IInspectable const& sender,
            winrt::RangeBaseValueChangedEventArgs const& e);

    private:

        HWND m_WindowHandle;
        SiO2::DiskInfo::DiskData m_Data;
        std::size_t m_Selected;
        std::vector<SiO2::DiskInfo::GraphMetric> m_Metrics;
        std::vector<SiO2::DiskInfo::GraphSeries> m_Series;
        std::vector<winrt::Color> m_Colors;
        std::time_t m_Start = 0;
        std::time_t m_End = 0;

        int m_Attribute = -1;
        int m_MaxPoints = 0;
        int m_TimeFormat = 0;
        int m_Legend = 0;

        void InitializeMenus();
        void LoadMetrics();
        void LoadOptions();
        void Draw();
        void UpdateReadout();
        winrt::fire_and_forget Customize();
    };
}

namespace winrt::DiskInfoModern::factory_implementation
{
    struct GraphPage : GraphPageT<GraphPage, implementation::GraphPage>
    {
    };
}
