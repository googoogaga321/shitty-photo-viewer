#define MyAppName      "Shitty Media Viewer"
#define MyAppVersion   "1.2"
#define MyAppPublisher "Me"
#define MyAppExeName   "photoviewer.exe"
#define MyAppIconName  "PhotoViewer.ico"

[Setup]
AppId                           = {{FA707A1D-51CE-464B-819F-02EA35C43FCD}
AppName                         = {#MyAppName}
AppVersion                      = {#MyAppVersion}
AppPublisher                    = {#MyAppPublisher}
DefaultDirName                  = {autopf}\{#MyAppName}
DefaultGroupName                = {#MyAppName}
ChangesAssociations             = yes
ArchitecturesAllowed            = x64compatible
ArchitecturesInstallIn64BitMode = x64compatible
OutputDir                       = C:\Users\Shitid\projects\PhotoViewer\innooutput
OutputBaseFilename              = ShittyPV
SetupIconFile                   = C:\Users\Shitid\projects\PhotoViewer\PhotoViewer\PhotoViewer.ico
UninstallDisplayIcon            = {app}\{#MyAppIconName}
SolidCompression                = yes
WizardStyle                     = modern
WizardImageStretch              = yes
WizardImageFile      = compiler:WizModernImage.bmp
WizardSmallImageFile            = compiler:WizModernSmallImage.bmp

PrivilegesRequired                 = lowest
PrivilegesRequiredOverridesAllowed = dialog
UsedUserAreasWarning               = no
LicenseFile                        = license.rtf

[Files]
Source: "C:\Users\Shitid\projects\PhotoViewer\x64\Best\{#MyAppExeName}"; DestDir: "{app}"; Flags: ignoreversion
Source: "C:\Users\Shitid\projects\PhotoViewer\PhotoViewer\{#MyAppIconName}"; DestDir: "{app}"; Flags: ignoreversion

[Tasks]
Name: "desktopicon"; Description: "Create a desktop icon"; GroupDescription: "Additional icons:"
Name: "assoc_png";  Description: "Associate PNG";  GroupDescription: "File Associations:"
Name: "assoc_jpg";  Description: "Associate JPG/JPEG"; GroupDescription: "File Associations:"
Name: "assoc_bmp";  Description: "Associate BMP";  GroupDescription: "File Associations:"
Name: "assoc_tif";  Description: "Associate TIF/TIFF"; GroupDescription: "File Associations:"
Name: "assoc_mp4";  Description: "Associate MP4";  GroupDescription: "File Associations:"
Name: "assoc_mkv";  Description: "Associate MKV";  GroupDescription: "File Associations:"
Name: "assoc_avi";  Description: "Associate AVI";  GroupDescription: "File Associations:"
Name: "assoc_mov";  Description: "Associate MOV";  GroupDescription: "File Associations:"
Name: "assoc_mp3";  Description: "Associate MP3";  GroupDescription: "File Associations:"
Name: "assoc_wav";  Description: "Associate WAV";  GroupDescription: "File Associations:"
Name: "assoc_m4a";  Description: "Associate M4A";  GroupDescription: "File Associations:"

[Registry]
Root: HKA; Subkey: "Software\Microsoft\Windows\CurrentVersion\App Paths\{#MyAppExeName}"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MyAppExeName}"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Microsoft\Windows\CurrentVersion\App Paths\{#MyAppExeName}"; ValueType: string; ValueName: "Path"; ValueData: "{app}"; Flags: uninsdeletekey

Root: HKA; Subkey: "Software\Classes\Shitty Media Viewer"; Flags: uninsdeletekey

Root: HKA; Subkey: "Software\Classes\Applications\{#MyAppExeName}"; ValueType: string; ValueName: "FriendlyAppName"; ValueData: "{#MyAppName}"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\Applications\{#MyAppExeName}\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Flags: uninsdeletekey


Root: HKA; Subkey: "Software\Classes\.png"; ValueType: string; ValueName: ""; ValueData: "ShitMediaViewer.png"; Flags: uninsdeletevalue; Tasks: assoc_png
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.png"; ValueType: string; ValueName: ""; ValueData: "PNG Image"; Flags: uninsdeletekey; Tasks: assoc_png
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.png\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MyAppIconName}"; Flags: uninsdeletekey; Tasks: assoc_png
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.png\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Flags: uninsdeletekey; Tasks: assoc_png

Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.png\OpenWithProgids"; ValueType: none; ValueName: "ShitMediaViewer.png"; Flags: uninsdeletevalue; Tasks: assoc_png
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.png\OpenWithList"; ValueType: none; ValueName: "{#MyAppExeName}"; Flags: uninsdeletevalue; Tasks: assoc_png

Root: HKA; Subkey: "Software\Classes\.jpg"; ValueType: string; ValueName: ""; ValueData: "ShitMediaViewer.jpg"; Flags: uninsdeletevalue; Tasks: assoc_jpg
Root: HKA; Subkey: "Software\Classes\.jpeg"; ValueType: string; ValueName: ""; ValueData: "ShitMediaViewer.jpg"; Flags: uninsdeletevalue; Tasks: assoc_jpg
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.jpg"; ValueType: string; ValueName: ""; ValueData: "JPEG Image"; Flags: uninsdeletekey; Tasks: assoc_jpg
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.jpg\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MyAppIconName}"; Flags: uninsdeletekey; Tasks: assoc_jpg
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.jpg\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Flags: uninsdeletekey; Tasks: assoc_jpg

Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.jpg\OpenWithProgids"; ValueType: none; ValueName: "ShitMediaViewer.jpg"; Flags: uninsdeletevalue; Tasks: assoc_jpg
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.jpg\OpenWithList"; ValueType: none; ValueName: "{#MyAppExeName}"; Flags: uninsdeletevalue; Tasks: assoc_jpg
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.jpeg\OpenWithProgids"; ValueType: none; ValueName: "ShitMediaViewer.jpg"; Flags: uninsdeletevalue; Tasks: assoc_jpg
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.jpeg\OpenWithList"; ValueType: none; ValueName: "{#MyAppExeName}"; Flags: uninsdeletevalue; Tasks: assoc_jpg

Root: HKA; Subkey: "Software\Classes\.bmp"; ValueType: string; ValueName: ""; ValueData: "ShitMediaViewer.bmp"; Flags: uninsdeletevalue; Tasks: assoc_bmp
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.bmp"; ValueType: string; ValueName: ""; ValueData: "BMP Image"; Flags: uninsdeletekey; Tasks: assoc_bmp
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.bmp\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MyAppIconName}"; Flags: uninsdeletekey; Tasks: assoc_bmp
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.bmp\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Flags: uninsdeletekey; Tasks: assoc_bmp

Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.bmp\OpenWithProgids"; ValueType: none; ValueName: "ShitMediaViewer.bmp"; Flags: uninsdeletevalue; Tasks: assoc_bmp
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.bmp\OpenWithList"; ValueType: none; ValueName: "{#MyAppExeName}"; Flags: uninsdeletevalue; Tasks: assoc_bmp

Root: HKA; Subkey: "Software\Classes\.tif"; ValueType: string; ValueName: ""; ValueData: "ShitMediaViewer.tif"; Flags: uninsdeletevalue; Tasks: assoc_tif
Root: HKA; Subkey: "Software\Classes\.tiff"; ValueType: string; ValueName: ""; ValueData: "ShitMediaViewer.tif"; Flags: uninsdeletevalue; Tasks: assoc_tif
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.tif"; ValueType: string; ValueName: ""; ValueData: "TIFF Image"; Flags: uninsdeletekey; Tasks: assoc_tif
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.tif\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MyAppIconName}"; Flags: uninsdeletekey; Tasks: assoc_tif
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.tif\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Flags: uninsdeletekey; Tasks: assoc_tif

Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.tif\OpenWithProgids"; ValueType: none; ValueName: "ShitMediaViewer.tif"; Flags: uninsdeletevalue; Tasks: assoc_tif
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.tif\OpenWithList"; ValueType: none; ValueName: "{#MyAppExeName}"; Flags: uninsdeletevalue; Tasks: assoc_tif
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.tiff\OpenWithProgids"; ValueType: none; ValueName: "ShitMediaViewer.tif"; Flags: uninsdeletevalue; Tasks: assoc_tif
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.tiff\OpenWithList"; ValueType: none; ValueName: "{#MyAppExeName}"; Flags: uninsdeletevalue; Tasks: assoc_tif

Root: HKA; Subkey: "Software\Classes\.mp4"; ValueType: string; ValueName: ""; ValueData: "ShitMediaViewer.mp4"; Flags: uninsdeletevalue; Tasks: assoc_mp4
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.mp4"; ValueType: string; ValueName: ""; ValueData: "MP4 Video File"; Flags: uninsdeletekey; Tasks: assoc_mp4
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.mp4\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MyAppIconName}"; Flags: uninsdeletekey; Tasks: assoc_mp4
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.mp4\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Flags: uninsdeletekey; Tasks: assoc_mp4

Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.mp4\OpenWithProgids"; ValueType: none; ValueName: "ShitMediaViewer.mp4"; Flags: uninsdeletevalue; Tasks: assoc_mp4
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.mp4\OpenWithList"; ValueType: none; ValueName: "{#MyAppExeName}"; Flags: uninsdeletevalue; Tasks: assoc_mp4

Root: HKA; Subkey: "Software\Classes\.mkv"; ValueType: string; ValueName: ""; ValueData: "ShitMediaViewer.mkv"; Flags: uninsdeletevalue; Tasks: assoc_mkv
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.mkv"; ValueType: string; ValueName: ""; ValueData: "MKV Video File"; Flags: uninsdeletekey; Tasks: assoc_mkv
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.mkv\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MyAppIconName}"; Flags: uninsdeletekey; Tasks: assoc_mkv
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.mkv\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Flags: uninsdeletekey; Tasks: assoc_mkv

Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.mkv\OpenWithProgids"; ValueType: none; ValueName: "ShitMediaViewer.mkv"; Flags: uninsdeletevalue; Tasks: assoc_mkv
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.mkv\OpenWithList"; ValueType: none; ValueName: "{#MyAppExeName}"; Flags: uninsdeletevalue; Tasks: assoc_mkv

Root: HKA; Subkey: "Software\Classes\.avi"; ValueType: string; ValueName: ""; ValueData: "ShitMediaViewer.avi"; Flags: uninsdeletevalue; Tasks: assoc_avi
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.avi"; ValueType: string; ValueName: ""; ValueData: "AVI Video File"; Flags: uninsdeletekey; Tasks: assoc_avi
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.avi\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MyAppIconName}"; Flags: uninsdeletekey; Tasks: assoc_avi
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.avi\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Flags: uninsdeletekey; Tasks: assoc_avi

Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.avi\OpenWithProgids"; ValueType: none; ValueName: "ShitMediaViewer.avi"; Flags: uninsdeletevalue; Tasks: assoc_avi
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.avi\OpenWithList"; ValueType: none; ValueName: "{#MyAppExeName}"; Flags: uninsdeletevalue; Tasks: assoc_avi

Root: HKA; Subkey: "Software\Classes\.mov"; ValueType: string; ValueName: ""; ValueData: "ShitMediaViewer.mov"; Flags: uninsdeletevalue; Tasks: assoc_mov
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.mov"; ValueType: string; ValueName: ""; ValueData: "MOV Video File"; Flags: uninsdeletekey; Tasks: assoc_mov
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.mov\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MyAppIconName}"; Flags: uninsdeletekey; Tasks: assoc_mov
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.mov\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Flags: uninsdeletekey; Tasks: assoc_mov

Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.mov\OpenWithProgids"; ValueType: none; ValueName: "ShitMediaViewer.mov"; Flags: uninsdeletevalue; Tasks: assoc_mov
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.mov\OpenWithList"; ValueType: none; ValueName: "{#MyAppExeName}"; Flags: uninsdeletevalue; Tasks: assoc_mov

Root: HKA; Subkey: "Software\Classes\.mp3"; ValueType: string; ValueName: ""; ValueData: "ShitMediaViewer.mp3"; Flags: uninsdeletevalue; Tasks: assoc_mp3
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.mp3"; ValueType: string; ValueName: ""; ValueData: "MP3 Audio File"; Flags: uninsdeletekey; Tasks: assoc_mp3
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.mp3\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MyAppIconName}"; Flags: uninsdeletekey; Tasks: assoc_mp3
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.mp3\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Flags: uninsdeletekey; Tasks: assoc_mp3

Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.mp3\OpenWithProgids"; ValueType: none; ValueName: "ShitMediaViewer.mp3"; Flags: uninsdeletevalue; Tasks: assoc_mp3
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.mp3\OpenWithList"; ValueType: none; ValueName: "{#MyAppExeName}"; Flags: uninsdeletevalue; Tasks: assoc_mp3


Root: HKA; Subkey: "Software\Classes\.wav"; ValueType: string; ValueName: ""; ValueData: "ShitMediaViewer.wav"; Flags: uninsdeletevalue; Tasks: assoc_wav
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.wav"; ValueType: string; ValueName: ""; ValueData: "WAV Audio File"; Flags: uninsdeletekey; Tasks: assoc_wav
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.wav\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MyAppIconName}"; Flags: uninsdeletekey; Tasks: assoc_wav
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.wav\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Flags: uninsdeletekey; Tasks: assoc_wav

Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.wav\OpenWithProgids"; ValueType: none; ValueName: "ShitMediaViewer.wav"; Flags: uninsdeletevalue; Tasks: assoc_wav
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.wav\OpenWithList"; ValueType: none; ValueName: "{#MyAppExeName}"; Flags: uninsdeletevalue; Tasks: assoc_wav

Root: HKA; Subkey: "Software\Classes\.m4a"; ValueType: string; ValueName: ""; ValueData: "ShitMediaViewer.m4a"; Flags: uninsdeletevalue; Tasks: assoc_m4a
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.m4a"; ValueType: string; ValueName: ""; ValueData: "M4A Audio File"; Flags: uninsdeletekey; Tasks: assoc_m4a
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.m4a\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MyAppIconName}"; Flags: uninsdeletekey; Tasks: assoc_m4a
Root: HKA; Subkey: "Software\Classes\ShitMediaViewer.m4a\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Flags: uninsdeletekey; Tasks: assoc_m4a

Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.m4a\OpenWithProgids"; ValueType: none; ValueName: "ShitMediaViewer.m4a"; Flags: uninsdeletevalue; Tasks: assoc_m4a
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.m4a\OpenWithList"; ValueType: none; ValueName: "{#MyAppExeName}"; Flags: uninsdeletevalue; Tasks: assoc_m4a

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon