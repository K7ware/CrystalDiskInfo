#include "pch.h"

#include "App.h"

#include <Mile.Xaml.h>

namespace winrt::DiskInfoModern::implementation
{
    App::App()
    {
        winrt::check_hresult(::MileXamlGlobalInitialize());
    }

    void App::Close()
    {
        this->Exit();
        ::MileXamlGlobalUninitialize();
    }
}
