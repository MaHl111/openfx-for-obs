; Windows installer. Compiled by .github/scripts/Package-Windows.ps1, which passes
; Name, DisplayName, Version, Publisher, URL and SourceDir from buildspec.json.

[Setup]
; Never change AppId: updates and uninstall find the existing installation by it.
AppId={{306EEC96-58D5-4371-9006-5AE8B192DC48}
AppName={#DisplayName}
AppVersion={#Version}
AppVerName={#DisplayName} {#Version} for OBS Studio
AppPublisher={#Publisher}
AppPublisherURL={#URL}
VersionInfoVersion={#Version}
; The uninstaller lives in this folder too, not in the "plugins" folder shared with other plugins.
DefaultDirName={commonappdata}\obs-studio\plugins\{#Name}
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; Held by a running OBS, which locks the plugin DLL.
AppMutex=OBSStudioCore
WizardStyle=modern

[Files]
Source: "{#SourceDir}\{#Name}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs
