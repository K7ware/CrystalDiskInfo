#include "pch.h"
#include "Desktop.h"
#include "Settings.h"
#include "Utils.h"

#include <Mile.Helpers.CppBase.h>
#include <ShObjIdl.h>
#include <Shellapi.h>
#include <Wincodec.h>
#include <atlbase.h>
#include <sddl.h>
#include <taskschd.h>
#include <fstream>

namespace SiO2::DiskInfo
{
    bool SetResident(HWND WindowHandle, bool Enable)
    {
        NOTIFYICONDATAW Icon = {};
        Icon.cbSize = sizeof(Icon);
        Icon.hWnd = WindowHandle;
        Icon.uID = 1;
        if (!Enable) return !!::Shell_NotifyIconW(NIM_DELETE, &Icon);
        Icon.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
        Icon.uCallbackMessage = TrayMessage;
        Icon.hIcon = ::LoadIconW(::GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1));
        ::GetWindowTextW(WindowHandle, Icon.szTip, ARRAYSIZE(Icon.szTip));
        return !!::Shell_NotifyIconW(NIM_ADD, &Icon);
    }

    TrayCommand ShowTrayMenu(HWND WindowHandle, const DiskData& Data, bool Busy)
    {
        // The shell's context menu must also work when the XAML island is hidden.
        HMENU Menu = ::CreatePopupMenu();
        if (!Menu) return {};
        auto Add = [&](TrayCommand Id, LPCWSTR Key, bool Enabled = true)
        {
            ::AppendMenuW(Menu, Enabled ? MF_STRING : MF_GRAYED, static_cast<UINT>(Id),
                Data.Text(L"TrayMenu", Key).c_str());
        };
        Add(TrayCommand::Show, L"SHOW_MAIN_WINDOW");
        Add(TrayCommand::Refresh, L"REFRESH", !Busy);
        Add(TrayCommand::Rescan, L"RESCAN", !Busy);
        ::AppendMenuW(Menu, MF_SEPARATOR, 0, nullptr);
        Add(TrayCommand::Exit, L"EXIT");
        POINT Point = {};
        ::GetCursorPos(&Point);
        ::SetForegroundWindow(WindowHandle);
        auto Command = ::TrackPopupMenu(Menu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
            Point.x, Point.y, 0, WindowHandle, nullptr);
        ::PostMessageW(WindowHandle, WM_NULL, 0, 0);
        ::DestroyMenu(Menu);
        return static_cast<TrayCommand>(Command);
    }

    enum class StartupAction { Query, Create, Remove };

    static bool StartupTask(StartupAction Action)
    {
        // Use the interactive user's SID, not a machine-wide logon trigger.
        HANDLE Token = nullptr;
        winrt::check_bool(::OpenProcessToken(::GetCurrentProcess(), TOKEN_QUERY, &Token));
        winrt::handle Owner(Token);
        alignas(TOKEN_USER) BYTE Buffer[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE] = {};
        DWORD Size = 0;
        winrt::check_bool(::GetTokenInformation(Owner.get(), TokenUser, Buffer, sizeof(Buffer), &Size));
        LPWSTR Sid = nullptr;
        winrt::check_bool(::ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(Buffer)->User.Sid, &Sid));
        auto Cleanup = Mile::ScopeExitTaskHandler([Sid]() { ::LocalFree(Sid); });
        ATL::CComBSTR Name(std::format(L"DiskInfoModern-{}", Sid).c_str());
        ATL::CComBSTR User(Sid);
        WCHAR Path[32768] = {};
        winrt::check_bool(::GetModuleFileNameW(nullptr, Path, ARRAYSIZE(Path)));
        winrt::com_ptr<ITaskService> Service;
        winrt::check_hresult(::CoCreateInstance(CLSID_TaskScheduler, nullptr, CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(Service.put())));
        VARIANT Empty = {};
        winrt::check_hresult(Service->Connect(Empty, Empty, Empty, Empty));
        winrt::com_ptr<ITaskFolder> Root;
        winrt::check_hresult(Service->GetFolder(ATL::CComBSTR(L"\\"), Root.put()));
        winrt::com_ptr<IRegisteredTask> Task;
        winrt::com_ptr<ITaskDefinition> Definition;
        winrt::com_ptr<IActionCollection> Actions;
        winrt::com_ptr<IAction> Entry;
        if (SUCCEEDED(Root->GetTask(Name, Task.put())))
        {
            winrt::check_hresult(Task->get_Definition(Definition.put()));
            winrt::check_hresult(Definition->get_Actions(Actions.put()));
            winrt::check_hresult(Actions->get_Item(1, Entry.put()));
            ATL::CComBSTR Existing;
            winrt::check_hresult(Entry.as<IExecAction>()->get_Path(&Existing));
            if (!Existing.m_str || ::_wcsicmp(Path, Existing.m_str)) return false;
            if (Action == StartupAction::Remove) return SUCCEEDED(Root->DeleteTask(Name, 0));
            VARIANT_BOOL Enabled = VARIANT_FALSE;
            return SUCCEEDED(Task->get_Enabled(&Enabled)) && Enabled == VARIANT_TRUE;
        }
        if (Action != StartupAction::Create) return Action == StartupAction::Remove;
        winrt::check_hresult(Service->NewTask(0, Definition.put()));
        winrt::com_ptr<IPrincipal> Principal;
        winrt::check_hresult(Definition->get_Principal(Principal.put()));
        winrt::check_hresult(Principal->put_UserId(User));
        winrt::check_hresult(Principal->put_LogonType(TASK_LOGON_INTERACTIVE_TOKEN));
        winrt::check_hresult(Principal->put_RunLevel(TASK_RUNLEVEL_HIGHEST));
        winrt::com_ptr<ITriggerCollection> Triggers;
        winrt::com_ptr<ITrigger> Trigger;
        winrt::check_hresult(Definition->get_Triggers(Triggers.put()));
        winrt::check_hresult(Triggers->Create(TASK_TRIGGER_LOGON, Trigger.put()));
        winrt::check_hresult(Trigger.as<ILogonTrigger>()->put_UserId(User));
        winrt::com_ptr<ITaskSettings> Settings;
        winrt::check_hresult(Definition->get_Settings(Settings.put()));
        winrt::check_hresult(Settings->put_DisallowStartIfOnBatteries(VARIANT_FALSE));
        winrt::check_hresult(Settings->put_StopIfGoingOnBatteries(VARIANT_FALSE));
        winrt::check_hresult(Settings->put_ExecutionTimeLimit(ATL::CComBSTR(L"PT0S")));
        winrt::check_hresult(Definition->get_Actions(Actions.put()));
        winrt::check_hresult(Actions->Create(TASK_ACTION_EXEC, Entry.put()));
        auto Exec = Entry.as<IExecAction>();
        winrt::check_hresult(Exec->put_Path(ATL::CComBSTR(Path)));
        winrt::check_hresult(Exec->put_Arguments(ATL::CComBSTR(L"/Startup")));
        winrt::check_hresult(Exec->put_WorkingDirectory(ATL::CComBSTR(ApplicationDirectory().c_str())));
        return SUCCEEDED(Root->RegisterTaskDefinition(Name, Definition.get(), TASK_CREATE,
            ATL::CComVariant(Sid), Empty, TASK_LOGON_INTERACTIVE_TOKEN, Empty, Task.put()));
    }

    bool StartupEnabled()
    {
        try { return StartupTask(StartupAction::Query); }
        catch (...) { return false; }
    }

    bool SetStartup(bool Enable)
    {
        try { return StartupTask(Enable ? StartupAction::Create : StartupAction::Remove); }
        catch (...) { return false; }
    }

    static bool Launch(HWND WindowHandle, LPCWSTR Program, LPCWSTR Arguments = nullptr)
    {
        return reinterpret_cast<INT_PTR>(::ShellExecuteW(WindowHandle, L"open", Program,
            Arguments, nullptr, SW_SHOWNORMAL)) > 32;
    }

    bool OpenManagementConsole(HWND WindowHandle, bool Disks)
    {
        WCHAR Buffer[MAX_PATH] = {};
        if (!::GetSystemDirectoryW(Buffer, ARRAYSIZE(Buffer))) return false;
        std::filesystem::path Directory(Buffer);
        auto Console = Directory / (Disks ? L"diskmgmt.msc" : L"devmgmt.msc");
        return Launch(WindowHandle, (Directory / L"mmc.exe").c_str(),
            std::format(L"\"{}\"", Console.c_str()).c_str());
    }

    bool OpenWebsite(HWND WindowHandle, const std::wstring& Address)
    {
        // The Wikipedia URL is translated; never treat a language file as a command.
        if (!Address.starts_with(L"https://") && !Address.starts_with(L"http://")) return false;
        return Launch(WindowHandle, Address.c_str());
    }

    static std::filesystem::path MailHelper()
    {
        for (auto File : { L"AlertMail48.exe", L"AlertMail4.exe", L"AlertMail.exe" })
        {
            auto Path = ApplicationDirectory() / L"CdiResource" / File;
            std::error_code Error;
            if (std::filesystem::is_regular_file(Path, Error)) return Path;
        }
        return {};
    }

    bool HasMailHelper()
    {
        return !MailHelper().empty();
    }

    bool ConfigureMail(HWND WindowHandle)
    {
        auto Path = MailHelper();
        return !Path.empty() && Launch(WindowHandle, Path.c_str(), L"/Settings");
    }

    bool Notify(const DiskAlert& Alert, bool EventLog, bool Mail, HWND WindowHandle)
    {
        bool Success = true;
        auto Text = Alert.Title + L"\r\n" + Alert.Message;
        if (EventLog)
        {
            HANDLE Source = ::RegisterEventSourceW(nullptr, L"DiskInfoModern");
            LPCWSTR Strings[] = { Text.c_str() };
            Success = Source && ::ReportEventW(Source, Alert.Id < 700 ? EVENTLOG_WARNING_TYPE :
                EVENTLOG_INFORMATION_TYPE, 0, Alert.Id, nullptr, 1, 0, Strings, nullptr);
            if (Source) ::DeregisterEventSource(Source);
        }
        if (Mail)
        {
            auto Path = MailHelper();
            if (Path.empty()) return false;
            WCHAR Computer[MAX_COMPUTERNAME_LENGTH + 1] = {};
            DWORD Length = ARRAYSIZE(Computer);
            ::GetComputerNameW(Computer, &Length);
            auto Safe = [](std::wstring Value)
            {
                for (auto& Character : Value)
                {
                    if (Character == L'"' || Character == L'\\' || Character < 32) Character = L' ';
                }
                return Value;
            };
            auto Options = std::format(L"Subject=\"[CDI] {} {} [{}]\" Body=\"{} {}\r\n[{}] {}\"",
                Computer, Safe(Alert.Title), Alert.Id, Computer, Safe(Alert.Title), Alert.Id, Safe(Alert.Message));
            Success = Launch(WindowHandle, Path.c_str(), Options.c_str()) && Success;
        }
        return Success;
    }

    static constexpr LPCWSTR GadgetPath = L"Software\\Crystal Dew World\\CrystalDiskInfo";

    bool Gadget::Update(const DiskData& Data)
    {
        if (!this->m_Key)
        {
            DWORD Disposition = 0;
            HKEY Key = nullptr;
            if (::RegCreateKeyExW(HKEY_CURRENT_USER, GadgetPath, 0, nullptr, REG_OPTION_VOLATILE,
                KEY_READ | KEY_WRITE | DELETE, nullptr, &Key, &Disposition) != ERROR_SUCCESS) return false;
            // Do not overwrite another running copy's gadget data.
            if (Disposition != REG_CREATED_NEW_KEY)
            {
                ::RegCloseKey(Key);
                return false;
            }
            this->m_Key = Key;
        }
        return ::RegDeleteTreeW(this->m_Key, nullptr) == ERROR_SUCCESS && Data.Publish(this->m_Key);
    }

    void Gadget::Close()
    {
        if (!this->m_Key) return;
        ::RegDeleteTreeW(this->m_Key, nullptr);
        ::RegDeleteKeyW(HKEY_CURRENT_USER, GadgetPath);
        ::RegCloseKey(this->m_Key);
        this->m_Key = nullptr;
    }

    static bool SaveImage(HWND WindowHandle, LPCWSTR Path, bool BitmapFormat)
    {
        RECT Bounds = {};
        ::GetWindowRect(WindowHandle, &Bounds);
        int Width = Bounds.right - Bounds.left;
        int Height = Bounds.bottom - Bounds.top;
        HDC Screen = ::GetDC(WindowHandle);
        if (!Screen) return false;
        HDC Context = ::CreateCompatibleDC(Screen);
        HBITMAP Image = ::CreateCompatibleBitmap(Screen, Width, Height);
        ::ReleaseDC(WindowHandle, Screen);
        auto Cleanup = Mile::ScopeExitTaskHandler([=]()
        {
            if (Context) ::DeleteDC(Context);
            if (Image) ::DeleteObject(Image);
        });
        if (!Context || !Image) return false;
        auto Previous = ::SelectObject(Context, Image);
        BOOL Success = ::PrintWindow(WindowHandle, Context, PW_RENDERFULLCONTENT);
        ::SelectObject(Context, Previous);
        if (!Success) return false;

        winrt::com_ptr<IWICImagingFactory> Factory;
        winrt::check_hresult(::CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(Factory.put())));
        winrt::com_ptr<IWICBitmap> Bitmap;
        winrt::check_hresult(Factory->CreateBitmapFromHBITMAP(Image, nullptr, WICBitmapIgnoreAlpha, Bitmap.put()));
        winrt::com_ptr<IWICStream> Stream;
        winrt::check_hresult(Factory->CreateStream(Stream.put()));
        winrt::check_hresult(Stream->InitializeFromFilename(Path, GENERIC_WRITE));
        winrt::com_ptr<IWICBitmapEncoder> Encoder;
        winrt::check_hresult(Factory->CreateEncoder(BitmapFormat ? GUID_ContainerFormatBmp : GUID_ContainerFormatPng,
            nullptr, Encoder.put()));
        winrt::check_hresult(Encoder->Initialize(Stream.get(), WICBitmapEncoderNoCache));
        winrt::com_ptr<IWICBitmapFrameEncode> Frame;
        winrt::check_hresult(Encoder->CreateNewFrame(Frame.put(), nullptr));
        winrt::check_hresult(Frame->Initialize(nullptr));
        winrt::check_hresult(Frame->WriteSource(Bitmap.get(), nullptr));
        winrt::check_hresult(Frame->Commit());
        return SUCCEEDED(Encoder->Commit());
    }

    bool SaveReport(HWND WindowHandle, const DiskData& Data, bool Image)
    {
        try
        {
            winrt::com_ptr<IFileSaveDialog> Dialog;
            winrt::check_hresult(::CoCreateInstance(CLSID_FileSaveDialog, nullptr, CLSCTX_INPROC_SERVER,
                IID_PPV_ARGS(Dialog.put())));
            constexpr COMDLG_FILTERSPEC Pictures[] = { { L"PNG (*.png)", L"*.png" }, { L"BMP (*.bmp)", L"*.bmp" } };
            constexpr COMDLG_FILTERSPEC TextFile = { L"Text (*.txt)", L"*.txt" };
            winrt::check_hresult(Dialog->SetFileTypes(Image ? ARRAYSIZE(Pictures) : 1, Image ? Pictures : &TextFile));
            winrt::check_hresult(Dialog->SetDefaultExtension(Image ? L"png" : L"txt"));
            winrt::check_hresult(Dialog->SetOptions(FOS_FORCEFILESYSTEM | FOS_OVERWRITEPROMPT | FOS_PATHMUSTEXIST));
            SYSTEMTIME Now = {};
            ::GetLocalTime(&Now);
            auto Name = std::format(L"CrystalDiskInfo_{:04}{:02}{:02}{:02}{:02}{:02}", Now.wYear,
                Now.wMonth, Now.wDay, Now.wHour, Now.wMinute, Now.wSecond);
            winrt::check_hresult(Dialog->SetFileName(Name.c_str()));
            HRESULT Result = Dialog->Show(WindowHandle);
            if (Result == HRESULT_FROM_WIN32(ERROR_CANCELLED)) return true;
            winrt::check_hresult(Result);
            winrt::com_ptr<IShellItem> Item;
            winrt::check_hresult(Dialog->GetResult(Item.put()));
            PWSTR Path = nullptr;
            winrt::check_hresult(Item->GetDisplayName(SIGDN_FILESYSPATH, &Path));
            auto Cleanup = Mile::ScopeExitTaskHandler([Path]() { ::CoTaskMemFree(Path); });
            if (Image)
            {
                auto Extension = std::filesystem::path(Path).extension();
                return SaveImage(WindowHandle, Path, ::_wcsicmp(Extension.c_str(), L".bmp") == 0);
            }
            auto Text = winrt::to_string(Data.Report());
            std::ofstream File(std::filesystem::path(Path), std::ios::binary);
            File << Text;
            File.close();
            return !File.fail();
        }
        catch (...) { return false; }
    }
}
