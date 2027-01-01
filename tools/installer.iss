; The Windows installer. make-installer.sh fills in the values below and runs this with Inno Setup 6.
#define From    GetEnv("PLUGIN_FROM")
#define Plugin  GetEnv("PLUGIN_FILE")
#define Title   GetEnv("PLUGIN_TITLE")
#define Version GetEnv("PLUGIN_VERSION")
#define App     GetEnv("PLUGIN_KIND") == "instrument"
#define Also    App ? " You also get " + Plugin + " as an app that opens without one." : ""

[Setup]
AppId={#GetEnv("PLUGIN_ID")}
AppName={#Title}
AppVersion={#Version}
AppVerName={#Title} {#Version}
AppPublisher=Asynced Labs
AppPublisherURL=https://github.com/vahaponur/{#Plugin}
VersionInfoVersion={#Version}
OutputDir={#GetEnv("PLUGIN_OUT_DIR")}
OutputBaseFilename={#GetEnv("PLUGIN_OUT_NAME")}
DefaultDirName={autopf}\Asynced Labs\{#Plugin}
#if App
UninstallDisplayIcon={app}\{#Plugin}.exe
#endif
; The folder that music programs search belongs to the whole computer, so Windows asks for permission once.
PrivilegesRequired=admin
MinVersion=10.0
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; Nothing to choose: one click on Install and one on Finish.
DisableWelcomePage=no
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=yes
WizardStyle=modern
Compression=lzma2
SolidCompression=yes

[Messages]
; The first page is the only one with this button, and it starts the installation.
ButtonNext=&Install
ClickNext=
WelcomeLabel1={#Title} {#Version}
WelcomeLabel2=By Asynced Labs. Free and open source.%n%nClose your music program if it is open, then click Install. Everything goes to the right place by itself.%n%nIt works in Ableton Live, FL Studio, REAPER, Cubase and most other music programs.{#Also}%n%nIf you already have an older version, it is replaced. Your own presets stay.
FinishedHeadingLabel={#Title} is installed
FinishedLabelNoIcons=Open your music program and look for {#Plugin} in its list of plugins. If it is not there yet, scan for plugins in the settings of your music program.
FinishedLabel=Open your music program and look for {#Plugin} in its list of plugins. If it is not there yet, scan for plugins in the settings of your music program.%n%nNo music program? Open {#Plugin} from the Start menu.

[InstallDelete]
; An older copy, also one that was put there by hand.
Type: filesandordirs; Name: "{commoncf64}\VST3\{#Plugin}.vst3"

[Files]
Source: "{#From}\{#Plugin}.vst3\*"; DestDir: "{commoncf64}\VST3\{#Plugin}.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
#if App
Source: "{#From}\{#Plugin}.exe";    DestDir: "{app}"; Flags: ignoreversion
#endif
Source: "{#From}\LICENSE.txt";    DestDir: "{app}"
Source: "{#From}\BUILD-INFO.txt"; DestDir: "{app}"
Source: "{#From}\licenses\*";     DestDir: "{app}\licenses"

#if App
[Icons]
Name: "{autoprograms}\{#Plugin}"; Filename: "{app}\{#Plugin}.exe"

[Run]
Filename: "{app}\{#Plugin}.exe"; Description: "Open {#Plugin} now"; Flags: postinstall nowait skipifsilent unchecked
#endif
