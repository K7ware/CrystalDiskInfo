CrystalDiskInfo [MODERN PROTOTYPE]
Authors: hiyohiyo, Kenji Mouri

Extract the entire archive to a separate folder on Windows 10 (build 19041)
or later. Run the executable for your architecture as administrator:

DiskInfoModern32.exe   : x86
DiskInfoModern64.exe   : x64
DiskInfoModernA64.exe  : ARM64

Keep resources.pri, Mile.Xaml.Styles.SunValley.xbf and CdiResource beside
these executables. All three use DiskInfoModern.ini in the same folder.
The optional RAID and mail helpers are available in the WithHelpers package.

NVMeInterpreter and SlotSpeedGetter: Copyright (c) 2016 Minkyu Kim.
Both use the MIT license in License\DiskInfoModern-LICENSE.txt.
Mile.Windows.Helpers and Mile.Windows.UniCrt share the same MIT license
in License\Mile.Windows.UniCrt-LICENSE.txt.
