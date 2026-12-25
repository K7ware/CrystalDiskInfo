#include "pch.h"
#include "Utils.h"

#include <Mile.Helpers.h>
#include <Mile.Helpers.CppBase.h>
#include <Mile.Xaml.h>

#include "DiskInfoDefaults.h"
#include "Settings.h"

#include <ShObjIdl.h>
#include <Shlwapi.h>
#include <shcore.h>
#include <algorithm>
#include <winrt/Windows.UI.Xaml.Automation.h>

namespace winrt
{
    using Windows::System::VirtualKey;
    using Windows::Foundation::IInspectable;
    using Windows::UI::Xaml::Automation::AutomationProperties;
    using Windows::UI::Xaml::Controls::ToggleMenuFlyoutItem;
    using Windows::UI::Xaml::RoutedEventArgs;
    using Windows::UI::Xaml::Input::KeyboardAccelerator;
    using Windows::UI::Xaml::Input::KeyboardAcceleratorInvokedEventArgs;
}

namespace SiO2::DiskInfo
{
    int ConfigureChoices(
        winrt::MenuFlyoutSubItem const& Menu,
        LPCWSTR Key,
        int Default,
        const std::vector<MenuChoice>& Choices,
        std::function<void(int)> Changed)
    {
        auto Items = Menu.Items();
        int Selected = ReadNumber(L"Setting", Key, Default, -1, INT_MAX);
        if (std::none_of(Choices.begin(), Choices.end(), [Selected](auto const& Choice)
            { return Choice.Value == Selected; })) Selected = Default;
        for (UINT i = 0; i < Choices.size(); ++i)
        {
            auto const& Choice = Choices[i];
            if (i == Items.Size())
            {
                winrt::ToggleMenuFlyoutItem Item;
                winrt::AutomationProperties::SetAutomationId(Item, std::format(L"{}{}", Key, Choice.Value));
                Item.Click([Weak = winrt::make_weak(Menu), Key, Value = Choice.Value, Changed](
                    winrt::IInspectable const& sender, winrt::RoutedEventArgs const&)
                {
                    auto Parent = Weak.get();
                    if (!Parent) return;
                    auto Clicked = sender.as<winrt::ToggleMenuFlyoutItem>();
                    if (!WriteSetting(L"Setting", Key, std::to_wstring(Value)))
                    {
                        Clicked.IsChecked(!Clicked.IsChecked());
                        return;
                    }
                    for (auto const& Entry : Parent.Items())
                    {
                        Entry.as<winrt::ToggleMenuFlyoutItem>().IsChecked(Entry == Clicked);
                    }
                    Changed(Value);
                });
                Items.Append(Item);
            }
            auto Item = Items.GetAt(i).as<winrt::ToggleMenuFlyoutItem>();
            Item.Text(Choice.Text);
            Item.IsChecked(Choice.Value == Selected);
        }
        return Selected;
    }

    void ApplyTheme(
        winrt::FrameworkElement const& Content,
        winrt::ElementTheme Theme)
    {
        // Mile.Xaml's dark mode preference opts into Auto, not forced Dark.
        // Only the main window changes the process-wide policy.
        if (Theme == winrt::ElementTheme::Default)
        {
            ::MileXamlSetPreferredDarkModeAttribute(TRUE);
        }
        else
        {
            ::MileSetPreferredAppMode(Theme == winrt::ElementTheme::Dark
                ? MILE_PREFERRED_APP_MODE_DARK : MILE_PREFERRED_APP_MODE_LIGHT);
        }
        Content.RequestedTheme(Theme);
    }

    HRESULT SetXamlWindowContent(
        _In_ HWND WindowHandle,
        winrt::UIElement const& Content)
    {
        auto Root = Content.as<winrt::FrameworkElement>();
        auto Theme = static_cast<winrt::ElementTheme>(ReadNumber(L"Setting", L"Theme", 0, 0, 2));
        if (::GetWindow(WindowHandle, GW_OWNER)) Root.RequestedTheme(Theme);
        else ApplyTheme(Root, Theme);

        // Mile.Xaml sets the initial caption from ActualTheme when attaching
        // the island. A menu change does not send WM_SETTINGCHANGE.
        Root.ActualThemeChanged([WindowHandle](winrt::FrameworkElement const& sender,
            winrt::IInspectable const&)
        {
            ::MileEnableImmersiveDarkModeForWindow(
                WindowHandle, sender.ActualTheme() == winrt::ElementTheme::Dark);
        });
        return ::MileXamlSetXamlContentForContentWindow(WindowHandle, winrt::get_abi(Content));
    }

    std::wstring GetProductName()
    {
        return std::format(L"CrystalDiskInfo {}.{}.{}",
            MILE_PROJECT_VERSION_MAJOR,
            MILE_PROJECT_VERSION_MINOR,
            MILE_PROJECT_VERSION_BUILD);
    }

    HWND CreateXamlWindow(
        _In_opt_ HWND ParentWindowHandle,
        _In_ DWORD ExtendedWindowStyle,
        _In_ DWORD WindowStyle)
    {
        return ::CreateWindowExW(
            ExtendedWindowStyle,
            L"Mile.Xaml.ContentWindow",
            nullptr,
            WindowStyle,
            CW_USEDEFAULT,
            0,
            CW_USEDEFAULT,
            0,
            ParentWindowHandle,
            nullptr,
            nullptr,
            nullptr);
    }

    SIZE GetWindowSize(
        _In_ HWND WindowHandle,
        _In_ int Width,
        _In_ int Height)
    {
        UINT Dpi = ::GetDpiForWindow(WindowHandle);
        RECT Bounds = { 0, 0,
            ::MulDiv(Width, Dpi, USER_DEFAULT_SCREEN_DPI),
            ::MulDiv(Height, Dpi, USER_DEFAULT_SCREEN_DPI) };
        ::AdjustWindowRectExForDpi(
            &Bounds,
            ::GetWindowLongW(WindowHandle, GWL_STYLE),
            FALSE,
            ::GetWindowLongW(WindowHandle, GWL_EXSTYLE),
            Dpi);
        return { Bounds.right - Bounds.left, Bounds.bottom - Bounds.top };
    }

    int ShowXamlWindow(
        _In_ HWND WindowHandle,
        _In_ int Width,
        _In_ int Height,
        _In_ int ShowCommand)
    {
        HWND Owner = ::GetWindow(WindowHandle, GW_OWNER);
        HMONITOR Monitor = ::MonitorFromWindow(
            Owner ? Owner : WindowHandle, MONITOR_DEFAULTTONEAREST);
        MONITORINFO Info = {};
        Info.cbSize = sizeof(Info);
        ::GetMonitorInfoW(Monitor, &Info);
        RECT Area = Info.rcWork;
        if (Owner)
        {
            ::GetWindowRect(Owner, &Area);
        }
        SIZE Size = GetWindowSize(WindowHandle, Width, Height);
        if (!Owner)
        {
            Size.cx = (std::min)(Size.cx, Area.right - Area.left);
            Size.cy = (std::min)(Size.cy, Area.bottom - Area.top);
        }
        auto Center = [](LONG Start, LONG End, LONG Size, LONG First, LONG Last)
        {
            return (std::max)(First, (std::min)(Start + (End - Start - Size) / 2, Last - Size));
        };
        ::SetWindowPos(
            WindowHandle,
            nullptr,
            Center(Area.left, Area.right, Size.cx, Info.rcWork.left, Info.rcWork.right),
            Center(Area.top, Area.bottom, Size.cy, Info.rcWork.top, Info.rcWork.bottom),
            Size.cx,
            Size.cy,
            SWP_NOZORDER | SWP_NOACTIVATE);
        ::ShowWindow(WindowHandle, ShowCommand);
        ::UpdateWindow(WindowHandle);
        return ::MileXamlContentWindowDefaultMessageLoop();
    }

    static HWND CreateXamlDialog(
        _In_ HWND ParentWindowHandle)
    {
        HWND WindowHandle = CreateXamlWindow(
            ParentWindowHandle,
            WS_EX_STATICEDGE | WS_EX_DLGMODALFRAME,
            WS_CAPTION | WS_SYSMENU);
        if (WindowHandle)
        {
            HMENU Menu = ::GetSystemMenu(WindowHandle, FALSE);
            if (Menu)
            {
                ::RemoveMenu(Menu, SC_RESTORE, MF_BYCOMMAND);
                ::RemoveMenu(Menu, SC_SIZE, MF_BYCOMMAND);
                ::RemoveMenu(Menu, SC_MINIMIZE, MF_BYCOMMAND);
                ::RemoveMenu(Menu, SC_MAXIMIZE, MF_BYCOMMAND);
            }
        }
        return WindowHandle;
    }

    winrt::IAsyncAction ShowXamlDialog(
        _In_ HWND ParentWindowHandle,
        winrt::hstring Title,
        int Width,
        int Height,
        std::function<winrt::UIElement(HWND)> CreateContent)
    {
        // Each top-level Mile.Xaml.ContentWindow posts WM_QUIT on destruction.
        // Give the owned dialog its own STA and keep pumping the owner's STA.
        winrt::apartment_context OwnerThread;
        HWND PreviousFocus = ::GetFocus();
        ::EnableWindow(ParentWindowHandle, FALSE);
        winrt::handle Thread(Mile::CreateThread([=]()
        {
            try
            {
                winrt::init_apartment(winrt::apartment_type::single_threaded);
                auto Apartment = Mile::ScopeExitTaskHandler([]()
                {
                    winrt::uninit_apartment();
                });
                winrt::check_hresult(::MileXamlThreadInitialize());
                auto Xaml = Mile::ScopeExitTaskHandler([]()
                {
                    ::MileXamlThreadUninitialize();
                });
                HWND WindowHandle = CreateXamlDialog(ParentWindowHandle);
                if (!WindowHandle) return;
                ::SetWindowTextW(WindowHandle, Title.c_str());
                auto Cleanup = Mile::ScopeExitTaskHandler([WindowHandle]()
                {
                    if (::IsWindow(WindowHandle)) ::DestroyWindow(WindowHandle);
                });
                auto Content = CreateContent(WindowHandle);
                winrt::KeyboardAccelerator Escape;
                Escape.Key(winrt::VirtualKey::Escape);
                Escape.Invoked([WindowHandle](winrt::KeyboardAccelerator const&,
                    winrt::KeyboardAcceleratorInvokedEventArgs const& e)
                {
                    e.Handled(true);
                    ::PostMessageW(WindowHandle, WM_CLOSE, 0, 0);
                });
                Content.KeyboardAccelerators().Append(Escape);
                winrt::check_hresult(SetXamlWindowContent(WindowHandle, Content));
                ShowXamlWindow(WindowHandle, Width, Height, SW_SHOW);
            }
            catch (winrt::hresult_error const& Error)
            {
                ::OutputDebugStringW(Error.message().c_str());
            }
        }));
        if (Thread)
        {
            co_await winrt::resume_on_signal(Thread.get());
            co_await OwnerThread;
        }
        if (::IsWindow(ParentWindowHandle))
        {
            ::EnableWindow(ParentWindowHandle, TRUE);
            ::SetForegroundWindow(ParentWindowHandle);
            if (::IsChild(ParentWindowHandle, PreviousFocus)) ::SetFocus(PreviousFocus);
        }
    }

    winrt::Color GraphColor(std::size_t Index, bool Default)
    {
        // Modern stores the threshold in slot zero and colors as 0xRRGGBB.
        COLORREF Color = Index == 0 ? GraphThresholdColor :
            Index <= std::size(GraphLineColors) ? GraphLineColors[Index - 1] : 0;
        int Rgb = (GetRValue(Color) << 16) | (GetGValue(Color) << 8) | GetBValue(Color);
        if (!Default)
        {
            Rgb = ReadNumber(L"Setting", std::format(L"GraphColor{}", Index).c_str(),
                Rgb, 0, 0xFFFFFF);
        }
        return { 255, static_cast<BYTE>(Rgb >> 16), static_cast<BYTE>(Rgb >> 8), static_cast<BYTE>(Rgb) };
    }

    bool SaveGraphColor(std::size_t Index, winrt::Color Color)
    {
        int Rgb = (Color.R << 16) | (Color.G << 8) | Color.B;
        return WriteSetting(L"Setting", std::format(L"GraphColor{}", Index).c_str(), std::to_wstring(Rgb));
    }

    winrt::IRandomAccessStream OpenFileStream(
        LPCWSTR Path)
    {
        winrt::com_ptr<IStream> Stream;
        winrt::check_hresult(::SHCreateStreamOnFileEx(Path,
            STGM_READ | STGM_SHARE_DENY_WRITE, 0, FALSE, nullptr, Stream.put()));
        winrt::IRandomAccessStream Source{ nullptr };
        winrt::check_hresult(::CreateRandomAccessStreamOverStream(Stream.get(), BSOS_DEFAULT,
            winrt::guid_of<winrt::IRandomAccessStream>(), winrt::put_abi(Source)));
        return Source;
    }

    bool TryFallbackAlert(winrt::MediaElement const& Player)
    {
        // The Windows Ogg container extension is optional. Only substitute a
        // system notification for the built-in sound, never for a user's file.
        if (!Player.Tag()) return false;
        Player.Tag(nullptr);
        WCHAR Directory[MAX_PATH] = {};
        if (!::GetWindowsDirectoryW(Directory, ARRAYSIZE(Directory))) return false;
        auto Path = std::filesystem::path(Directory) / L"Media" / L"notify.wav";
        try
        {
            Player.SetSource(OpenFileStream(Path.c_str()), L"audio/wav");
            Player.Play();
            return true;
        }
        catch (winrt::hresult_error const&)
        {
            return false;
        }
    }

    void PlayAlert(
        winrt::MediaElement const& Player,
        const std::wstring& FileName,
        int Volume)
    {
        auto Path = FileName.empty()
            ? ApplicationDirectory() / L"CdiResource" / L"001soundkenjin.opus"
            : std::filesystem::path(FileName);
        auto Extension = Path.extension();
        LPCWSTR Type = L"audio/ogg";
        if (!_wcsicmp(Extension.c_str(), L".wav")) Type = L"audio/wav";
        else if (!_wcsicmp(Extension.c_str(), L".mp3")) Type = L"audio/mpeg";
        else if (_wcsicmp(Extension.c_str(), L".opus")) throw winrt::hresult_invalid_argument();

        Player.Tag(FileName.empty() ? winrt::box_value(true) : nullptr);
        Player.Volume(Volume / 100.0);
        try
        {
            Player.SetSource(OpenFileStream(Path.c_str()), Type);
            Player.Play();
        }
        catch (winrt::hresult_error const&)
        {
            if (!TryFallbackAlert(Player)) throw;
        }
    }

    std::wstring SelectFile(
        _In_ HWND ParentWindowHandle,
        LPCWSTR Description,
        LPCWSTR Patterns)
    {
        auto Dialog = winrt::create_instance<IFileOpenDialog>(CLSID_FileOpenDialog);
        COMDLG_FILTERSPEC Filter = { Description, Patterns };
        winrt::check_hresult(Dialog->SetFileTypes(1, &Filter));
        winrt::check_hresult(Dialog->SetOptions(FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST |
            FOS_PATHMUSTEXIST | FOS_NOCHANGEDIR | FOS_DONTADDTORECENT));
        HRESULT Result = Dialog->Show(ParentWindowHandle);
        if (Result == HRESULT_FROM_WIN32(ERROR_CANCELLED)) return {};
        winrt::check_hresult(Result);
        winrt::com_ptr<IShellItem> Item;
        winrt::check_hresult(Dialog->GetResult(Item.put()));
        PWSTR Path = nullptr;
        winrt::check_hresult(Item->GetDisplayName(SIGDN_FILESYSPATH, &Path));
        auto Free = Mile::ScopeExitTaskHandler([Path]() { ::CoTaskMemFree(Path); });
        return Path;
    }
}
