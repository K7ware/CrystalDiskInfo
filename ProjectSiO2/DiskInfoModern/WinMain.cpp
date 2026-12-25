#include "pch.h"

#include "App.h"
#include "MainPage.h"
#include "Utils.h"

#include <CommCtrl.h>

namespace SiO2::DiskInfo
{
    static LRESULT CALLBACK WindowSubclass(
        _In_ HWND WindowHandle,
        _In_ UINT Message,
        _In_ WPARAM wParam,
        _In_ LPARAM lParam,
        _In_ UINT_PTR,
        _In_ DWORD_PTR Context)
    {
        auto Page = reinterpret_cast<winrt::DiskInfoModern::implementation::MainPage*>(Context);
        if (Page->HandleMessage(Message, wParam, lParam)) return 0;
        if (Message == WM_GETMINMAXINFO)
        {
            auto Client = Page->ClientSize(true);
            auto Size = GetWindowSize(WindowHandle, Client.cx, Client.cy);
            auto Info = reinterpret_cast<MINMAXINFO*>(lParam);
            Info->ptMinTrackSize = { Size.cx, Size.cy };
            return 0;
        }
        return ::DefSubclassProc(WindowHandle, Message, wParam, lParam);
    }
}

int WINAPI wWinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR lpCmdLine,
    _In_ int nShowCmd)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    bool Startup = ::_wcsicmp(lpCmdLine, L"/Startup") == 0;
    if (Startup)
    {
        int Seconds = SiO2::DiskInfo::ReadNumber(L"Setting", L"StartupWaitTime",
            SiO2::DiskInfo::DefaultStartupWait, 0, 240);
        ::Sleep(Seconds * 1000);
    }

    winrt::init_apartment(winrt::apartment_type::single_threaded);

    auto App = winrt::make_self<winrt::DiskInfoModern::implementation::App>();
    HWND WindowHandle = SiO2::DiskInfo::CreateXamlWindow(
        nullptr,
        0,
        WS_OVERLAPPEDWINDOW);
    if (!WindowHandle)
    {
        App->Close();
        return -1;
    }

    auto Title = std::format(L"{} {} {}",
        SiO2::DiskInfo::GetProductName(),
        SiO2::DiskInfo::Architecture,
        SiO2::DiskInfo::PrototypeLabel);
    ::SetWindowTextW(WindowHandle, Title.c_str());
    HICON Icon = ::LoadIconW(hInstance, MAKEINTRESOURCEW(1));
    ::SendMessageW(WindowHandle, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(Icon));

    using Page = winrt::DiskInfoModern::implementation::MainPage;
    auto Content = winrt::make<Page>();
    if (FAILED(SiO2::DiskInfo::SetXamlWindowContent(WindowHandle, Content)))
    {
        ::DestroyWindow(WindowHandle);
        App->Close();
        return -1;
    }
    auto Instance = winrt::get_self<Page>(Content);
    winrt::check_bool(::SetWindowSubclass(WindowHandle, SiO2::DiskInfo::WindowSubclass,
        1, reinterpret_cast<DWORD_PTR>(Instance)));
    Instance->Start(WindowHandle);
    if (Startup && SiO2::DiskInfo::ReadFlag(SiO2::DiskInfo::Flags::Resident))
    {
        ::PostMessageW(WindowHandle, WM_SYSCOMMAND, SC_MINIMIZE, 0);
    }
    auto Client = Instance->ClientSize();
    int Result = SiO2::DiskInfo::ShowXamlWindow(WindowHandle, Client.cx, Client.cy, nShowCmd);
    Content = nullptr;
    App->Close();
    return Result;
}
