#include "pch.h"
#include "MainPage.h"
#if __has_include("MainPage.g.cpp")
#include "MainPage.g.cpp"
#endif

#include "AboutPage.h"
#include "AlarmPage.h"
#include "FontPage.h"
#include "GraphPage.h"
#include "PowerPage.h"
#include "SoundPage.h"
#include "Utils.h"

#include <winrt/Windows.UI.Xaml.Automation.h>

namespace winrt
{
    using Windows::ApplicationModel::DataTransfer::Clipboard;
    using Windows::ApplicationModel::DataTransfer::DataPackage;
    using Windows::System::VirtualKey;
    using Windows::UI::Xaml::Automation::AutomationProperties;
    using Windows::UI::Xaml::Controls::Border;
    using Windows::UI::Xaml::Controls::Button;
    using Windows::UI::Xaml::Controls::TextBlock;
    using Windows::UI::Xaml::Controls::ToggleMenuFlyoutItem;
    using Windows::UI::Xaml::Controls::ToolTipService;
    using Windows::UI::Xaml::DataTemplate;
    using Windows::UI::Xaml::ExceptionRoutedEventArgs;
    using Windows::UI::Xaml::GridLengthHelper;
    using Windows::UI::Xaml::Media::Brush;
    using Windows::UI::Xaml::Media::FontFamily;
    using Windows::UI::Xaml::Shapes::Ellipse;
    using Windows::UI::Xaml::TextAlignment;
    using Windows::UI::Xaml::Visibility;
}

namespace winrt::DiskInfoModern::implementation
{
    void MainPage::InitializeComponent()
    {
        MainPageT::InitializeComponent();
    }

    void MainPage::Start(
        _In_ HWND WindowHandle)
    {
        this->m_WindowHandle = WindowHandle;
        this->m_Font = SiO2::DiskInfo::FontSettings::Load();
        this->InitializeMenus();
        this->AlertPlayer().MediaFailed([](winrt::IInspectable const& sender,
            winrt::ExceptionRoutedEventArgs const& e)
        {
            if (!SiO2::DiskInfo::TryFallbackAlert(sender.as<winrt::MediaElement>()))
            {
                ::OutputDebugStringW(e.ErrorMessage().c_str());
            }
        });
        this->UpdateLanguage();
        this->UpdateDrives();
        this->ReadDisks(true);
    }

    void MainPage::UpdateLanguage()
    {
        auto Menu = [this](LPCWSTR Key)
        {
            return winrt::hstring(this->m_Data.MenuText(Key));
        };
        this->FileMenu().Title(Menu(L"FILE"));
        this->EditMenu().Title(Menu(L"EDIT"));
        this->FunctionMenu().Title(Menu(L"FUNCTION"));
        this->ThemeMenu().Title(Menu(L"THEME"));
        this->DiskMenu().Title(Menu(L"DISK"));
        this->HelpMenu().Title(Menu(L"HELP"));
        this->LanguageMenu().Title(Menu(L"LANGUAGE"));
        this->SaveTextItem().Text(Menu(L"SAVE_TEXT"));
        this->SaveImageItem().Text(Menu(L"SAVE_IMAGE"));
        this->ExitItem().Text(Menu(L"EXIT"));
        this->CopyItem().Text(Menu(L"COPY"));
        this->CopyOptionsMenu().Text(Menu(L"COPY_OPTION"));
        this->AsciiItem().Text(Menu(L"ASCII_VIEW"));
        this->RefreshMenu().Text(Menu(L"AUTO_REFRESH"));
        this->TargetMenu().Text(Menu(L"AUTO_REFRESH_TARGET"));
        this->TargetAllItem().Text(Menu(L"AUTO_REFRESH_TARGET_ALL_DISK"));
        this->TargetNoneItem().Text(Menu(L"AUTO_REFRESH_UNTARGET_ALL_DISK"));
        this->RefreshItem().Text(Menu(L"REFRESH"));
        this->RescanItem().Text(Menu(L"RESCAN"));
        this->GraphItem().Text(Menu(L"GRAPH"));
        this->HideSerialItem().Text(Menu(L"HIDE_SERIAL_NUMBER"));
        this->ResidentItem().Text(Menu(L"RESIDENT"));
        this->StartupItem().Text(Menu(L"STARTUP"));
        this->AlertMenu().Text(Menu(L"ALERT_FEATURES"));
        this->MailItem().Text(Menu(L"ALERT_MAIL"));
        this->MailSettingsItem().Text(Menu(L"MAIL_SETTINGS"));
        this->EventItem().Text(Menu(L"EVENT_LOG"));
        this->AdvancedMenu().Text(Menu(L"ADVANCED_FEATURE"));
        this->AutoPowerItem().Text(Menu(L"AUTO_AAM_APM_ADAPTION"));
        this->TemperatureMenu().Text(Menu(L"TEMPERATURE_TYPE"));
        this->DetectionMenu().Text(Menu(L"AUTO_DTECTION"));
        this->RawMenu().Text(this->m_Data.Text(L"Dialog", L"LIST_RAW_VALUES"));
        this->WaitMenu().Text(Menu(L"WAIT_TIME_AT_STARTUP"));
        this->ResidentMenu().Text(Menu(L"RESIDENT_STYLE"));
        this->SortMenu().Text(Menu(L"DRIVE_SORT_METHOD"));
        this->DriveCountMenu().Text(Menu(L"DRIVE_MENU_NUMBER"));
        this->SearchItem().Text(Menu(L"ADVANCED_DISK_SEARCH"));
        this->GadgetItem().Text(Menu(L"GADGET_SUPPORT"));
        this->HideSmartItem().Text(Menu(L"HIDE_SMART_INFO"));
        this->HideNoSmartItem().Text(Menu(L"HIDE_NO_SMART_DISK"));
        this->HideRaidItem().Text(Menu(L"HIDE_RAID_VOLUME"));
        this->WorkaroundMenu().Text(Menu(L"WORKAROUND"));
        this->IgnoreC4Item().Text(L"[Ignore] (C4) " + this->m_Data.SmartText(L"Smart", L"C4"));
        this->DiskManagementItem().Text(Menu(L"OPEN_DISK_MANAGEMENT"));
        this->DeviceManagerItem().Text(Menu(L"OPEN_DEVICE_MANAGER"));
        this->ZoomMenu().Text(Menu(L"ZOOM"));
        this->AppearanceMenu().Text(Menu(L"THEME"));
        this->HelpItem().Text(Menu(L"HELP_WEB"));
        this->WikipediaItem().Text(Menu(L"HELP_ABOUT_SMART"));
        this->SmartEnglishItem().Text(Menu(L"SMART_IN_ENGLISH"));
        this->HealthItem().Text(Menu(L"HEALTH_STATUS_SETTING"));
        this->TemperatureItem().Text(this->m_Data.Text(L"Alarm", L"ALARM_TEMPERATURE"));
        this->PowerItem().Text(Menu(L"AAM_APM_CONTROL"));
        this->SoundItem().Text(Menu(L"SOUND_SETTINGS"));
        this->AlertItem().Text(Menu(L"ALERT_SOUND"));
        this->FontItem().Text(Menu(L"FONT_SETTING"));
        this->GreenItem().Text(Menu(L"GREEN_MODE"));
        winrt::AutomationProperties::SetName(this->HealthButton(), this->HealthItem().Text());
        winrt::AutomationProperties::SetName(this->TemperatureButton(), this->TemperatureItem().Text());
        winrt::ToolTipService::SetToolTip(this->HealthButton(), winrt::box_value(this->HealthItem().Text()));
        winrt::ToolTipService::SetToolTip(this->TemperatureButton(), winrt::box_value(this->TemperatureItem().Text()));
        this->AboutItem().Text(Menu(L"HELP_ABOUT"));
        this->HealthLabel().Text(this->m_Data.Text(L"Dialog", L"HEALTH_STATUS"));
        this->TemperatureLabel().Text(this->m_Data.Text(L"Dialog", L"TEMPERATURE"));
        winrt::AutomationProperties::SetName(this->RefreshButton(), this->RefreshItem().Text());
        winrt::ToolTipService::SetToolTip(this->RefreshButton(),
            winrt::box_value(this->RefreshItem().Text() + L" (F5)"));
        for (auto const& Group : { this->LanguageFirst(), this->LanguageLast() })
        {
            for (auto const& Entry : Group.Items())
            {
                auto Item = Entry.as<winrt::ToggleMenuFlyoutItem>();
                Item.IsChecked(Item.Text() == this->m_Data.Language);
            }
        }
        this->UpdateChoices();
    }

    winrt::fire_and_forget MainPage::ReadDisks(
        bool Rescan,
        bool Automatic)
    {
        if (this->m_Reading || this->m_DialogOpen || this->m_Exiting) co_return;
        auto Selected = Rescan ? this->m_Data.Key(this->m_Selected) : std::wstring();
        this->m_Reading = true;
        this->HealthButton().IsEnabled(false);
        this->TemperatureButton().IsEnabled(false);
        if (Rescan) this->Model().Text(this->m_Data.Text(L"Message", L"DETECT_DISK"));
        this->RefreshButton().IsEnabled(false);
        this->FunctionMenu().IsEnabled(false);
        this->ThemeMenu().IsEnabled(false);
        this->LanguageMenu().IsEnabled(false);
        this->DiskMenu().IsEnabled(false);
        this->EditMenu().IsEnabled(false);
        this->SaveTextItem().IsEnabled(false);
        this->SaveImageItem().IsEnabled(false);
        this->DriveBar().IsHitTestVisible(false);

        // Only the worker touches CAtaSmart until it hands the result back.
        auto Weak = this->get_weak();
        auto Dispatcher = this->Dispatcher();
        auto Data = this->m_Data;
        co_await winrt::resume_background();
        bool Failed = false;
        std::vector<SiO2::DiskInfo::DiskAlert> Alerts;
        try
        {
            Alerts = Data.Read(Rescan, Automatic);
        }
        catch (...)
        {
            Failed = true;
        }
        try
        {
            co_await winrt::resume_foreground(Dispatcher);
        }
        catch (winrt::hresult_error const&)
        {
            // The window was closed during detection.
            co_return;
        }
        if (auto Page = Weak.get(); Page && !Page->m_Exiting)
        {
            Page->m_Data = std::move(Data);
            if (!Selected.empty())
            {
                for (std::size_t i = 0; i < Page->m_Data.Count(); ++i)
                {
                    if (Page->m_Data.Key(i) == Selected)
                    {
                        Page->m_Selected = i;
                        break;
                    }
                }
            }
            Page->m_Reading = false;
            Page->EditMenu().IsEnabled(true);
            Page->SaveImageItem().IsEnabled(true);
            Page->RefreshButton().IsEnabled(true);
            Page->FunctionMenu().IsEnabled(true);
            Page->ThemeMenu().IsEnabled(true);
            Page->LanguageMenu().IsEnabled(true);
            Page->DriveBar().IsHitTestVisible(true);
            Page->UpdateDrives();
            if (Failed)
            {
                Page->Model().Text(L"Disk detection failed");
            }
            for (auto const& Alert : Alerts)
            {
                if (!Alert.Id || !SiO2::DiskInfo::Notify(Alert, Page->EventItem().IsChecked(),
                    Page->MailItem().IsChecked(), Page->m_WindowHandle))
                {
                    Page->ShowError(Alert.Title + L": " + Alert.Message);
                }
            }
            if (!Alerts.empty() && Page->AlertItem().IsChecked())
            {
                try
                {
                    SiO2::DiskInfo::PlayAlert(Page->AlertPlayer(),
                        SiO2::DiskInfo::ReadSetting(L"AlertSoundPath"),
                        SiO2::DiskInfo::ReadNumber(L"Setting", L"AlertSoundVolume", 80, 0, 100));
                }
                catch (winrt::hresult_error const& Error)
                {
                    ::OutputDebugStringW(Error.message().c_str());
                }
            }
        }
    }

    void MainPage::ApplyFont(
        winrt::TextBlock const& Text,
        double Size)
    {
        auto& Font = this->m_Font;
        Text.FontFamily(Font.Face.empty() ? this->FontFamily() : winrt::FontFamily(Font.Face));
        Text.FontSize(Size * Font.Scale / 100);
    }

    void MainPage::UpdateDrives()
    {
        auto Template = this->Resources().Lookup(
            winrt::box_value(L"DiskButton")).as<winrt::DataTemplate>();
        auto Buttons = this->DriveBar().Children();
        auto Items = this->DiskMenu().Items();
        // MenuBarItem mirrors individual vector changes in its internal flyout.
        // Clear() resets the vector but can leave the old flyout entries alive.
        while (Items.Size() > this->m_Data.Count())
        {
            Items.RemoveAtEnd();
            Buttons.RemoveAtEnd();
        }
        for (UINT i = 0; i < this->m_Data.Count(); ++i)
        {
            auto Disk = this->m_Data.Summary(i);
            if (i == Items.Size())
            {
                auto Select = [Weak = this->get_weak(), i](
                    winrt::IInspectable const&, winrt::RoutedEventArgs const&)
                {
                    if (auto Page = Weak.get(); Page && !Page->m_Reading && i < Page->m_Data.Count())
                    {
                        Page->SelectDisk(i);
                    }
                };
                auto Button = Template.LoadContent().as<winrt::Button>();
                Button.Click(Select);
                Buttons.Append(Button);
                winrt::ToggleMenuFlyoutItem Item;
                Item.Click(Select);
                Items.Append(Item);
            }
            auto Button = Buttons.GetAt(i).as<winrt::Button>();
            auto Brush = this->Resources().Lookup(winrt::box_value(
                winrt::hstring(Disk.HealthColor))).as<winrt::Brush>();
            Button.FindName(L"Dot").as<winrt::Ellipse>().Fill(Brush);
            Button.FindName(L"Selection").as<winrt::Border>().Background(Brush);
            auto Drive = Button.FindName(L"Drive").as<winrt::TextBlock>();
            auto Summary = Button.FindName(L"Summary").as<winrt::TextBlock>();
            this->ApplyFont(Drive);
            this->ApplyFont(Summary, 12);
            Drive.Text(Disk.Drives.empty() ? Disk.Title : Disk.Drives);
            Summary.Text(Disk.Health + L"  ·  " + Disk.Temperature);
            winrt::AutomationProperties::SetName(Button, Disk.Title + L"  " + Disk.Drives);
            winrt::ToolTipService::SetToolTip(
                Button, winrt::box_value(winrt::hstring(Disk.Title)));
            auto Item = Items.GetAt(i).as<winrt::ToggleMenuFlyoutItem>();
            Item.Text(Disk.Drives.empty() ? this->m_Data.DiskName(i) : Disk.Title + L"  " + Disk.Drives);
        }
        bool HasDisk = this->m_Data.Count() != 0;
        this->SaveTextItem().IsEnabled(HasDisk);
        this->TargetMenu().IsEnabled(HasDisk);
        this->UpdateTargets();
        if (this->GadgetItem().IsChecked() && !this->m_Gadget.Update(this->m_Data))
        {
            this->m_Gadget.Close();
            this->GadgetItem().IsChecked(false);
            this->ShowError(this->m_Data.MenuText(L"GADGET_SUPPORT"));
        }
        this->DiskMenu().IsEnabled(HasDisk);
        this->CopyItem().IsEnabled(HasDisk);
        this->PowerItem().IsEnabled(HasDisk);
        this->GraphItem().IsEnabled(HasDisk);
        this->HealthItem().IsEnabled(HasDisk);
        this->TemperatureItem().IsEnabled(HasDisk);
        this->HealthButton().IsEnabled(HasDisk);
        this->TemperatureButton().IsEnabled(HasDisk);
        this->ApplyFont(this->Model(), 20);
        this->ApplyFont(this->HealthLabel());
        this->ApplyFont(this->Health(), 20);
        this->ApplyFont(this->Life());
        this->ApplyFont(this->TemperatureLabel());
        this->ApplyFont(this->Temperature(), 24);
        this->SelectDisk(this->m_Selected < this->m_Data.Count()
            ? this->m_Selected : 0);
    }

    void MainPage::ShowFields(
        winrt::StackPanel const& Panel,
        std::span<const SiO2::DiskInfo::DiskField> Fields)
    {
        auto Template = this->Resources().Lookup(
            winrt::box_value(L"DiskField")).as<winrt::DataTemplate>();
        Panel.Children().Clear();
        for (auto const& Field : Fields)
        {
            auto Row = Template.LoadContent().as<winrt::Grid>();
            auto Label = Row.FindName(L"Label").as<winrt::TextBlock>();
            auto Value = Row.FindName(L"Value").as<winrt::TextBlock>();
            if (Panel == this->Counters())
            {
                Row.ColumnDefinitions().GetAt(0).Width(
                    winrt::GridLengthHelper::FromPixels(126));
                Value.TextAlignment(winrt::TextAlignment::Right);
            }
            this->ApplyFont(Label);
            this->ApplyFont(Value);
            Label.Text(Field.Label);
            Value.Text(Field.Value.empty() ? L"—" : Field.Value);
            winrt::ToolTipService::SetToolTip(Label, winrt::box_value(Label.Text()));
            winrt::ToolTipService::SetToolTip(Value, winrt::box_value(Value.Text()));
            Panel.Children().Append(Row);
        }
    }

    winrt::Grid MainPage::CreateRow(
        SiO2::DiskInfo::SmartRow const& Row,
        SiO2::DiskInfo::SmartRow const& Header)
    {
        auto Template = this->Resources().Lookup(
            winrt::box_value(L"SmartRow")).as<winrt::DataTemplate>();
        auto Grid = Template.LoadContent().as<winrt::Grid>();
        if (this->m_Data.RawFormat)
        {
            Grid.ColumnDefinitions().GetAt(6).Width(winrt::GridLengthHelper::FromPixels(
                this->m_Data.RawFormat == 3 ? 226 : 184));
        }
        auto Dot = Grid.FindName(L"Dot").as<winrt::Ellipse>();
        if (Row.Color.empty())
        {
            Grid.Height(38);
            Dot.Visibility(winrt::Visibility::Collapsed);
        }
        else
        {
            Dot.Fill(this->Resources().Lookup(
                winrt::box_value(winrt::hstring(Row.Color))).as<winrt::Brush>());
        }
        constexpr LPCWSTR Names[] = {
            L"Id", L"Name", L"Current", L"Worst", L"Threshold", L"Raw" };
        for (UINT i = 0; i < ARRAYSIZE(Names); ++i)
        {
            if (Header.Cells[i].empty())
            {
                Grid.ColumnDefinitions().GetAt(i + 1).Width(
                    winrt::GridLengthHelper::FromPixels(0));
            }
            auto Cell = Grid.FindName(Names[i]).as<winrt::TextBlock>();
            this->ApplyFont(Cell);
            Cell.Text(Row.Cells[i]);
            if (i == 1 || i == 5)
            {
                winrt::ToolTipService::SetToolTip(Cell, winrt::box_value(Cell.Text()));
            }
        }
        return Grid;
    }

    void MainPage::SelectDisk(
        std::size_t Index)
    {
        this->m_Selected = Index;
        auto Buttons = this->DriveBar().Children();
        auto First = Index / this->m_DriveCount * this->m_DriveCount;
        auto End = First + this->m_DriveCount;
        this->PreviousButton().Visibility(First ? winrt::Visibility::Visible : winrt::Visibility::Collapsed);
        this->NextButton().Visibility(End < Buttons.Size() ? winrt::Visibility::Visible : winrt::Visibility::Collapsed);
        for (UINT i = 0; i < Buttons.Size(); ++i)
        {
            auto Button = Buttons.GetAt(i).as<winrt::Button>();
            Button.Visibility(i >= First && i < End ? winrt::Visibility::Visible : winrt::Visibility::Collapsed);
            Button.FindName(L"Selection").as<winrt::Border>().Visibility(
                i == Index ? winrt::Visibility::Visible : winrt::Visibility::Collapsed);
            auto Item = this->DiskMenu().Items().GetAt(i);
            Item.as<winrt::ToggleMenuFlyoutItem>().IsChecked(i == Index);
            if (i == Index) Button.StartBringIntoView();
        }
        auto Disk = this->m_Data.Summary(Index);
        this->Model().Text(Disk.Title);
        this->Health().Text(Disk.Health);
        this->Life().Text(Disk.Life);
        this->Life().Visibility(Disk.Life.empty()
            ? winrt::Visibility::Collapsed : winrt::Visibility::Visible);
        this->Temperature().Text(Disk.Temperature);
        this->HealthPanel().Background(this->Resources().Lookup(
            winrt::box_value(winrt::hstring(Disk.HealthColor))).as<winrt::Brush>());
        this->TemperaturePanel().Background(this->Resources().Lookup(
            winrt::box_value(winrt::hstring(Disk.TemperatureColor))).as<winrt::Brush>());

        auto Details = this->m_Data.Details(Index);
        this->ShowFields(this->Identity(), Details.Identity);
        this->ShowFields(this->Counters(), Details.Counters);
        this->ShowFields(this->Capabilities(), Details.Capabilities);
        this->SmartHeader().Content(nullptr);
        if (this->m_Data.Count())
        {
            this->SmartHeader().Content(this->CreateRow(Details.Header, Details.Header));
        }
        this->SmartTable().Items().Clear();
        for (auto const& Row : Details.Attributes)
        {
            this->SmartTable().Items().Append(this->CreateRow(Row, Details.Header));
        }
    }

    void MainPage::CopyDisk()
    {
        if (!this->m_Data.Count()) return;
        try
        {
            winrt::DataPackage Package;
            Package.SetText(this->m_Data.Report());
            winrt::Clipboard::SetContent(Package);
            winrt::Clipboard::Flush();
        }
        catch (winrt::hresult_error const& Error)
        {
            this->ShowError(Error.message().c_str());
        }
    }

    winrt::fire_and_forget MainPage::OpenDialog(
        winrt::IInspectable sender)
    {
        if (this->m_DialogOpen) co_return;
        auto Strong = this->get_strong();
        auto Data = this->m_Data;
        auto Selected = this->m_Selected;
        bool Temperature = sender == this->TemperatureItem() || sender == this->TemperatureButton();
        bool Health = sender == this->HealthItem() || sender == this->HealthButton();
        bool Power = sender == this->PowerItem();
        bool Font = sender == this->FontItem();
        bool Graph = sender == this->GraphItem();
        if ((Health || Temperature || Power || Graph) && Selected >= Data.Count()) co_return;

        // Never pass the owner's XAML objects to the dialog STA.
        winrt::hstring Title;
        int Width = 516;
        int Height = 244;
        std::function<winrt::UIElement(HWND)> CreateContent;
        if (Health || Temperature)
        {
            Title = Temperature ? this->TemperatureItem().Text() :
                winrt::hstring(Data.Text(L"WindowTitle", L"HEALTH_STATUS_SETTING"));
            Height = Temperature ? 244 : 510;
            CreateContent = [Data, Selected, Temperature](HWND WindowHandle)
            {
                return winrt::make<AlarmPage>(WindowHandle, Data, Selected, Temperature);
            };
        }
        else if (Graph)
        {
            Title = Data.Text(L"WindowTitle", L"GRAPH");
            Width = 800;
            Height = 568;
            CreateContent = [Data, Selected](HWND WindowHandle)
            {
                return winrt::make<GraphPage>(WindowHandle, Data, Selected);
            };
        }
        else if (Power)
        {
            Title = Data.Text(L"WindowTitle", L"AAM_APM_CONTROL");
            Width = 560;
            Height = 484;
            CreateContent = [Data, Selected](HWND WindowHandle)
            {
                return winrt::make<PowerPage>(WindowHandle, Data, Selected);
            };
        }
        else if (Font)
        {
            Title = Data.Text(L"WindowTitle", L"FONT_SETTING");
            Height = 296;
            CreateContent = [Data](HWND WindowHandle)
            {
                return winrt::make<FontPage>(WindowHandle, Data);
            };
        }
        else if (sender == this->SoundItem())
        {
            Title = Data.Text(L"WindowTitle", L"SOUND_SETTINGS");
            Width = 560;
            CreateContent = [Data](HWND WindowHandle)
            {
                return winrt::make<SoundPage>(WindowHandle, Data);
            };
        }
        else
        {
            Title = this->AboutItem().Text();
            CreateContent = [CloseText = Data.Text(L"Dialog", L"OK")](HWND WindowHandle)
            {
                return winrt::make<AboutPage>(WindowHandle, winrt::hstring(CloseText));
            };
        }
        this->m_DialogOpen = true;
        co_await SiO2::DiskInfo::ShowXamlDialog(this->m_WindowHandle,
            Title, Width, Height, std::move(CreateContent));
        this->m_DialogOpen = false;
        if (Font) this->m_Font = SiO2::DiskInfo::FontSettings::Load();
        if (Font || Temperature || Health || Power) this->UpdateDrives();
    }

    void MainPage::OnCommand(
        winrt::IInspectable const& sender,
        winrt::RoutedEventArgs const& e)
    {
        UNREFERENCED_PARAMETER(e);
        if (sender == this->ExitItem())
        {
            this->ExitApplication();
        }
        else if (sender == this->ErrorMessage())
        {
            this->ErrorMessage().Visibility(winrt::Visibility::Collapsed);
        }
        else if (sender == this->HelpItem() || sender == this->WebsiteItem() || sender == this->WikipediaItem())
        {
            std::wstring Url = this->m_Data.Language == L"Japanese" ? L"https://crystalmark.info/ja/" : L"https://crystalmark.info/en/";
            if (sender == this->HelpItem()) Url += L"software/crystaldiskinfo/";
            if (sender == this->WikipediaItem()) Url = this->m_Data.Text(L"Url", L"WIKIPEDIA_SMART");
            if (!SiO2::DiskInfo::OpenWebsite(this->m_WindowHandle, Url)) this->ShowError(Url);
        }
        else if (sender == this->AboutItem())
        {
            this->OpenDialog(sender);
        }
        else if (!this->m_Reading && !this->m_DialogOpen)
        {
            if (sender == this->RefreshItem() || sender == this->RescanItem() ||
                sender == this->RefreshButton())
            {
                this->ReadDisks(sender == this->RescanItem());
            }
            else if (sender == this->CopyItem())
            {
                this->CopyDisk();
            }
            else if (sender == this->HealthButton() || sender == this->TemperatureButton() ||
                sender == this->HealthItem() || sender == this->TemperatureItem() ||
                sender == this->PowerItem() || sender == this->FontItem() ||
                sender == this->GraphItem() || sender == this->SoundItem())
            {
                this->OpenDialog(sender);
            }
            else if (sender == this->SaveTextItem() || sender == this->SaveImageItem())
            {
                this->Save(sender == this->SaveImageItem());
            }
            else if (sender == this->TargetAllItem() || sender == this->TargetNoneItem())
            {
                for (std::size_t i = 0; i < this->m_Data.Count(); ++i)
                {
                    if (!this->m_Data.SetTarget(i, sender == this->TargetAllItem()))
                    {
                        this->ShowError(this->m_Data.MenuText(L"AUTO_REFRESH_TARGET"));
                        break;
                    }
                }
                this->UpdateTargets();
            }
            else if (sender == this->PreviousButton() || sender == this->NextButton())
            {
                auto First = this->m_Selected / this->m_DriveCount * this->m_DriveCount;
                if (sender == this->PreviousButton() && First) this->SelectDisk(First - this->m_DriveCount);
                if (sender == this->NextButton() && First + this->m_DriveCount < this->m_Data.Count())
                    this->SelectDisk(First + this->m_DriveCount);
            }
            else if (sender == this->StartupItem())
            {
                bool Enable = this->StartupItem().IsChecked();
                if (!SiO2::DiskInfo::SetStartup(Enable))
                {
                    this->StartupItem().IsChecked(!Enable);
                    this->ShowError(this->m_Data.MenuText(L"STARTUP"));
                }
            }
            else if (sender == this->MailSettingsItem())
            {
                if (!SiO2::DiskInfo::ConfigureMail(this->m_WindowHandle)) this->ShowError(L"AlertMail");
            }
            else if (sender == this->DiskManagementItem() || sender == this->DeviceManagerItem())
            {
                if (!SiO2::DiskInfo::OpenManagementConsole(this->m_WindowHandle, sender == this->DiskManagementItem()))
                    this->ShowError(L"MMC");
            }
        }
    }

    void MainPage::OnAccelerator(
        winrt::KeyboardAccelerator const& sender,
        winrt::KeyboardAcceleratorInvokedEventArgs const& e)
    {
        e.Handled(true);
        if (this->m_Reading || this->m_DialogOpen) return;
        switch (sender.Key())
        {
        case winrt::VirtualKey::C: this->CopyDisk(); break;
        case winrt::VirtualKey::T: this->Save(false); break;
        case winrt::VirtualKey::S: this->Save(true); break;
        case winrt::VirtualKey::F1: this->OnCommand(this->HelpItem(), nullptr); break;
        case winrt::VirtualKey::F5: this->ReadDisks(false); break;
        case winrt::VirtualKey::F6: this->ReadDisks(true); break;
        }
    }
}
