#pragma once

#include "AboutPage.g.h"

#include <Windows.h>

namespace winrt
{
    using Windows::Foundation::IInspectable;
    using Windows::UI::Xaml::RoutedEventArgs;
}

namespace winrt::DiskInfoModern::implementation
{
    struct AboutPage : AboutPageT<AboutPage>
    {
    public:

        AboutPage(
            _In_opt_ HWND WindowHandle = nullptr,
            winrt::hstring const& CloseText = L"OK");

        void InitializeComponent();

        void CloseButtonClick(
            winrt::IInspectable const& sender,
            winrt::RoutedEventArgs const& e);

    private:

        HWND m_WindowHandle;
        winrt::hstring m_CloseText;
    };
}

namespace winrt::DiskInfoModern::factory_implementation
{
    struct AboutPage : AboutPageT<AboutPage, implementation::AboutPage>
    {
    };
}
