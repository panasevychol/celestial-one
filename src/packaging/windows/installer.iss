; Windows installer (Inno Setup 6) for Celestial One and Celestial Bass (VST3, x64).
; Built by scripts/package.sh windows, which passes:
;   /DAppVersion=1.2.3  /DOutDir=<folder with the .vst3 bundles>  /DLicense=<license + notices>
;   /DOutputDir=<dist>
; Installs into the system VST3 folder (admin) or, if the user picks "only for me", into
; %LOCALAPPDATA%\Programs\Common\VST3 ({autocf64}); both are standard VST3 locations.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif

[Setup]
; Never change AppId: it ties upgrades and the uninstaller to earlier installs.
AppId={{6F4B2C1E-3D7A-4E59-9B8C-5A1D0E7F2C34}
AppName=Celestial One
AppVersion={#AppVersion}
AppVerName=Celestial One {#AppVersion}
AppPublisher=Oppy's
AppPublisherURL=https://panasevychol.github.io/celestial-one/
AppSupportURL=https://github.com/panasevychol/celestial-one/discussions
AppUpdatesURL=https://github.com/panasevychol/celestial-one/releases
AppCopyright=Copyright 2026 Oleh Panasevych
VersionInfoVersion={#AppVersion}
VersionInfoCompany=Oppy's
VersionInfoDescription=Celestial One and Celestial Bass installer
; The plugins go into the VST3 folder; this is only where the uninstaller and the notices live.
DefaultDirName={autopf64}\Celestial One
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog
LicenseFile={#License}
OutputDir={#OutputDir}
OutputBaseFilename=CelestialOne-Windows-Setup
UninstallDisplayName=Celestial One and Celestial Bass
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
; Art from the moon emblem, drawn by make-art.py (art/); one file per DPI scale, Setup picks the best.
SetupIconFile=art\setup.ico
UninstallDisplayIcon={uninstallexe}
WizardImageFile=art\wizard-164x314.bmp,art\wizard-192x386.bmp,art\wizard-246x459.bmp,art\wizard-273x556.bmp,art\wizard-328x628.bmp
WizardSmallImageFile=art\wizard-small-55x55.bmp,art\wizard-small-64x68.bmp,art\wizard-small-83x80.bmp,art\wizard-small-92x97.bmp,art\wizard-small-110x106.bmp,art\wizard-small-138x140.bmp
WizardImageAlphaFormat=defined

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"

[Types]
Name: "full"; Description: "Both plugins"
Name: "custom"; Description: "Choose plugins"; Flags: iscustom

[Components]
Name: "one"; Description: "Celestial One (guitar amp, VST3)"; Types: full custom
Name: "bass"; Description: "Celestial Bass (bass amp, VST3)"; Types: full custom

[InstallDelete]
; Replace the bundles as a whole, so files dropped in a newer version don't linger.
Type: filesandordirs; Name: "{autocf64}\VST3\CelestialOne.vst3"; Components: one
Type: filesandordirs; Name: "{autocf64}\VST3\CelestialBass.vst3"; Components: bass

[Files]
Source: "{#OutDir}\CelestialOne.vst3\*"; DestDir: "{autocf64}\VST3\CelestialOne.vst3"; Components: one; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#OutDir}\CelestialBass.vst3\*"; DestDir: "{autocf64}\VST3\CelestialBass.vst3"; Components: bass; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#License}"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion
