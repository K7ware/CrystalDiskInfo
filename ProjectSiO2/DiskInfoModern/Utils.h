#pragma once

#include <Windows.h>
#include <functional>
#include <vector>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.UI.h>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.Storage.Streams.h>

namespace winrt
{
    using Windows::Foundation::IAsyncAction;
    using Windows::Storage::Streams::IRandomAccessStream;
    using Windows::UI::Color;
    using Windows::UI::Xaml::ElementTheme;
    using Windows::UI::Xaml::FrameworkElement;
    using Windows::UI::Xaml::UIElement;
    using Windows::UI::Xaml::Controls::MediaElement;
    using Windows::UI::Xaml::Controls::MenuFlyoutSubItem;
}

namespace SiO2::DiskInfo
{
#if defined(_M_ARM64)
    inline constexpr auto Architecture = L"ARM64";
#elif defined(_M_X64)
    inline constexpr auto Architecture = L"x64";
#else
    inline constexpr auto Architecture = L"x86";
#endif

    inline constexpr auto PrototypeLabel = L"[MODERN PROTOTYPE]";

    struct MenuChoice
    {
        int Value;
        std::wstring Text;
    };

    int ConfigureChoices(
        winrt::MenuFlyoutSubItem const& Menu,
        LPCWSTR Key,
        int Default,
        const std::vector<MenuChoice>& Choices,
        std::function<void(int)> Changed);

    void ApplyTheme(
        winrt::FrameworkElement const& Content,
        winrt::ElementTheme Theme);

    HRESULT SetXamlWindowContent(
        _In_ HWND WindowHandle,
        winrt::UIElement const& Content);

    std::wstring GetProductName();

    HWND CreateXamlWindow(
        _In_opt_ HWND ParentWindowHandle,
        _In_ DWORD ExtendedWindowStyle,
        _In_ DWORD WindowStyle);

    SIZE GetWindowSize(
        _In_ HWND WindowHandle,
        _In_ int Width,
        _In_ int Height);

    int ShowXamlWindow(
        _In_ HWND WindowHandle,
        _In_ int Width,
        _In_ int Height,
        _In_ int ShowCommand);

    winrt::IAsyncAction ShowXamlDialog(
        _In_ HWND ParentWindowHandle,
        winrt::hstring Title,
        int Width,
        int Height,
        std::function<winrt::UIElement(HWND)> CreateContent);

    winrt::Color GraphColor(std::size_t Index, bool Default = false);
    bool SaveGraphColor(std::size_t Index, winrt::Color Color);

    winrt::IRandomAccessStream OpenFileStream(
        LPCWSTR Path);

    bool TryFallbackAlert(
        winrt::MediaElement const& Player);

    void PlayAlert(
        winrt::MediaElement const& Player,
        const std::wstring& FileName,
        int Volume);

    std::wstring SelectFile(
        _In_ HWND ParentWindowHandle,
        LPCWSTR Description,
        LPCWSTR Patterns);
}
