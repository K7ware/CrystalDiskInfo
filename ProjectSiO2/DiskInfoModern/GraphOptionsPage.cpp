#include "pch.h"
#include "GraphOptionsPage.h"
#if __has_include("GraphOptionsPage.g.cpp")
#include "GraphOptionsPage.g.cpp"
#endif

#include "Settings.h"
#include <winrt/Windows.UI.Xaml.Automation.h>

namespace winrt
{
    using Windows::UI::Xaml::Automation::AutomationProperties;
}

namespace winrt::DiskInfoModern::implementation
{
    GraphOptionsPage::GraphOptionsPage(
        _In_opt_ HWND WindowHandle,
        SiO2::DiskInfo::DiskData const& Data) :
        m_WindowHandle(WindowHandle), m_Data(Data)
    {
    }

    void GraphOptionsPage::InitializeComponent()
    {
        GraphOptionsPageT::InitializeComponent();
        auto& Data = this->m_Data;
        this->LineSelector().Header(winrt::box_value(Data.Text(L"Customize", L"LINE_COLOR")));
        for (std::size_t i = 0; i <= Data.Count(); ++i)
        {
            this->m_Colors.push_back(SiO2::DiskInfo::GraphColor(i));
            this->LineSelector().Items().Append(winrt::box_value(
                i ? Data.DiskName(i - 1) : Data.Text(L"Dialog", L"LIST_THRESHOLD")));
        }
        this->LineSelector().SelectedIndex(Data.Count() ? 1 : 0);
        this->ImagePath().Header(winrt::box_value(Data.Text(L"Customize", L"BACKGROUND_IMAGE")));
        this->ImagePath().Text(SiO2::DiskInfo::ReadSetting(L"GraphImage"));
        winrt::AutomationProperties::SetName(this->BrowseButton(), Data.Text(L"Customize", L"SUPPORTED_IMAGE_FORMAT"));
        winrt::AutomationProperties::SetName(this->ClearButton(), Data.Text(L"Graph", L"RESET"));
        this->ResetButton().Content(winrt::box_value(Data.Text(L"Graph", L"RESET")));
        this->SaveButton().Content(winrt::box_value(Data.Text(L"Dialog", L"OK")));
    }

    void GraphOptionsPage::OnSelectLine(
        winrt::IInspectable const& sender,
        winrt::SelectionChangedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(e);
        if (this->m_Line >= 0) this->m_Colors[this->m_Line] = this->LineColor().Color();
        this->m_Line = this->LineSelector().SelectedIndex();
        if (this->m_Line >= 0) this->LineColor().Color(this->m_Colors[this->m_Line]);
    }

    void GraphOptionsPage::OnCommand(
        winrt::IInspectable const& sender,
        winrt::RoutedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(e);
        if (this->m_Line < 0) return;
        try
        {
            if (sender == this->BrowseButton())
            {
                auto Path = SiO2::DiskInfo::SelectFile(this->m_WindowHandle,
                    this->m_Data.Text(L"Customize", L"SUPPORTED_IMAGE_FORMAT").c_str(),
                    L"*.png;*.jpg;*.jpeg;*.bmp;*.gif");
                if (!Path.empty()) this->ImagePath().Text(Path);
            }
            else if (sender == this->ClearButton())
            {
                this->ImagePath().Text(L"");
            }
            else if (sender == this->ResetButton())
            {
                for (std::size_t i = 0; i < this->m_Colors.size(); ++i)
                {
                    this->m_Colors[i] = SiO2::DiskInfo::GraphColor(i, true);
                }
                this->LineColor().Color(this->m_Colors[this->m_Line]);
                this->ImagePath().Text(L"");
            }
            else if (sender == this->SaveButton())
            {
                this->m_Colors[this->m_Line] = this->LineColor().Color();
                for (std::size_t i = 0; i < this->m_Colors.size(); ++i)
                {
                    auto Color = this->m_Colors[i];
                    if (Color != SiO2::DiskInfo::GraphColor(i) && !SiO2::DiskInfo::SaveGraphColor(i, Color))
                    {
                        throw winrt::hresult_error(HRESULT_FROM_WIN32(ERROR_WRITE_FAULT));
                    }
                }
                if (!SiO2::DiskInfo::WriteSetting(L"Setting", L"GraphImage", this->ImagePath().Text().c_str()))
                {
                    throw winrt::hresult_error(HRESULT_FROM_WIN32(ERROR_WRITE_FAULT));
                }
                ::PostMessageW(this->m_WindowHandle, WM_CLOSE, 0, 0);
            }
        }
        catch (winrt::hresult_error const& Error)
        {
            this->ErrorText().Text(Error.message());
        }
    }
}
