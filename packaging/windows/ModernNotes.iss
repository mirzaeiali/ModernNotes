; ModernNotes Windows installer (Inno Setup 6).
;
; Build with scripts\build_installer.ps1. The script stages the complete,
; self-contained application in dist\ModernNotes first, reads the version from
; CMakeLists.txt and passes it to ISCC as /DMyAppVersion=<version>.

#ifndef MyAppVersion
  #error MyAppVersion must be supplied with /DMyAppVersion=<version>
#endif

#define MyAppName "ModernNotes"
#define MyAppPublisher "ModernNotes"
#define MyAppExeName "ModernNotes.exe"

[Setup]
AppId={{AC017EF8-6054-4302-AC78-A82BBEDD5A90}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
LicenseFile=..\..\LICENSE
OutputDir=..\..\dist
OutputBaseFilename=ModernNotes-Setup-x64
SetupIconFile=..\..\resources\win\modernnotes.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
UninstallDisplayName={#MyAppName}
VersionInfoVersion={#MyAppVersion}.0
VersionInfoProductName={#MyAppName}
VersionInfoProductVersion={#MyAppVersion}
VersionInfoDescription={#MyAppName} installer
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
CloseApplications=yes
RestartApplications=yes
AllowNoIcons=yes
SetupLogging=yes
UsePreviousAppDir=yes
UsePreviousGroup=yes
UsePreviousTasks=yes
ChangesAssociations=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a &desktop shortcut"; GroupDescription: "Additional shortcuts:"; Flags: unchecked

[InstallDelete]
; Remove runtime directories from a previous version before the new payload is
; copied. Only the application directory is touched; notes and settings live in
; %APPDATA%\ModernNotes and are never part of the installation directory.
Type: filesandordirs; Name: "{app}\qml"
Type: filesandordirs; Name: "{app}\translations"
Type: filesandordirs; Name: "{app}\platforms"
Type: filesandordirs; Name: "{app}\sqldrivers"
Type: filesandordirs; Name: "{app}\imageformats"
Type: filesandordirs; Name: "{app}\tls"
Type: filesandordirs; Name: "{app}\networkinformation"
Type: filesandordirs; Name: "{app}\generic"
Type: filesandordirs; Name: "{app}\licenses"
Type: files; Name: "{app}\qt.conf"

[Files]
; The staged folder is produced by scripts\deploy.ps1 and is verified to contain
; the complete Qt, MinGW, ICU and SQLite runtime before this script runs.
Source: "..\..\dist\ModernNotes\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"
Name: "{group}\Uninstall {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "Launch {#MyAppName}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; Only generated runtime files inside the installation directory are removed.
; Notes, settings and backups remain in %APPDATA%\ModernNotes and survive both
; upgrades and uninstalls.
Type: filesandordirs; Name: "{app}\qml"
Type: filesandordirs; Name: "{app}\plugins"
Type: filesandordirs; Name: "{app}\translations"
Type: files; Name: "{app}\qt.conf"
