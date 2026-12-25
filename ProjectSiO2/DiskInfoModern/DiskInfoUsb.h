#pragma once

#include "DiskData.h"
#include <AtaSmart.h>

namespace SiO2::DiskInfo
{
    struct UsbSwitch
    {
        UsbOption Option;
        BOOL CAtaSmart::* Flag;
    };

    // CrystalDiskInfo 9.9.6 (1c47f11), USB/IEEE 1394 support:
    //   DiskInfo.rc (IDR_MAIN_MENU): order and labels.
    //   DiskInfoDlg.cpp (ON_COMMAND) and DiskInfoDlgMenu.cpp (OnUsb*):
    //   command-to-flag mapping, INI writes and Enable/Disable All.
    //   DiskInfoDlgInit.cpp: INI sections, keys and effective defaults.
    // Init negates each INI value before calling the toggle handler. The five
    // opt-in JMicron RAID switches are under [Setting], not [USB].
    inline constexpr UsbSwitch UsbSwitches[] = {
        { { L"SCSI_ATA_TRANSLATION (SAT)", { L"SAT", true, L"USB" } }, &CAtaSmart::FlagUsbSat },
        { { L"I-O DATA", { L"IODATA", true, L"USB" } }, &CAtaSmart::FlagUsbIodata },
        { { L"Sunplus", { L"Sunplus", true, L"USB" } }, &CAtaSmart::FlagUsbSunplus },
        { { L"Logitec", { L"Logitec", true, L"USB" } }, &CAtaSmart::FlagUsbLogitec },
        { { L"Prolific", { L"Prolific", true, L"USB" } }, &CAtaSmart::FlagUsbProlific },
        { { L"JMicron", { L"JMicron", true, L"USB" } }, &CAtaSmart::FlagUsbJmicron },
        { { L"Cypress", { L"Cypress", true, L"USB" } }, &CAtaSmart::FlagUsbCypress },
        { { L"ASMedia ASM1352R", { L"ASM1352R", false, L"USB" } }, &CAtaSmart::FlagUsbASM1352R },
        { { L"Realtek RTL9220DP", { L"RTL9220DP", false, L"USB" } }, &CAtaSmart::FlagUsbRealtek9220DP },
#ifdef JMICRON_USB_RAID_SUPPORT
        { { L"JMicron JMS56X", { L"JMS56X", false, L"Setting" } }, &CAtaSmart::FlagUsbJMS56X },
        { { L"JMicron JMB39X", { L"JMB39X", false, L"Setting" } }, &CAtaSmart::FlagUsbJMB39X },
        { { L"JMicron JMS586 (Model 20bytes/Beta)", { L"JMS586_20", false, L"Setting" } }, &CAtaSmart::FlagUsbJMS586_20 },
        { { L"JMicron JMS586 (Model 40bytes/NewFW/Beta)", { L"JMS586_40", false, L"Setting" } }, &CAtaSmart::FlagUsbJMS586_40 },
        { { L"JMicron JMS59X", { L"JMS59X", false, L"Setting" } }, &CAtaSmart::FlagUsbJMS59X },
#endif
        { { L"USB Memory (SAT)", { L"UsbMemory", false, L"USB" } }, &CAtaSmart::FlagUsbMemory },
        { { L"SCSI_NVME_TRANSLATION (JMicron)", { L"NVMeJMicron", true, L"USB" } }, &CAtaSmart::FlagUsbNVMeJMicron },
        { { L"SCSI_NVME_TRANSLATION (ASMedia/Phison)", { L"NVMeASMedia", true, L"USB" } }, &CAtaSmart::FlagUsbNVMeASMedia },
        { { L"SCSI_NVME_TRANSLATION (Realtek)", { L"NVMeRealtek", true, L"USB" } }, &CAtaSmart::FlagUsbNVMeRealtek }
    };
}
