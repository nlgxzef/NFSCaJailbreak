#include "stdafx.h"
#include "DALIDs.h"
#include "VideoSettings.h"
#include "DebugLog.h"
#include "GlobalVariables.h"
#include "UserProfile.h"
#include "Settings.h"
#include "FEOptionsStateManager.h"
#include "ArgManager.h"
#include "eTimeOfDayLighting.h"
#include "GRaceParameters.h"
#include "Game.h"
#include <random>

// --- User files directory ---
std::filesystem::path GameDirectory;

#define USERFILES_PATH_SIZE 256 // PCMemcardManager's buffers (0x6D0190), the save folder's name is added to the path in them

static std::filesystem::path FindCustomUserFilesDirectory()
{
	if (CustomUserFilesDirectoryInGameDir.empty()) return {};

	// Always relative to the game folder, "." is the game folder itself
	std::filesystem::path Directory = (GameDirectory / std::filesystem::path(CustomUserFilesDirectoryInGameDir).relative_path()).lexically_normal();
	if (!Directory.has_filename()) Directory = Directory.parent_path(); // Ends with a backslash

	if (Directory.string().size() + 1 + strlen(SaveFolderName) >= USERFILES_PATH_SIZE)
	{
		DebugLog("CustomUserFilesDirectoryInGameDir: %s is too long, using Documents", Directory.string().c_str());
		return {};
	}
	std::error_code Error;
	std::filesystem::create_directories(Directory, Error); // The game only makes the last folder of a path
	if (!std::filesystem::is_directory(Directory, Error))
	{
		DebugLog("CustomUserFilesDirectoryInGameDir: can't make %s, using Documents", Directory.string().c_str());
		return {};
	}
	return Directory;
}

const std::filesystem::path& GetCustomUserFilesDirectory()
{
	static const std::filesystem::path Directory = FindCustomUserFilesDirectory();
	return Directory;
}

// SHGetFolderPathA (PCMemcardManager)
// Put the save folder in the game folder instead of Documents.
HRESULT WINAPI SHGetFolderPathA_Hook(HWND hwnd, int csidl, HANDLE hToken, DWORD dwFlags, LPSTR pszPath)
{
	if ((csidl & 0xFF) == CSIDL_PERSONAL)
	{
		strcpy_s(pszPath, USERFILES_PATH_SIZE, GetCustomUserFilesDirectory().string().c_str());
		return S_OK;
	}

	return hb_SHGetFolderPathA.fun(hwnd, csidl, hToken, dwFlags, pszPath);
}

std::filesystem::path GetUserFilesDirectory()
{
	if (!GetCustomUserFilesDirectory().empty()) return GetCustomUserFilesDirectory() / SaveFolderName;

	char Path[MAX_PATH];
	if (SHGetFolderPathA(NULL, CSIDL_PERSONAL | CSIDL_FLAG_CREATE, NULL, 0, Path) != S_OK) return GameDirectory / SaveFolderName;
	return std::filesystem::path(Path) / SaveFolderName;
}

std::vector<ScreenMode> ScreenModes;

int ScreenModeAvailable[MAX_SCREEN_MODES];   // Replaces GVR's 7 entry availability table

int ScreenModeRefreshRates[MAX_SCREEN_MODES]; // Replaces GVR's 7 entry refresh rate table

int CustomScreenModeIndex = -1;

int FindScreenMode(int Width, int Height)
{
	for (int i = 0; i < (int)ScreenModes.size(); i++)
	{
		if (ScreenModes[i].Width == Width && ScreenModes[i].Height == Height) return i;
	}
	return -1;
}

bool GetCommandLineScreenSize(int* Width, int* Height)
{
	if (!*(bool*)_ArgManager_Width || !*(bool*)_ArgManager_Height) return false;

	*Width = atoi((char*)_ArgManager_WidthValue);
	*Height = atoi((char*)_ArgManager_HeightValue);
	return *Width > 0 && *Height > 0;
}

// Every mode D3D reported (eInitEnginePlat fills a {Width, Height, RefreshRate} list), each size once, smallest first.
void BuildScreenModeList()
{
	ScreenModes.clear();

	int* Mode = *(int**)_DisplayModes;
	int* End = *(int**)_DisplayModesEnd;

	for (; Mode && Mode < End; Mode += 3)
	{
		if (Mode[0] < 640 || Mode[1] < 480) continue;

		int Index = FindScreenMode(Mode[0], Mode[1]);
		if (Index == -1) ScreenModes.push_back({ Mode[0], Mode[1], Mode[2] });
		else if (Mode[2] > ScreenModes[Index].RefreshRate) ScreenModes[Index].RefreshRate = Mode[2];
	}

	if (ScreenModes.empty()) ScreenModes.push_back({ 800, 600, 0 });

	std::sort(ScreenModes.begin(), ScreenModes.end(), [](const ScreenMode& a, const ScreenMode& b)
		{
			if (a.Width != b.Width) return a.Width < b.Width;
			return a.Height < b.Height;
		});

	if (ScreenModes.size() > MAX_SCREEN_MODES - 1) ScreenModes.resize(MAX_SCREEN_MODES - 1);

	// First entry follows the desktop resolution
	ScreenModes.insert(ScreenModes.begin(), { 0, 0, 0 });

	memset(ScreenModeAvailable, 0, sizeof(ScreenModeAvailable));
	memset(ScreenModeRefreshRates, 0, sizeof(ScreenModeRefreshRates));
	for (int i = 0; i < (int)ScreenModes.size(); i++)
	{
		ScreenModeAvailable[i] = 1;
		ScreenModeRefreshRates[i] = ScreenModes[i].RefreshRate;
	}
	CustomScreenModeIndex = -1;
}

// Size from -width/-height, a resized window or a saved size the display doesn't list. Added to the end of the list the first time.
void SetCustomScreenSize(int Width, int Height)
{
	if (CustomScreenModeIndex == -1)
	{
		if ((int)ScreenModes.size() >= MAX_SCREEN_MODES) return;
		ScreenModes.push_back({ Width, Height, 0 });
		CustomScreenModeIndex = (int)ScreenModes.size() - 1;
		ScreenModeAvailable[CustomScreenModeIndex] = 1;
		ScreenModeRefreshRates[CustomScreenModeIndex] = 0;
	}

	ScreenModes[CustomScreenModeIndex] = { Width, Height, 0 };
	*(int*)_g_RacingResolution = CustomScreenModeIndex;
}

// Desktop resolution of the monitor the game window is on (the primary one before the window exists)
// Read the mode saved for the desktop, the current mode is the game's own one while it runs full screen.
void GetDesktopSize(int* Width, int* Height)
{
	MONITORINFOEXA Info = {};
	Info.cbSize = sizeof(Info);
	HWND Window = *(HWND*)_hWnd;
	HMONITOR Monitor = Window ? MonitorFromWindow(Window, MONITOR_DEFAULTTOPRIMARY) : MonitorFromPoint({ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);

	DEVMODEA Mode = {};
	Mode.dmSize = sizeof(Mode);
	if (Monitor && GetMonitorInfoA(Monitor, &Info)
		&& (EnumDisplaySettingsA(Info.szDevice, ENUM_REGISTRY_SETTINGS, &Mode) || EnumDisplaySettingsA(Info.szDevice, ENUM_CURRENT_SETTINGS, &Mode))
		&& Mode.dmPelsWidth && Mode.dmPelsHeight)
	{
		*Width = Mode.dmPelsWidth;
		*Height = Mode.dmPelsHeight;
	}
	else
	{
		*Width = GetSystemMetrics(SM_CXSCREEN);
		*Height = GetSystemMetrics(SM_CYSCREEN);
	}
}

// 0x6C7B80 (GetScreenSize)
// GVR ignored the resolution option and always used -width/-height or 800x600. Use the selected mode like PC.
void __stdcall GetScreenSize_Hook(int* Width, int* Height)
{
	if (ScreenModes.empty())
	{
		if (!GetCommandLineScreenSize(Width, Height))
		{
			*Width = 800;
			*Height = 600;
		}
		return;
	}

	int Index = *(int*)_g_RacingResolution;
	if (Index < 0) Index = 0;
	if (Index >= (int)ScreenModes.size()) Index = (int)ScreenModes.size() - 1;

	if (Index == SCREENMODE_DESKTOP)
	{
		GetDesktopSize(Width, Height);
		return;
	}

	*Width = ScreenModes[Index].Width;
	*Height = ScreenModes[Index].Height;
}

// 0x53AFA3 (call to FEDrawMouseCursor), Windows cursor only
void __cdecl FEDrawMouseCursor_Hook(int, int)
{
}

int WindowMode = WINDOWMODE_FULLSCREEN;

bool IsBorderlessFullscreen()
{
	return WindowMode == WINDOWMODE_BORDERLESS_FULLSCREEN || WindowMode == WINDOWMODE_BORDERLESS_FULLSCREEN_STRETCHED;
}

bool HasMovableWindow()
{
	return WindowMode == WINDOWMODE_BORDERLESS || WindowMode == WINDOWMODE_BORDER || WindowMode == WINDOWMODE_RESIZABLE;
}

DWORD GetWindowStyleForMode()
{
	switch (WindowMode)
	{
	case WINDOWMODE_BORDER: return WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
	case WINDOWMODE_RESIZABLE: return WS_OVERLAPPEDWINDOW;
	default: return WS_POPUP;
	}
}

// Keep the comment after the value, the ini documents every setting on its line
void WriteJailbreakSetting(const char* Section, const char* Key, int Value)
{
	if (JailbreakSettingsPath.empty()) return;

	mINI::INIFile File(JailbreakSettingsPath.string());
	mINI::INIStructure Settings;
	File.read(Settings);

	std::string NewValue = std::to_string(Value);
	std::string OldValue = Settings[Section][Key];
	size_t Comment = OldValue.find("//");
	if (Comment != std::string::npos)
	{
		NewValue.append(Comment > NewValue.size() ? Comment - NewValue.size() : 1, ' ');
		NewValue += OldValue.substr(Comment);
	}

	Settings[Section][Key] = NewValue;
	File.write(Settings);
}

void SaveWindowPosition(int X, int Y)
{
	if (WindowPositionSet && X == WindowPositionX && Y == WindowPositionY) return;

	WindowPositionSet = true;
	WindowPositionX = X;
	WindowPositionY = Y;
	WriteJailbreakSetting("Display", "WindowPositionX", X);
	WriteJailbreakSetting("Display", "WindowPositionY", Y);
}

// Monitor of the window, else of the saved position, else the primary one
HMONITOR GetGameMonitor()
{
	HWND Window = *(HWND*)_hWnd;
	if (Window && IsWindowVisible(Window)) return MonitorFromWindow(Window, MONITOR_DEFAULTTOPRIMARY);
	if (WindowPositionSet)
	{
		HMONITOR Monitor = MonitorFromPoint({ WindowPositionX, WindowPositionY }, MONITOR_DEFAULTTONULL);
		if (Monitor) return Monitor;
	}
	return MonitorFromPoint({ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
}

// Outer window rectangle for a back buffer size
RECT GetWindowRectForMode(int Width, int Height)
{
	MONITORINFO Info = { sizeof(Info) };
	GetMonitorInfoA(GetGameMonitor(), &Info);

	if (IsBorderlessFullscreen()) return Info.rcMonitor;
	if (WindowMode == WINDOWMODE_FULLSCREEN) return { Info.rcMonitor.left, Info.rcMonitor.top, Info.rcMonitor.left + Width, Info.rcMonitor.top + Height };

	RECT Rect = { 0, 0, Width, Height };
	AdjustWindowRect(&Rect, GetWindowStyleForMode(), FALSE);
	int OuterWidth = Rect.right - Rect.left;
	int OuterHeight = Rect.bottom - Rect.top;

	int X, Y;
	RECT Saved = { WindowPositionX, WindowPositionY, WindowPositionX + OuterWidth, WindowPositionY + OuterHeight };
	if (WindowPositionSet && MonitorFromRect(&Saved, MONITOR_DEFAULTTONULL))
	{
		X = WindowPositionX;
		Y = WindowPositionY;
	}
	else // Centered on the work area
	{
		X = (Info.rcWork.left + Info.rcWork.right - OuterWidth) / 2;
		Y = (Info.rcWork.top + Info.rcWork.bottom - OuterHeight) / 2;
		if (X < Info.rcWork.left) X = Info.rcWork.left;
		if (Y < Info.rcWork.top) Y = Info.rcWork.top;
	}

	return { X, Y, X + OuterWidth, Y + OuterHeight };
}

// Client area part the back buffer is shown in: the whole client area, or the back buffer's aspect ratio centered in it (borderless full screen)
RECT GetPresentRect(HWND Window)
{
	RECT Client = {};
	if (Window) GetClientRect(Window, &Client);
	if (WindowMode != WINDOWMODE_BORDERLESS_FULLSCREEN) return Client;

	int ClientWidth = Client.right - Client.left;
	int ClientHeight = Client.bottom - Client.top;
	int Width = *(int*)_BackBufferWidth;
	int Height = *(int*)_BackBufferHeight;
	if (ClientWidth <= 0 || ClientHeight <= 0 || Width <= 0 || Height <= 0) return Client;

	int PresentWidth = ClientWidth;
	int PresentHeight = (int)((long long)ClientWidth * Height / Width);
	if (PresentHeight > ClientHeight)
	{
		PresentHeight = ClientHeight;
		PresentWidth = (int)((long long)ClientHeight * Width / Height);
	}

	int X = Client.left + (ClientWidth - PresentWidth) / 2;
	int Y = Client.top + (ClientHeight - PresentHeight) / 2;
	return { X, Y, X + PresentWidth, Y + PresentHeight };
}

D3DDevicePresent D3DDevice_Present;

// IDirect3DDevice9::Present (every present call goes through the device vtable)
HRESULT __stdcall D3DDevice_Present_Hook(void* Device, const RECT* SourceRect, const RECT* DestRect, HWND DestWindowOverride, const void* DirtyRegion)
{
	RECT PresentRect;
	if (!DestRect && WindowMode == WINDOWMODE_BORDERLESS_FULLSCREEN)
	{
		PresentRect = GetPresentRect(DestWindowOverride ? DestWindowOverride : *(HWND*)_hWnd);
		DestRect = &PresentRect;
	}
	return D3DDevice_Present(Device, SourceRect, DestRect, DestWindowOverride, DirtyRegion);
}

void HookD3DDevicePresent()
{
	void* Device = *(void**)_g_D3DDevice;
	if (!Device) return;

	void** VTable = *(void***)Device;
	if (VTable[17] == D3DDevice_Present_Hook) return;
	D3DDevice_Present = (D3DDevicePresent)VTable[17];
	injector::WriteMemory<void*>(&VTable[17], D3DDevice_Present_Hook, true);
}

bool ApplyingWindowMode; // Window size changes made here aren't the user's

void ApplyWindowMode(int Width, int Height)
{
	HWND Window = *(HWND*)_hWnd;
	if (!Window) return;

	ApplyingWindowMode = true;

	// Recalculate the frame even when the style is already right: a style set while the device was in exclusive full screen
	// got no frame (DXVK's full screen window procedure answers WM_NCCALCSIZE with no border), leaving a borderless window
	DWORD Style = GetWindowStyleForMode() | WS_VISIBLE;
	if ((DWORD)GetWindowLongA(Window, GWL_STYLE) != Style) SetWindowLongA(Window, GWL_STYLE, Style);
	SetWindowPos(Window, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);

	// Keep a maximized resizable window as it is, its size is the back buffer size already
	if (WindowMode != WINDOWMODE_RESIZABLE || !IsZoomed(Window))
	{
		RECT Rect = GetWindowRectForMode(Width, Height);
		SetWindowPos(Window, NULL, Rect.left, Rect.top, Rect.right - Rect.left, Rect.bottom - Rect.top, SWP_NOZORDER | SWP_NOACTIVATE);
	}

	// Direct3D can leave the window topmost (full screen sets it), only exclusive full screen should stay on top
	if (WindowMode != WINDOWMODE_FULLSCREEN && (GetWindowLongA(Window, GWL_EXSTYLE) & WS_EX_TOPMOST))
		SetWindowPos(Window, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

	InvalidateRect(Window, NULL, TRUE); // Black bars (borderless full screen)
	ApplyingWindowMode = false;
}

void RequestDeviceReset()
{
	*(bool*)_ResetDevice = true;
}

// A resizable window's client size becomes the custom resolution
void UpdateCustomSizeFromWindow(HWND Window)
{
	if (WindowMode != WINDOWMODE_RESIZABLE || ApplyingWindowMode || IsIconic(Window)) return;

	RECT Client;
	GetClientRect(Window, &Client);
	int Width = Client.right - Client.left;
	int Height = Client.bottom - Client.top;
	if (Width < MIN_WINDOW_WIDTH || Height < MIN_WINDOW_HEIGHT) return;
	if (Width == *(int*)_BackBufferWidth && Height == *(int*)_BackBufferHeight) return;

	SetCustomScreenSize(Width, Height);
	RequestDeviceReset();
	SaveVideoSettings();
}

WNDPROC GameWndProc;

bool WindowInSizeMove;

// Game window procedure (PCWndProc, 0x6C75C0)
LRESULT CALLBACK GameWndProc_Hook(HWND Window, UINT Message, WPARAM wParam, LPARAM lParam)
{
	switch (Message)
	{
	case WM_ENTERSIZEMOVE:
		WindowInSizeMove = true;
		break;

	case WM_EXITSIZEMOVE:
		WindowInSizeMove = false;
		if (HasMovableWindow() && !IsIconic(Window) && !IsZoomed(Window))
		{
			RECT Rect;
			GetWindowRect(Window, &Rect);
			SaveWindowPosition(Rect.left, Rect.top);
		}
		UpdateCustomSizeFromWindow(Window);
		break;

	case WM_SIZE:
		if (!WindowInSizeMove && (wParam == SIZE_MAXIMIZED || wParam == SIZE_RESTORED)) UpdateCustomSizeFromWindow(Window);
		break;

	case WM_ERASEBKGND: // Black bars around the back buffer (borderless full screen)
		if (WindowMode == WINDOWMODE_BORDERLESS_FULLSCREEN)
		{
			HDC DC = (HDC)wParam;
			RECT Client, Present = GetPresentRect(Window);
			GetClientRect(Window, &Client);
			ExcludeClipRect(DC, Present.left, Present.top, Present.right, Present.bottom);
			FillRect(DC, &Client, (HBRUSH)GetStockObject(BLACK_BRUSH));
			return TRUE;
		}
		break;

	case WM_SETCURSOR: // Hide the Windows cursor in the game window when only the in-game cursor is on
		if (CursorMode == CURSOR_INGAME && LOWORD(lParam) == HTCLIENT)
		{
			SetCursor(NULL);
			return TRUE;
		}
		break;

	case WM_GETMINMAXINFO:
		if (WindowMode == WINDOWMODE_RESIZABLE)
		{
			RECT Rect = { 0, 0, MIN_WINDOW_WIDTH, MIN_WINDOW_HEIGHT };
			AdjustWindowRect(&Rect, GetWindowStyleForMode(), FALSE);
			((MINMAXINFO*)lParam)->ptMinTrackSize = { Rect.right - Rect.left, Rect.bottom - Rect.top };
		}
		break;
	}

	return CallWindowProcA(GameWndProc, Window, Message, wParam, lParam);
}

// 0x6DD03D (eInitEnginePlat, CreateWindowExA)
// GVR made a popup at 100, 100 (or from window.txt) and took its border off after creating the device. Make it for the window mode instead.
HWND WINAPI CreateWindowExA_Hook(DWORD ExStyle, LPCSTR ClassName, LPCSTR WindowName, DWORD, int, int, int, int, HWND Parent, HMENU Menu, HINSTANCE Instance, LPVOID Param)
{
	int ScreenWidth, ScreenHeight;
	GetScreenSize_Hook(&ScreenWidth, &ScreenHeight);
	RECT Rect = GetWindowRectForMode(ScreenWidth, ScreenHeight);

	HWND Window = hb_CreateWindowExA.fun(ExStyle, ClassName, WindowName, GetWindowStyleForMode(), Rect.left, Rect.top, Rect.right - Rect.left, Rect.bottom - Rect.top, Parent, Menu, Instance, Param);
	if (Window) GameWndProc = (WNDPROC)SetWindowLongA(Window, GWL_WNDPROC, (LONG)GameWndProc_Hook);
	return Window;
}

// 0x6DD182 (eInitEnginePlat, SetWindowLongA(hWnd, GWL_STYLE, WS_VISIBLE))
LONG WINAPI ShowGameWindow_Hook(HWND, int, LONG)
{
	int Width, Height;
	GetScreenSize_Hook(&Width, &Height);
	ApplyWindowMode(Width, Height);
	HookD3DDevicePresent(); // The device is created by now
	return 0;
}

// 0x6DD968 (eRenderFrame, eResetDevice)
// Direct3D changes the window style when it leaves full screen, set it again
void ResetDevice_Hook()
{
	hb_ResetDevice.fun();
	ApplyWindowMode(*(int*)_BackBufferWidth, *(int*)_BackBufferHeight);
	HookD3DDevicePresent();

	HWND Window = *(HWND*)_hWnd;
	RECT WindowRect = {}, Client = {};
	if (Window) { GetWindowRect(Window, &WindowRect); GetClientRect(Window, &Client); }
	DebugLog("Device reset: window mode %d, style %08X, window %dx%d, client %dx%d", WindowMode, Window ? (DWORD)GetWindowLongA(Window, GWL_STYLE) : 0,
		WindowRect.right - WindowRect.left, WindowRect.bottom - WindowRect.top, Client.right, Client.bottom);
}

void SetWindowMode(int Mode)
{
	Mode %= WINDOWMODE_COUNT;
	if (Mode < 0) Mode += WINDOWMODE_COUNT;
	WindowMode = Mode;
}

// 0x6DD943 (eRenderFrame, device reset)
// Set the window up for the window mode and the new resolution.
void __fastcall GetScreenSize_ResetDevice_Hook(void* This, void*, int* Width, int* Height)
{
	hb_GetScreenSize_ResetDevice.fun(This, Width, Height);

	// The window mode option applies here too (when leaving the video options, like resolution)
	*(int*)_WindowedMode = WindowMode != WINDOWMODE_FULLSCREEN;
	ApplyWindowMode(*Width, *Height);
}

// PC value names (PC: sub_711810 load, sub_711BD0 save), resolution is saved as a size since the mode list depends on the display
VideoSetting VideoSettingsList[] =
{
	{ "g_CarEnvironmentMapEnable", (int*)_g_CarEnvironmentMapEnable },
	{ "g_RoadReflectionEnable", (int*)_g_RoadReflectionEnable },
	{ "g_MotionBlurEnable", (int*)_g_MotionBlurEnable },
	{ "g_ParticleSystemEnable", (int*)_g_ParticleSystemEnable },
	{ "g_WorldLodLevel", (int*)_g_WorldLodLevel },
	{ "g_CarLodLevel", (int*)_g_CarLodLevel },
	{ "g_FSAALevel", (int*)_g_FSAALevel },
	{ "g_RainEnable", (int*)_g_RainEnable },
	{ "g_TextureFiltering", (int*)_g_TextureFiltering },
	{ "g_PerformanceLevel", (int*)_g_PerformanceLevel },
	{ "g_VSyncOn", (int*)_g_VSyncOn },
	{ "g_ShadowDetail", (int*)_g_ShadowDetail },
	{ "g_VisualTreatment", (int*)_g_VisualTreatment },
	{ "g_ShaderDetailLevel", (int*)_g_ShaderDetailLevel },
	{ "g_Brightness", (int*)_g_Brightness },
	{ "g_AudioMode", (int*)_g_AudioMode },
};

std::filesystem::path GetVideoSettingsFile()
{
	return GetUserFilesDirectory() / "Settings.ini";
}

struct VideoSettingsStore
{
	HKEY Key = NULL;
	std::string File;
	bool IsOpen = false;

	bool Open(bool Write)
	{
		if (WriteSettingsToFile)
		{
			auto Path = GetVideoSettingsFile();
			if (Write)
			{
				std::error_code Error;
				std::filesystem::create_directories(Path.parent_path(), Error);
			}
			else if (!std::filesystem::exists(Path)) return false;

			File = Path.string();
			IsOpen = true;
		}
		else
		{
			if (Write) IsOpen = RegCreateKeyExA(HKEY_CURRENT_USER, VIDEOSETTINGS_REGISTRY_KEY, 0, NULL, 0, KEY_WRITE, NULL, &Key, NULL) == ERROR_SUCCESS;
			else IsOpen = RegOpenKeyExA(HKEY_CURRENT_USER, VIDEOSETTINGS_REGISTRY_KEY, 0, KEY_READ, &Key) == ERROR_SUCCESS;
		}
		return IsOpen;
	}

	bool Read(const char* Name, int* Value)
	{
		if (!IsOpen) return false;

		if (WriteSettingsToFile)
		{
			char Buffer[32];
			GetPrivateProfileStringA(VIDEOSETTINGS_INI_SECTION, Name, "", Buffer, sizeof(Buffer), File.c_str());
			if (!Buffer[0]) return false;

			char* End;
			long Result = strtol(Buffer, &End, 0);
			if (End == Buffer) return false;
			*Value = (int)Result;
			return true;
		}

		DWORD Type = REG_DWORD, Data = 0, Size = sizeof(Data);
		if (RegQueryValueExA(Key, Name, NULL, &Type, (BYTE*)&Data, &Size) != ERROR_SUCCESS || Type != REG_DWORD) return false;
		*Value = (int)Data;
		return true;
	}

	void Write(const char* Name, int Value)
	{
		if (!IsOpen) return;

		if (WriteSettingsToFile)
		{
			WritePrivateProfileStringA(VIDEOSETTINGS_INI_SECTION, Name, std::to_string(Value).c_str(), File.c_str());
			return;
		}

		DWORD Data = (DWORD)Value;
		RegSetValueExA(Key, Name, 0, REG_DWORD, (BYTE*)&Data, sizeof(Data));
	}

	std::string ReadText(const char* Section, const char* Name) // Section is only for the file
	{
		char Buffer[64] = {};
		DWORD Type = 0, Size = sizeof(Buffer) - 1;
		if (!IsOpen) return "";
		if (WriteSettingsToFile) GetPrivateProfileStringA(Section, Name, "", Buffer, sizeof(Buffer), File.c_str());
		else if (RegQueryValueExA(Key, Name, NULL, &Type, (BYTE*)Buffer, &Size) != ERROR_SUCCESS || Type != REG_SZ) return "";
		return Buffer;
	}

	void WriteText(const char* Section, const char* Name, const char* Text)
	{
		if (!IsOpen) return;
		if (WriteSettingsToFile) WritePrivateProfileStringA(Section, Name, Text, File.c_str());
		else RegSetValueExA(Key, Name, 0, REG_SZ, (const BYTE*)Text, (DWORD)strlen(Text) + 1);
	}

	bool ReadInt(const char* Section, const char* Name, int* Value) // Section is only for the file
	{
		if (!IsOpen) return false;
		if (!WriteSettingsToFile)
		{
			DWORD Type = REG_DWORD, Data = 0, Size = sizeof(Data);
			if (RegQueryValueExA(Key, Name, NULL, &Type, (BYTE*)&Data, &Size) != ERROR_SUCCESS || Type != REG_DWORD) return false;
			*Value = (int)Data;
			return true;
		}
		std::string Text = ReadText(Section, Name);
		if (Text.empty()) return false;
		char* End;
		long Result = strtol(Text.c_str(), &End, 0);
		if (End == Text.c_str()) return false;
		*Value = (int)Result;
		return true;
	}

	void WriteInt(const char* Section, const char* Name, int Value)
	{
		if (!IsOpen) return;
		if (WriteSettingsToFile) WritePrivateProfileStringA(Section, Name, std::to_string(Value).c_str(), File.c_str());
		else
		{
			DWORD Data = (DWORD)Value;
			RegSetValueExA(Key, Name, 0, REG_DWORD, (BYTE*)&Data, sizeof(Data));
		}
	}

	~VideoSettingsStore()
	{
		if (Key) RegCloseKey(Key);
	}
};

bool LoadStoredSetting(const char* Section, const char* Name, int* Value)
{
	VideoSettingsStore Store;
	return Store.Open(false) && Store.ReadInt(Section, Name, Value);
}

void SaveStoredSetting(const char* Section, const char* Name, int Value)
{
	VideoSettingsStore Store;
	if (Store.Open(true)) Store.WriteInt(Section, Name, Value);
}

std::string LoadLanguageSetting()
{
	VideoSettingsStore Store;
	return Store.Open(false) ? Store.ReadText("Interface", "Language") : "";
}

void SaveLanguageSetting(const char* Language)
{
	VideoSettingsStore Store;
	if (Store.Open(true)) Store.WriteText("Interface", "Language", Language);
}

// 0x0 is the desktop resolution, a size the display doesn't list is a custom one
void SelectScreenMode(int Width, int Height)
{
	if (Width <= 0 || Height <= 0)
	{
		*(int*)_g_RacingResolution = SCREENMODE_DESKTOP;
		return;
	}

	int Index = FindScreenMode(Width, Height);
	if (Index > SCREENMODE_DESKTOP && Index != CustomScreenModeIndex) *(int*)_g_RacingResolution = Index;
	else SetCustomScreenSize(Width, Height);
}

// ResX and ResY go together: any of them negative = from the registry or Settings.ini, any of them 0 = desktop resolution
bool IsDisplayResolutionFromIni()
{
	return DisplayResX >= 0 && DisplayResY >= 0;
}

bool IsDisplayResolutionDesktop()
{
	return DisplayResX == 0 || DisplayResY == 0;
}

void LoadVideoSettings()
{
	VideoSettingsStore Store;
	bool Loaded = Store.Open(false);

	if (Loaded)
	{
		for (auto& Setting : VideoSettingsList) Store.Read(Setting.Name, Setting.Value);
	}

	// -width and -height win (custom size), then the ini, then the saved settings. The desktop resolution is the default.
	int Width = 0, Height = 0;
	if (GetCommandLineScreenSize(&Width, &Height)) SetCustomScreenSize(Width, Height);
	else
	{
		if (IsDisplayResolutionFromIni())
		{
			Width = IsDisplayResolutionDesktop() ? 0 : DisplayResX;
			Height = IsDisplayResolutionDesktop() ? 0 : DisplayResY;
		}
		else if (!(Loaded && Store.Read("g_ResolutionWidth", &Width) && Store.Read("g_ResolutionHeight", &Height)))
		{
			Width = 0;
			Height = 0;
		}
		SelectScreenMode(Width, Height);
	}

	// -windowed and -fullscreen win, then the ini, then the saved settings. Full screen is the default.
	int Mode = WINDOWMODE_FULLSCREEN;
	if (*(bool*)_ArgManager_Windowed) Mode = WINDOWMODE_BORDER;
	else if (*(bool*)_ArgManager_FullScreen) Mode = WINDOWMODE_FULLSCREEN;
	else if (DisplayWindowMode >= 0) Mode = DisplayWindowMode;
	else if (Loaded) Store.Read("WindowMode", &Mode);
	SetWindowMode(Mode);
	*(int*)_WindowedMode = WindowMode != WINDOWMODE_FULLSCREEN;
}

void SaveVideoSettings()
{
	VideoSettingsStore Store;
	if (!Store.Open(true)) return;

	for (auto& Setting : VideoSettingsList) Store.Write(Setting.Name, *Setting.Value);

	// Resolution and window mode go where they were loaded from
	int Width = 0, Height = 0;
	if (*(int*)_g_RacingResolution != SCREENMODE_DESKTOP) GetScreenSize_Hook(&Width, &Height);
	if (IsDisplayResolutionFromIni())
	{
		bool Desktop = Width == 0 || Height == 0;
		if (Desktop != IsDisplayResolutionDesktop() || (!Desktop && (Width != DisplayResX || Height != DisplayResY)))
		{
			WriteJailbreakSetting("Display", "ResX", DisplayResX = Width);
			WriteJailbreakSetting("Display", "ResY", DisplayResY = Height);
		}
	}
	else
	{
		Store.Write("g_ResolutionWidth", Width);
		Store.Write("g_ResolutionHeight", Height);
	}

	if (DisplayWindowMode >= 0)
	{
		if (WindowMode != DisplayWindowMode) WriteJailbreakSetting("Display", "WindowMode", DisplayWindowMode = WindowMode);
	}
	else Store.Write("WindowMode", WindowMode);
}

// 0x6DCDEA (eInitEnginePlat, LoadDisplayConfig)
// GVR sets fixed cabinet settings here, PC loads its saved settings after them.
// The device limits are GVR's low defaults until eInitEnginePlat reads the device (sub_6D8810), so the engine starts up with the settings clamped to them
// (it crashes with some of them higher), the saved ones are applied again after the device is read (EngineInit_ClampVideoOptions_Hook).
void LoadDisplayConfig_Hook()
{
	hb_LoadDisplayConfig.fun();
	BuildScreenModeList();
	LoadVideoSettings();
	ClampVideoOptions();
}

// 0x6DD1FD (eInitEnginePlat, ClampVideoOptions after reading the device limits)
void EngineInit_ClampVideoOptions_Hook()
{
	VideoSettingsStore Store;
	if (Store.Open(false))
	{
		for (auto& Setting : VideoSettingsList) Store.Read(Setting.Name, Setting.Value);
	}
	hb_EngineInit_ClampVideoOptions.fun();
}

// 0x6DD973 (eRenderFrame, sub_6CD210)
// PC sets the texture quality from the world detail every frame (ePlatformDisplayFrame), GVR set it once for the cabinet (LoadDisplayConfig, half size textures).
void __cdecl eRenderFrame_TextureLod_Hook()
{
	hb_eRenderFrame_TextureLod.fun();

	switch (*(int*)_g_WorldLodLevel)
	{
	case 0:
		*(int*)_WorldLodLow = 1;
		*(int*)_TextureMipSkip = 3;
		break;
	case 1:
		*(int*)_WorldLodLow = 1;
		*(int*)_TextureMipSkip = 2;
		break;
	case 2:
		*(int*)_TextureMipSkip = 1;
		*(int*)_WorldLodLow = 0;
		break;
	case 3:
		*(int*)_TextureMipSkip = 0;
		*(int*)_WorldLodLow = 0;
		break;
	}
}

bool IsVideoSettingID(int ID)
{
	return ID == DAL_OPTIONS_AUDIO_MODE || (ID >= DAL_OPTIONS_SAVE_VIDEO_SETTINGS && ID <= DAL_OPTIONS_BRIGHTNESS);
}

// --- Widescreen ---

// Widescreen is on by default with the HUD fix (boot, splash screen, new profiles)
bool GetDefaultWidescreen()
{
	return FixHUD != FIXHUD_OFF;
}

// The widescreen option (DAL 5054): the profile's, always on with FixHUD = 2
bool IsWidescreen()
{
	if (FixHUD == FIXHUD_FORCE) return true;

	UserProfile* Profile = GetUserProfile(0);
	if (!Profile) return GetDefaultWidescreen();

	bool& WideScreen = Profile->mOptionsSettings.TheVideoSettings.WideScreen;

	// The boot profile is empty until a profile is made or loaded (loading and splash screens), give it the default once
	static UserProfile* DefaultedProfile;
	if (Profile != DefaultedProfile)
	{
		DefaultedProfile = Profile;
		WideScreen = GetDefaultWidescreen();
	}

	return WideScreen;
}

bool IsRacing()
{
	return *(int*)_GameFlowManagerState == GAMEFLOW_STATE_RACING;
}

// FixHUD: the FE, the HUD and the raindrops on the screen keep their 4:3 shape on wider screens
bool IsHUDFixed()
{
	return FixHUD != FIXHUD_OFF;
}

// The widescreen option for the fixed HUD: its widescreen scripts move it to the screen sides, off keeps the 4:3 layout
bool IsHUDWidescreen()
{
	return IsHUDFixed() && IsWidescreen();
}

void SetWidescreen(bool Widescreen)
{
	UserProfile* Profile = GetUserProfile(0);
	if (Profile) Profile->mOptionsSettings.TheVideoSettings.WideScreen = Widescreen;
}

float* GetCurrentTimeOfDay()
{
	eTimeOfDayLighting* TestTOD = *(eTimeOfDayLighting**)_eTimeOfDayLighting;
	return TestTOD ? &TestTOD->CurrentTimeOfDay : NULL;
}

// --- Time of Night ---
// Nothing in Carbon reads eTimeOfDayLighting's blended lighting (MW's shaders did), so [Display] TimeOfDayLighting makes the time move the brightness
// the renderer does use, like Extra Options (fog brightness) and Archie's NFSC_TimeOfNight (world, car and reflection brightness): night at 0,
// the game's look at [TimeOfDay] GameLook, morning at 1. The fog keeps the zone's colour, darker at night, brighter and greyer in the morning.
// The values are in TimeOfDayValues ([TimeOfDay]).

TimeOfDayBrightness GameBrightness; // Constants the game only reads, saved at install

// Night at 0, Look (1 is the game's look for brightness) at GameLook, Morning at 1
float GetTimeOfDayCurve(float TimeOfDay, float Night, float Morning, float Look)
{
	float GameLook = TimeOfDayValues.GameLook;
	TimeOfDay = min(max(TimeOfDay, 0.0f), 1.0f);
	if (TimeOfDay < GameLook) return Night + (Look - Night) * TimeOfDay / GameLook;
	return Look + (Morning - Look) * (TimeOfDay - GameLook) / (1.0f - GameLook);
}

// The time when the lighting follows it: in the world (races and free roam), not in the front end
eTimeOfDayLighting* GetTimeOfDayLightingInWorld()
{
	if (*(int*)_GameFlowManagerState != GAMEFLOW_STATE_RACING) return NULL;
	return *(eTimeOfDayLighting**)_eTimeOfDayLighting;
}



// Render setup, every frame: the zone fog's colour (Fog: r, g, b, a, then distances)
static void __fastcall SetFog_Hook(float* Fog, void*, void* Effect)
{
	eTimeOfDayLighting* TOD = GetTimeOfDayLightingInWorld();
	if (TOD)
	{
		float Scale = GetTimeOfDayCurve(TOD->CurrentTimeOfDay, TimeOfDayValues.FogMin, TimeOfDayValues.FogMax);
		float Grey = GetTimeOfDayCurve(TOD->CurrentTimeOfDay, TimeOfDayValues.FogGreyMin, TimeOfDayValues.FogGreyMax, 0.0f);
		float Average = (Fog[0] + Fog[1] + Fog[2]) / 3.0f;
		for (int i = 0; i < 3; i++) Fog[i] = min(max((Fog[i] + (Average - Fog[i]) * Grey) * Scale, 0.0f), 1.0f);
	}
	((void(__thiscall*)(float*, void*))SETFOG)(Fog, Effect);
}

// [Display] RandomTimeOfDay: a random time for every race without its own time (TimeOfDay attribute under 0) and every free roam
bool TimeOfDaySetByRace; // SetCurrentTimeOfDay ran in the setup being watched
bool TimeOfDayPickedForLoad; // The time was chosen before the world loads

void SetTimeOfDayPicked()
{
	if (*(int*)_GameFlowManagerState != GAMEFLOW_STATE_RACING) TimeOfDayPickedForLoad = true; // In the world, it's for this load only
}

void SetRandomTimeOfDay(const char* Reason)
{
	static std::mt19937 Random(std::random_device{}());
	eTimeOfDayLighting* TOD = *(eTimeOfDayLighting**)_eTimeOfDayLighting;
	if (!TOD) return;
	TOD->CurrentTimeOfDay = std::uniform_real_distribution<float>(TimeOfDayValues.RandomMin, TimeOfDayValues.RandomMax)(Random);
	DebugLog("Time of day: random %.2f (%s)", TOD->CurrentTimeOfDay, Reason);
}

static void __cdecl SetCurrentTimeOfDay_Hook(float TimeOfDay)
{
	TimeOfDaySetByRace = true;
	((void(__cdecl*)(float))SETCURRENTTIMEOFDAY)(TimeOfDay);
}

// Game_JumpToCarLot and Game_DoSafeHouseIntro set 0, the darkest night with TimeOfDayLighting
static void __cdecl SetCurrentTimeOfDay_FreeRoam(float)
{
	SetRandomTimeOfDay("free roam");
	SetTimeOfDayPicked();
}


void InstallTimeOfDay()
{
	GameBrightness = { *(float*)_MainViewBrightness, *(float*)_CarEnvMapBrightness, *(float*)_RoadReflectionBrightness, *(float*)_CarSHBrightness,
		*(float*)_CarEnvMapSceneryBrightness };
	if (TimeOfDayLighting)
	{
		DWORD OldProtect;
		VirtualProtect((void*)_CarSHBrightness, 4, PAGE_EXECUTE_READWRITE, &OldProtect); // .rdata
		for (DWORD Immediate : WorldBrightnessImmediates) VirtualProtect((void*)Immediate, 4, PAGE_EXECUTE_READWRITE, &OldProtect); // Written every frame
	}
	if (TimeOfDayLighting)
	{
		injector::MakeCALL(SETFOG_CALL, SetFog_Hook, true);
	}
	if (TimeOfDayLighting || RandomTimeOfDay || StopTimeOfDayWhenPaused || TimeOfDayPreview)
	{
		injector::MakeCALL(ETIMEOFDAYLIGHTING_UPDATETIME_CALL, eTimeOfDayLighting_UpdateTime_Hook, true);
		injector::WriteMemory<float>(ETIMEOFDAYLIGHTING_UPDATETIME_FE_LIMIT, 0.0f, true); // The hook keeps the clock in [TimeOfDay]'s limits
		injector::WriteMemory<float>(ETIMEOFDAYLIGHTING_UPDATETIME_WORLD_LIMIT, 0.0f, true);
	}

	if (RandomTimeOfDay)
	{
		injector::MakeCALL(SETUPTIMEOFDAY_CALL_STARTUPRACE, GRaceParameters_SetupTimeOfDay_Hook, true);
		injector::MakeCALL(SETUPTIMEOFDAY_CALL_2, GRaceParameters_SetupTimeOfDay_Hook, true);
		injector::MakeCALL(SETCURRENTTIMEOFDAY_CALL_SETUP, SetCurrentTimeOfDay_Hook, true);
		injector::MakeCALL(SETCURRENTTIMEOFDAY_CALL_LUA, SetCurrentTimeOfDay_Hook, true);
		injector::WriteMemory<void*>(LUA_GAME_SETTIMEOFDAY_PUSH + 1, Game_SetTimeOfDay_Hook, true);
		injector::MakeCALL(SETCURRENTTIMEOFDAY_CALL_CARLOT, SetCurrentTimeOfDay_FreeRoam, true);
		injector::MakeCALL(SETCURRENTTIMEOFDAY_CALL_SAFEHOUSE, SetCurrentTimeOfDay_FreeRoam, true);
	}
}
