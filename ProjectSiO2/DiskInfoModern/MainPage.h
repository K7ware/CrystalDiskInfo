#pragma once

#include "MainPage.g.h"

#include <Windows.h>
#include <span>

#include "Desktop.h"
#include "Settings.h"

namespace winrt
{
    using Windows::Foundation::IInspectable;
    using Windows::UI::Xaml::Controls::Grid;
    using Windows::UI::Xaml::Controls::StackPanel;
    using Windows::UI::Xaml::Controls::TextBlock;
    using Windows::UI::Xaml::Input::KeyboardAccelerator;
    using Windows::UI::Xaml::Input::KeyboardAcceleratorInvokedEventArgs;
    using Windows::UI::Xaml::RoutedEventArgs;
    using Windows::UI::Xaml::SizeChangedEventArgs;
}

namespace winrt::DiskInfoModern::implementation
{
    struct MainPage : MainPageT<MainPage>
    {
    public:

        void InitializeComponent();

        void Start(
            _In_ HWND WindowHandle);

        void OnViewportChanged(
            winrt::IInspectable const& sender,
            winrt::SizeChangedEventArgs const& e);

        SIZE ClientSize(bool Minimum = false) const;
        bool HandleMessage(UINT Message, WPARAM wParam, LPARAM lParam);

        void OnCommand(
            winrt::IInspectable const& sender,
            winrt::RoutedEventArgs const& e);

        void OnAccelerator(
            winrt::KeyboardAccelerator const& sender,
            winrt::KeyboardAcceleratorInvokedEventArgs const& e);

    private:

        HWND m_WindowHandle = nullptr;
        SiO2::DiskInfo::DiskData m_Data;
        std::size_t m_Selected = 0;
        bool m_Reading = false;
        bool m_DialogOpen = false;
        SiO2::DiskInfo::FontSettings m_Font;
        SiO2::DiskInfo::Gadget m_Gadget;
        bool m_HideSmart = false;
        bool m_Resident = false;
        bool m_Exiting = false;
        int m_DetectionDelay = 0;
        int m_Zoom = 0;
        std::size_t m_DriveCount = 8;
        HDEVNOTIFY m_Notification = nullptr;

        void InitializeMenus();
        void UpdateChoices();
        void ResizeDashboard();
        void UpdateLayoutScale();
        void UpdateTargets();
        void SetRefreshTimer(int Minutes);
        void ShowError(const std::wstring& Message);
        void SetOption(LPCWSTR Key, bool Value);
        winrt::fire_and_forget Save(bool Image);
        void ExitApplication();

        winrt::fire_and_forget OpenDialog(
            winrt::IInspectable sender);

        void ApplyFont(
            winrt::TextBlock const& Text,
            double Size = 14);

        winrt::fire_and_forget ReadDisks(
            bool Rescan,
            bool Automatic = false);

        void UpdateLanguage();

        void UpdateDrives();

        void SelectDisk(
            std::size_t Index);

        void ShowFields(
            winrt::StackPanel const& Panel,
            std::span<const SiO2::DiskInfo::DiskField> Fields);

        winrt::Grid CreateRow(
            SiO2::DiskInfo::SmartRow const& Row,
            SiO2::DiskInfo::SmartRow const& Header);

        void CopyDisk();
    };
}

namespace winrt::DiskInfoModern::factory_implementation
{
    struct MainPage : MainPageT<MainPage, implementation::MainPage>
    {
    };
}
