#include "stdafx.h"
#include "Screenshot.h"
#include "Settings.h"
#include "VideoSettings.h"
#include "DebugLog.h"
#include "GlobalVariables.h"

// D3DXIMAGE_FILEFORMAT
enum D3DXImageFileFormat
{
	D3DXIFF_BMP = 0,
	D3DXIFF_JPG = 1,
	D3DXIFF_TGA = 2,
	D3DXIFF_PNG = 3,
	D3DXIFF_DDS = 4,
	D3DXIFF_PPM = 5,
	D3DXIFF_DIB = 6,
	D3DXIFF_HDR = 7,
	D3DXIFF_PFM = 8,
};

struct ScreenshotFormatInfo
{
	int Format; // D3DXImageFileFormat
	const char* Extension;
};

// [Misc] ScreenshotFormat, every format D3DXSaveSurfaceToFile writes
static const ScreenshotFormatInfo ScreenshotFormats[] =
{
	{ D3DXIFF_JPG, "jpg" }, // SCREENSHOTFORMAT_JPG, the game's
	{ D3DXIFF_PNG, "png" },
	{ D3DXIFF_BMP, "bmp" },
	{ D3DXIFF_TGA, "tga" },
	{ D3DXIFF_DDS, "dds" },
	{ D3DXIFF_DIB, "dib" },
	{ D3DXIFF_PPM, "ppm" },
	{ D3DXIFF_HDR, "hdr" },
	{ D3DXIFF_PFM, "pfm" },
};
static_assert(sizeof(ScreenshotFormats) / sizeof(ScreenshotFormats[0]) == NUM_SCREENSHOTFORMATS, "ScreenshotFormats");

static std::filesystem::path GetPicturesDirectory()
{
	char Path[MAX_PATH];
	if (SHGetFolderPathA(NULL, CSIDL_MYPICTURES | CSIDL_FLAG_CREATE, NULL, 0, Path) != S_OK) return GameDirectory;
	return Path;
}

// [Misc] ScreenshotLocation: the folder, empty for the game's (its prefix, the game folder)
static std::filesystem::path GetScreenshotDirectory()
{
	switch (ScreenshotLocation)
	{
	case SCREENSHOTLOCATION_GAME_SCREENSHOTS: return GameDirectory / "Screenshots";
	case SCREENSHOTLOCATION_USERFILES: return GetUserFilesDirectory() / "Screenshots"; // Documents\<SaveFolder> or the same in CustomUserFilesDirectoryInGameDir's folder, next to Settings.ini
	case SCREENSHOTLOCATION_PICTURES: return GetPicturesDirectory();
	case SCREENSHOTLOCATION_PICTURES_SAVEFOLDER: return GetPicturesDirectory() / SaveFolderName;
	default: return {};
	}
}

// The first number no screenshot uses in any format: one sequence for every format, a converted copy (nfscarbon000.jpg -> .png) keeps its number
static bool IsScreenshotNumberUsed(const std::string& Base, int Number)
{
	char FileName[MAX_PATH];
	for (const ScreenshotFormatInfo& Format : ScreenshotFormats)
	{
		sprintf_s(FileName, "%snfscarbon%03d.%s", Base.c_str(), Number, Format.Extension);
		if (GetFileAttributesA(FileName) != INVALID_FILE_ATTRIBUTES) return true;
	}
	return false;
}

static bool SaveScreenshotAs(const std::string& Base, const ScreenshotFormatInfo& Format)
{
	int Number = 0;
	while (Number < 999999 && IsScreenshotNumberUsed(Base, Number)) Number++;

	char FileName[MAX_PATH];
	sprintf_s(FileName, "%snfscarbon%03d.%s", Base.c_str(), Number, Format.Extension);

	HRESULT Result = D3DXSaveSurfaceToFileA_Game(FileName, Format.Format, *(void**)_ScreenshotSurface, nullptr, nullptr);
	DebugLog("Screenshot: %s (0x%08X)", FileName, Result);
	return SUCCEEDED(Result);
}

// 0x6C6270 (SaveScreenshot, from eRenderFrame): the folder ([Misc] ScreenshotLocation, made when missing) and format ([Misc] ScreenshotFormat) of screenshots,
// at most one every ScreenshotDelay ms (a held key or a key that bounces)
int __cdecl SaveScreenshot_Hook(const char* Prefix)
{
	static ULONGLONG LastScreenshotTime;
	static bool ScreenshotTaken;
	ULONGLONG Now = GetTickCount64();
	if (ScreenshotTaken && Now - LastScreenshotTime < (ULONGLONG)ScreenshotDelay) return 0;
	ScreenshotTaken = true;
	LastScreenshotTime = Now;

	std::string Base = Prefix;
	std::filesystem::path Directory = GetScreenshotDirectory();
	if (!Directory.empty())
	{
		std::error_code Error;
		std::filesystem::create_directories(Directory, Error);
		if (Error) DebugLog("Screenshot: can't make %s (%s)", Directory.string().c_str(), Error.message().c_str());
		else Base = Directory.string() + "\\";
	}

	if (SaveScreenshotAs(Base, ScreenshotFormats[ScreenshotFormat])) return 0;
	if (ScreenshotFormat != SCREENSHOTFORMAT_JPG && SaveScreenshotAs(Base, ScreenshotFormats[SCREENSHOTFORMAT_JPG])) return 0; // The format failed, keep the screenshot as the game's JPG
	return -1;
}
