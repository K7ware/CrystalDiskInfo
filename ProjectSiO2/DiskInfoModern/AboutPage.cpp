#include "pch.h"
#include "AboutPage.h"
#if __has_include("AboutPage.g.cpp")
#include "AboutPage.g.cpp"
#endif

#include "Utils.h"
#include <winrt/Windows.UI.Xaml.Documents.h>

namespace winrt::DiskInfoModern::implementation
{
    AboutPage::AboutPage(
        _In_opt_ HWND WindowHandle,
        winrt::hstring const& CloseText) :
        m_WindowHandle(WindowHandle),
        m_CloseText(CloseText)
    {
    }

    void AboutPage::InitializeComponent()
    {
        AboutPageT::InitializeComponent();

        this->ProductName().Text(SiO2::DiskInfo::GetProductName());
        this->Prototype().Text(SiO2::DiskInfo::PrototypeLabel);
        this->Edition().Text(std::format(
            L"{}  ·  2026/12/24", SiO2::DiskInfo::Architecture));
        this->CloseButton().Content(winrt::box_value(this->m_CloseText));
    }

    void AboutPage::CloseButtonClick(
        winrt::IInspectable const& sender,
        winrt::RoutedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(e);
        ::PostMessageW(this->m_WindowHandle, WM_CLOSE, 0, 0);
    }
}
