#include "pch.h"
#include "FontPage.h"
#if __has_include("FontPage.g.cpp")
#include "FontPage.g.cpp"
#endif

namespace winrt
{
    using Windows::UI::Xaml::Media::FontFamily;
}

namespace winrt::DiskInfoModern::implementation
{
    FontPage::FontPage(
        _In_opt_ HWND WindowHandle,
        SiO2::DiskInfo::DiskData const& Data) :
        m_WindowHandle(WindowHandle), m_Data(Data)
    {
    }

    void FontPage::InitializeComponent()
    {
        FontPageT::InitializeComponent();
        auto Text = [this](LPCWSTR Key)
        {
            return winrt::box_value(this->m_Data.Text(L"Dialog", Key));
        };
        this->FontFace().Header(Text(L"FONT_FACE"));
        this->FontScale().Header(Text(L"FONT_SCALE"));
        this->DefaultButton().Content(Text(L"DEFAULT"));
        this->SaveButton().Content(Text(L"OK"));
        this->SampleText().Text(this->m_Data.Text(L"Dialog", L"HEALTH_STATUS") +
            L"  ·  " + this->m_Data.Text(L"DiskStatus", L"GOOD") + L"  98 %   /   32 °C");
        auto Font = SiO2::DiskInfo::FontSettings::Load();
        int Selected = 0;
        auto Faces = this->FontFace().Items();
        Faces.Append(Text(L"DEFAULT"));
        for (auto const& Name : SiO2::DiskInfo::EnumerateFonts())
        {
            if (Name == Font.Face) Selected = static_cast<int>(Faces.Size());
            Faces.Append(winrt::box_value(Name));
        }
        for (int Scale = 50; Scale <= 150; Scale += 10)
        {
            this->FontScale().Items().Append(winrt::box_value(std::to_wstring(Scale)));
        }
        this->FontFace().SelectedIndex(Selected);
        this->FontScale().SelectedIndex((Font.Scale - 50) / 10);
    }

    void FontPage::OnSelectionChanged(
        winrt::IInspectable const& sender,
        winrt::SelectionChangedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(e);
        if (this->FontFace().SelectedIndex() < 0 || this->FontScale().SelectedIndex() < 0) return;
        auto& Font = this->m_Font;
        Font.Face = this->FontFace().SelectedIndex() == 0 ? L"" :
            winrt::unbox_value<winrt::hstring>(this->FontFace().SelectedItem()).c_str();
        Font.Scale = 50 + this->FontScale().SelectedIndex() * 10;
        auto Family = Font.Face.empty() ? this->FontFamily() : winrt::FontFamily(Font.Face);
        this->SampleTitle().FontFamily(Family);
        this->SampleText().FontFamily(Family);
        this->SampleTitle().FontSize(20.0 * Font.Scale / 100);
        this->SampleText().FontSize(14.0 * Font.Scale / 100);
    }

    void FontPage::OnCommand(
        winrt::IInspectable const& sender,
        winrt::RoutedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(e);
        if (sender == this->DefaultButton())
        {
            this->FontFace().SelectedIndex(0);
            this->FontScale().SelectedIndex(5);
        }
        else if (this->m_Font.Save())
        {
            ::PostMessageW(this->m_WindowHandle, WM_CLOSE, 0, 0);
        }
        else
        {
            this->ErrorText().Text(winrt::hresult_error(HRESULT_FROM_WIN32(ERROR_WRITE_FAULT)).message());
        }
    }
}
