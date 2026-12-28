#include <windows.h>
#include <commctrl.h>
#include <gdiplus.h>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <windowsx.h>
#include <shellapi.h>
#include <shlwapi.h>

#include <mfapi.h>
#include <mfmediaengine.h>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "Mfplat.lib")
#pragma comment(lib, "Mfuuid.lib")

#define REPAINT_DEBOUNCE 500
#define WM_MEDIA_ENGINE_EVENT (WM_USER + 1)

using namespace Gdiplus;
using std::wstring;
using std::vector;

#ifndef IDI_PHOTOVIEWER
#define IDI_PHOTOVIEWER 107
#endif

#ifndef BS_NOFOCUS
#define BS_NOFOCUS 0x00008000L
#endif

enum {
	ID_OPEN = 1001,
	ID_COPY,
	ID_PREV,
	ID_NEXT,
	ID_ZOOM_RESET,
	ID_RELOAD_MEDIA,
	ID_ABOUT_WINDOW,

	ID_PLAY_PAUSE = 1101,
	ID_MEDIA_BEGIN,
	ID_MEDIA_REW,
	ID_MEDIA_FWD,
	ID_MEDIA_REPEAT,

	ID_FILTER_TYPE_PHOTO = 1201,
	ID_FILTER_TYPE_VIDEO,
	ID_FILTER_TYPE_AUDIO,
};

enum class MediaType {
	None,
	Image,
	Video,
	Audio
};

class MediaEngineNotify : public IMFMediaEngineNotify {
	long m_cRef = 1;
	HWND m_hwnd;
public:
	MediaEngineNotify(HWND hwnd) : m_hwnd(hwnd) {}
	STDMETHODIMP QueryInterface(REFIID riid, void** ppv) override {
		if (__uuidof(IMFMediaEngineNotify) == riid || __uuidof(IUnknown) == riid) {
			*ppv = static_cast<IMFMediaEngineNotify*>(this);
			AddRef();
			return S_OK;
		}
		*ppv = nullptr;
		return E_NOINTERFACE;
	}
	STDMETHODIMP_(ULONG) AddRef() override { return InterlockedIncrement(&m_cRef); }
	STDMETHODIMP_(ULONG) Release() override {
		long cRef = InterlockedDecrement(&m_cRef);
		if (cRef == 0) { delete this; return 0; }
		return cRef;
	}

	STDMETHODIMP EventNotify(DWORD event, DWORD_PTR param1, DWORD param2) override {
		PostMessageW(m_hwnd, WM_MEDIA_ENGINE_EVENT, event, 0);
		return S_OK;
	}
};

struct AppState {
	ULONG_PTR gdipToken = 0;
	Image* currentImage = nullptr;
	vector<wstring> files;
	int currentIndex = -1;

	float zoom = 1.0f;
	float baseZoom = 1.0f;
	float panX = 0.0f;
	float panY = 0.0f;

	HWND hZoomSlider = nullptr;
	bool userResetZoom = false;

	bool    isRButtonDown = false;
	POINT   dragStart{};
	float   panStartX = 0.0f;
	POINT   gestureLastPoint{};
	float   panStartY = 0.0f;
	wstring currentFilePath;
	wstring currentDirectory;
	Bitmap* pBackBuffer = nullptr;
	int bufferWidth = 0;
	int bufferHeight = 0;
	int resizeEventCount = 0;

	MediaType currentType = MediaType::None;
	IMFMediaEngine* mediaEngine = nullptr;

	HWND hVideoWnd = nullptr;
	HWND hPlayBtn = nullptr;
	HWND hPrevBtn = nullptr;
	HWND hRewBtn = nullptr;
	HWND hFwdBtn = nullptr;
	HWND hRepeatBtn = nullptr;
	HWND hScrubTrackbar = nullptr;
	HWND hTimeStatic = nullptr;
	HWND hNoMediaLabel = nullptr;

	bool repeatMedia = false;
	bool isScrubbing = false;

	bool filterPhoto = true;
	bool filterVideo = true;
	bool filterAudio = true;
};

struct AboutData {
	std::wstring body;
	HICON hIcon;
};

INT_PTR CALLBACK AboutProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_INITDIALOG: {
		AboutData* data = reinterpret_cast<AboutData*>(lParam);
		SetDlgItemTextW(hDlg, 110, data->body.c_str());
		return TRUE;
	}
	case WM_COMMAND:
		if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
			EndDialog(hDlg, LOWORD(wParam));
			return TRUE;
		}
		break;
	}
	return FALSE;
}

void ShowCustomAbout(HWND hParent, std::wstring body) {
	AboutData data = { body, nullptr };

	DialogBoxParamW(GetModuleHandleW(nullptr),
		MAKEINTRESOURCEW(103),
		hParent,
		AboutProc,
		reinterpret_cast<LPARAM>(&data));
}

AppState g_app;

MediaType GetMediaType(const wstring& filePath) {
	PCWSTR pszExt = PathFindExtensionW(filePath.c_str());
	if (!pszExt) return MediaType::None;

	wstring ext = pszExt;
	for (auto& c : ext) c = towlower(c);

	if (ext == L".jpg" || ext == L".jpeg" || ext == L".png" ||
		ext == L".bmp" || ext == L".gif" || ext == L".tif" || ext == L".tiff") {
		return MediaType::Image;
	}
	if (ext == L".mp4" || ext == L".mkv" || ext == L".mov" || ext == L".avi") {
		return MediaType::Video;
	}
	if (ext == L".mp3" || ext == L".wav" || ext == L".m4a") {
		return MediaType::Audio;
	}
	return MediaType::None;
}

void ResetZoom(HWND hwnd) {
	if (g_app.currentType != MediaType::Image) return;

	g_app.userResetZoom = true;
	g_app.zoom = g_app.baseZoom;
	g_app.panX = g_app.panY = 0.0f;

	if (g_app.hZoomSlider)
		SendMessage(g_app.hZoomSlider, TBM_SETPOS, TRUE, 100);

	InvalidateRect(hwnd, nullptr, TRUE);
	SetFocus(hwnd);
}

void SetCurrentFilePath(const wstring& filePath) {
	g_app.currentFilePath = filePath;
	auto pos = filePath.find_last_of(L"\\/");
	if (pos != wstring::npos) {
		g_app.currentDirectory = filePath.substr(0, pos);
	}
	else {
		g_app.currentDirectory = L"";
	}
}

void RecomputeBaseZoom(HWND hwnd) {
	if (!g_app.currentImage) return;

	RECT rc;
	GetClientRect(hwnd, &rc);

	int sliderHeight = 30;
	rc.bottom -= sliderHeight;

	int imgW = g_app.currentImage->GetWidth();
	int imgH = g_app.currentImage->GetHeight();

	float clientW = (float)(rc.right - rc.left);
	float clientH = (float)(rc.bottom - rc.top);

	float fitScale = min(clientW / imgW, clientH / imgH);

	if (imgW > clientW || imgH > clientH) {
		g_app.baseZoom = fitScale;
	}
	else {
		g_app.baseZoom = 1.0f;
	}

	if (g_app.zoom < 0.01f) g_app.zoom = g_app.baseZoom;
}

void CleanUpCurrentMedia() {
	if (g_app.currentImage) {
		delete g_app.currentImage;
		g_app.currentImage = nullptr;
	}
	if (g_app.mediaEngine) {
		g_app.mediaEngine->Shutdown();
		g_app.mediaEngine->Release();
		g_app.mediaEngine = nullptr;
	}
	g_app.currentType = MediaType::None;
}

void UpdateControlVisibility(HWND hwnd) {
	int showImage = (g_app.currentType == MediaType::Image) ? SW_SHOW : SW_HIDE;
	int showVideo = (g_app.currentType == MediaType::Video) ? SW_SHOW : SW_HIDE;
	int showMediaControls = (g_app.currentType == MediaType::Video || g_app.currentType == MediaType::Audio) ? SW_SHOW : SW_HIDE;
	int showNoMediaLabel = (g_app.currentType == MediaType::None) ? SW_SHOW : SW_HIDE;

	ShowWindow(g_app.hZoomSlider, showImage);

	ShowWindow(g_app.hVideoWnd, showVideo);
	ShowWindow(g_app.hPlayBtn, showMediaControls);
	ShowWindow(g_app.hPrevBtn, showMediaControls);
	ShowWindow(g_app.hRewBtn, showMediaControls);
	ShowWindow(g_app.hFwdBtn, showMediaControls);
	ShowWindow(g_app.hRepeatBtn, showMediaControls);
	ShowWindow(g_app.hScrubTrackbar, showMediaControls);
	ShowWindow(g_app.hTimeStatic, showMediaControls);
	ShowWindow(g_app.hNoMediaLabel, showNoMediaLabel);
}

void UpdateMenu(HWND hwnd) {
	HMENU hOldMenu = GetMenu(hwnd);
	if (hOldMenu) {
		DestroyMenu(hOldMenu);
	}

	HMENU hMenu = CreateMenu();
	HMENU hFile = CreatePopupMenu();
	HMENU hFilter = CreatePopupMenu();

	AppendMenuW(hFile, MF_STRING, ID_OPEN, L"&Open...");
	AppendMenuW(hFile, MF_STRING, ID_COPY, L"&Copy");
	AppendMenuW(hFile, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(hFile, MF_STRING, ID_PREV, L"&Previous");
	AppendMenuW(hFile, MF_STRING, ID_NEXT, L"&Next");
	AppendMenuW(hFile, MF_STRING, ID_RELOAD_MEDIA, L"&Reload Media");


	if (g_app.currentDirectory.empty()) {
		EnableMenuItem(hFile, ID_PREV, MF_DISABLED);
		EnableMenuItem(hFile, ID_NEXT, MF_DISABLED);
		EnableMenuItem(hFile, ID_RELOAD_MEDIA, MF_DISABLED);
	}
	else {
		EnableMenuItem(hFile, ID_PREV, MF_ENABLED);
		EnableMenuItem(hFile, ID_NEXT, MF_ENABLED);
		EnableMenuItem(hFile, ID_RELOAD_MEDIA, MF_ENABLED);
	}

	AppendMenuW(hFilter, MF_STRING | (g_app.filterPhoto ? MF_CHECKED : MF_UNCHECKED), ID_FILTER_TYPE_PHOTO, L"&Photo");
	AppendMenuW(hFilter, MF_STRING | (g_app.filterVideo ? MF_CHECKED : MF_UNCHECKED), ID_FILTER_TYPE_VIDEO, L"&Video");
	AppendMenuW(hFilter, MF_STRING | (g_app.filterAudio ? MF_CHECKED : MF_UNCHECKED), ID_FILTER_TYPE_AUDIO, L"&Audio");


	AppendMenuW(hFile, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(hFile, MF_STRING, ID_ZOOM_RESET, L"&Reset Zoom");


	if (g_app.currentType == MediaType::Image) {
		EnableMenuItem(hFile, ID_ZOOM_RESET, MF_ENABLED);
		EnableMenuItem(hFile, ID_COPY, MF_ENABLED);
	}
	else {
		EnableMenuItem(hFile, ID_ZOOM_RESET, MF_DISABLED);
		EnableMenuItem(hFile, ID_COPY, MF_DISABLED);
	}


	AppendMenuW(hFile, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(hFile, MF_STRING, ID_ABOUT_WINDOW, L"&About");

	AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hFile, L"&File");
	AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hFilter, L"&Filter");


	SetMenu(hwnd, hMenu);
	DrawMenuBar(hwnd);
}

void UpdateVideoStreamRect() {
	if (!g_app.mediaEngine || !g_app.hVideoWnd) return;

	IMFMediaEngineEx* pEngineEx = nullptr;
	if (SUCCEEDED(g_app.mediaEngine->QueryInterface(IID_PPV_ARGS(&pEngineEx)))) {
		MFVideoNormalizedRect srcRect = { 0, 0, 1, 1 };
		RECT rcTarget;
		GetClientRect(g_app.hVideoWnd, &rcTarget);

		MFARGB bgColor = { 0, 0, 0, 255 };
		pEngineEx->UpdateVideoStream(&srcRect, &rcTarget, &bgColor);
		pEngineEx->Release();
	}
}

void LayoutVideo(HWND hwnd) {
	RECT rc;
	GetClientRect(hwnd, &rc);

	int toolbarHeight = 80;
	int videoAreaWidth = rc.right - rc.left;
	int videoAreaHeight = rc.bottom - rc.top - toolbarHeight;

	DWORD vidW = 0, vidH = 0;
	if (g_app.mediaEngine)
		g_app.mediaEngine->GetNativeVideoSize(&vidW, &vidH);

	if (vidW == 0 || vidH == 0) {
		vidW = 16; vidH = 9;
	}

	float aspect = (float)vidW / (float)vidH;

	int finalW = videoAreaWidth;
	int finalH = (int)(finalW / aspect);

	if (finalH > videoAreaHeight) {
		finalH = videoAreaHeight;
		finalW = (int)(finalH * aspect);
	}

	int x = (videoAreaWidth - finalW) / 2;
	int y = (videoAreaHeight - finalH) / 2;

	MoveWindow(g_app.hVideoWnd, x, y, finalW, finalH, TRUE);
	UpdateVideoStreamRect();
}

void LayoutControls(HWND hwnd) {
	RECT rc;
	GetClientRect(hwnd, &rc);
	int width = rc.right - rc.left;
	int height = rc.bottom - rc.top;

	if (g_app.currentType == MediaType::Image) {
		int sliderHeight = 30;
		if (g_app.hZoomSlider) {
			MoveWindow(g_app.hZoomSlider, 0, height - sliderHeight, width, sliderHeight, TRUE);
		}
	}
	else if (g_app.currentType == MediaType::Video || g_app.currentType == MediaType::Audio) {
		int toolbarHeight = 80;
		int videoAreaWidth = width;
		int videoAreaHeight = height - toolbarHeight;

		int finalW = videoAreaWidth;
		int finalH = videoAreaHeight;
		if (g_app.currentType == MediaType::Video && g_app.hVideoWnd) {
			LayoutVideo(hwnd);
		}

		int scrubWidth = width - 160;
		if (scrubWidth < 100) scrubWidth = 100;

		if (g_app.hScrubTrackbar) {
			MoveWindow(g_app.hScrubTrackbar, 10, height - 75, scrubWidth, 30, TRUE);
		}
		if (g_app.hTimeStatic) {
			MoveWindow(g_app.hTimeStatic, width - 140, height - 70, 130, 20, TRUE);
		}

		if (g_app.hPrevBtn) MoveWindow(g_app.hPrevBtn, 10, height - 40, 40, 30, TRUE);
		if (g_app.hRewBtn) MoveWindow(g_app.hRewBtn, 60, height - 40, 80, 30, TRUE);
		if (g_app.hPlayBtn) MoveWindow(g_app.hPlayBtn, 150, height - 40, 100, 30, TRUE);
		if (g_app.hFwdBtn) MoveWindow(g_app.hFwdBtn, 260, height - 40, 80, 30, TRUE);
		if (g_app.hRepeatBtn) MoveWindow(g_app.hRepeatBtn, 350, height - 40, 130, 30, TRUE);
	}
	else if (g_app.hNoMediaLabel) MoveWindow(g_app.hNoMediaLabel, 0, 0, width, height, TRUE);
}

void LoadMediaFile(const wstring& path, HWND hwnd) {
	CleanUpCurrentMedia();
	if (path.empty()) return;

	g_app.panX = g_app.panY = 0.0f;
	g_app.currentType = GetMediaType(path);
	if (g_app.currentType == MediaType::None) {
		g_app.currentFilePath.clear();
		g_app.currentDirectory.clear();
		MessageBoxW(hwnd, L"Unsupported media type.", L"Error", MB_ICONERROR);
		SetWindowTextW(hwnd, L"Shitty Media Viewer");
		UpdateControlVisibility(hwnd);
		LayoutControls(hwnd);
		UpdateMenu(hwnd);
		InvalidateRect(hwnd, nullptr, TRUE);
		return;
	}
	SetWindowTextW(hwnd, (L"Shitty Media Viewer - " + path).c_str());

	UpdateControlVisibility(hwnd);
	LayoutControls(hwnd);
	UpdateMenu(hwnd);

	if (g_app.currentType == MediaType::Image) {
		g_app.currentImage = new Image(path.c_str());
	}
	else if (g_app.currentType == MediaType::Video || g_app.currentType == MediaType::Audio) {
		IMFAttributes* pAttributes = nullptr;
		MFCreateAttributes(&pAttributes, 1);
		pAttributes->SetUINT64(MF_MEDIA_ENGINE_PLAYBACK_HWND, (UINT64)g_app.hVideoWnd);
		MediaEngineNotify* pNotify = new MediaEngineNotify(hwnd);
		pAttributes->SetUnknown(MF_MEDIA_ENGINE_CALLBACK, static_cast<IUnknown*>(pNotify));

		IMFMediaEngineClassFactory* pFactory = nullptr;
		HRESULT hr = CoCreateInstance(CLSID_MFMediaEngineClassFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pFactory));

		if (SUCCEEDED(hr) && pFactory) {
			hr = pFactory->CreateInstance(0, pAttributes, &g_app.mediaEngine);
			pFactory->Release();
		}
		pAttributes->Release();
		pNotify->Release();

		if (SUCCEEDED(hr) && g_app.mediaEngine) {
			BSTR bstrURL = SysAllocString(path.c_str());
			g_app.mediaEngine->SetSource(bstrURL);
			g_app.mediaEngine->Load();
			SysFreeString(bstrURL);
		}
		LayoutVideo(hwnd);
	}


	InvalidateRect(hwnd, nullptr, TRUE);
}

void ReloadMedia(HWND hwnd) {
	if (g_app.currentFilePath.empty()) return;

	if ((g_app.currentType == MediaType::Video || g_app.currentType == MediaType::Audio) && g_app.mediaEngine) {
		double savedTime = g_app.mediaEngine->GetCurrentTime();
		BOOL wasPaused = g_app.mediaEngine->IsPaused();

		LoadMediaFile(g_app.currentFilePath, hwnd);

		if (g_app.mediaEngine) {
			if (!std::isnan(savedTime) && savedTime > 0) {
				g_app.mediaEngine->SetCurrentTime(savedTime);
			}
			if (wasPaused) {
				g_app.mediaEngine->Pause();
			}
			else {
				g_app.mediaEngine->Play();
			}
		}
	}
	else {
		LoadMediaFile(g_app.currentFilePath, hwnd);
		if (g_app.currentType == MediaType::Image) {
			RecomputeBaseZoom(hwnd);
			ResetZoom(hwnd);
		}
	}
}

void OpenMediaDialog(HWND hwnd) {
	wchar_t buf[MAX_PATH] = {};
	OPENFILENAMEW ofn{};
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hwnd;
	ofn.lpstrFilter =
		L"Media Files\0*.jpg;*.jpeg;*.png;*.bmp;*.gif;*.tif;*.tiff;*.mp4;*.mkv;*.mov;*.mp3;*.wav;*.m4a\0All\0*.*\0\0";
	ofn.lpstrFile = buf;
	ofn.nMaxFile = MAX_PATH;
	ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
	if (GetOpenFileNameW(&ofn)) {
		wstring path = buf;
		SetCurrentFilePath(path);
		LoadMediaFile(path, hwnd);

		if (g_app.currentType == MediaType::Image) {
			RecomputeBaseZoom(hwnd);
			ResetZoom(hwnd);
		}
		InvalidateRect(hwnd, nullptr, TRUE);
	}
}

void CopyToClipboard(HWND hwnd)
{
	if (g_app.currentType != MediaType::Image || !g_app.currentImage)
		return;

	const UINT w = g_app.currentImage->GetWidth();
	const UINT h = g_app.currentImage->GetHeight();
	HDC hdc = GetDC(hwnd);
	HDC memDC = CreateCompatibleDC(hdc);
	HBITMAP hBmp = CreateCompatibleBitmap(hdc, w, h);
	HGDIOBJ oldBmp = SelectObject(memDC, hBmp);

	{
		Graphics g(memDC);
		g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
		g.DrawImage(g_app.currentImage, 0, 0, w, h);
	}

	SelectObject(memDC, oldBmp);
	DeleteDC(memDC);
	ReleaseDC(hwnd, hdc);
	SIZE_T dibSize = sizeof(BITMAPV5HEADER) + (SIZE_T)w * h * 4;
	HGLOBAL hDIB = GlobalAlloc(GMEM_MOVEABLE, dibSize);
	BYTE* dibData = (BYTE*)GlobalLock(hDIB);

	BITMAPV5HEADER* bi = (BITMAPV5HEADER*)dibData;
	ZeroMemory(bi, sizeof(BITMAPV5HEADER));

	bi->bV5Size = sizeof(BITMAPV5HEADER);
	bi->bV5Width = w;
	bi->bV5Height = -(int)h;
	bi->bV5Planes = 1;
	bi->bV5BitCount = 32;
	bi->bV5Compression = BI_BITFIELDS;
	bi->bV5RedMask = 0x00FF0000;
	bi->bV5GreenMask = 0x0000FF00;
	bi->bV5BlueMask = 0x000000FF;
	bi->bV5AlphaMask = 0xFF000000;

	BYTE* pixelData = dibData + sizeof(BITMAPV5HEADER);

	{
		HDC dibDC = CreateCompatibleDC(nullptr);
		BITMAPINFO bmi{};
		bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
		bmi.bmiHeader.biWidth = w;
		bmi.bmiHeader.biHeight = -(int)h;
		bmi.bmiHeader.biPlanes = 1;
		bmi.bmiHeader.biBitCount = 32;
		bmi.bmiHeader.biCompression = BI_RGB;

		void* tmpPixels = nullptr;
		HBITMAP tmpBmp = CreateDIBSection(dibDC, &bmi, DIB_RGB_COLORS, &tmpPixels, nullptr, 0);

		HGDIOBJ old2 = SelectObject(dibDC, tmpBmp);

		Graphics g(dibDC);
		g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
		g.DrawImage(g_app.currentImage, 0, 0, w, h);

		memcpy(pixelData, tmpPixels, w * h * 4);

		SelectObject(dibDC, old2);
		DeleteObject(tmpBmp);
		DeleteDC(dibDC);
	}

	GlobalUnlock(hDIB);
	IStream* pngStream = nullptr;
	CreateStreamOnHGlobal(nullptr, TRUE, &pngStream);

	CLSID pngClsid{};
	{
		UINT num = 0, size = 0;
		GetImageEncodersSize(&num, &size);
		std::vector<BYTE> buf(size);
		ImageCodecInfo* pInfo = (ImageCodecInfo*)buf.data();
		GetImageEncoders(num, size, pInfo);

		for (UINT i = 0; i < num; i++)
			if (wcscmp(pInfo[i].MimeType, L"image/png") == 0)
				pngClsid = pInfo[i].Clsid;
	}

	g_app.currentImage->Save(pngStream, &pngClsid);

	STATSTG stat{};
	pngStream->Stat(&stat, STATFLAG_NONAME);
	SIZE_T pngSize = (SIZE_T)stat.cbSize.QuadPart;

	HGLOBAL hPNG = GlobalAlloc(GMEM_MOVEABLE, pngSize);
	BYTE* pngBytes = (BYTE*)GlobalLock(hPNG);

	LARGE_INTEGER li{};
	pngStream->Seek(li, STREAM_SEEK_SET, nullptr);

	ULONG read = 0;
	pngStream->Read(pngBytes, (ULONG)pngSize, &read);

	GlobalUnlock(hPNG);
	pngStream->Release();

	UINT cfPNG = RegisterClipboardFormatA("PNG");
	if (OpenClipboard(hwnd))
	{
		EmptyClipboard();

		SetClipboardData(CF_BITMAP, hBmp);
		SetClipboardData(CF_DIBV5, hDIB);
		SetClipboardData(cfPNG, hPNG);

		CloseClipboard();
	}
}

bool IsMediaTypeEnabled(MediaType type) {
	switch (type) {
	case MediaType::Image:
		return g_app.filterPhoto;
	case MediaType::Video:
		return g_app.filterVideo;
	case MediaType::Audio:
		return g_app.filterAudio;
	default:
		return false;
	}
}

void NavigateMedia(HWND hwnd, bool forward) {
	if (g_app.currentDirectory.empty()) return;

	WIN32_FIND_DATAW fd{};
	wstring pattern = g_app.currentDirectory + L"\\*.*";
	HANDLE hFind = FindFirstFileW(pattern.c_str(), &fd);

	if (hFind == INVALID_HANDLE_VALUE) return;

	vector<wstring> localFiles;
	do {
		if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
			if (GetMediaType(fd.cFileName) != MediaType::None) {
				if (!IsMediaTypeEnabled(GetMediaType(fd.cFileName))) {
					continue;
				}
				localFiles.push_back(g_app.currentDirectory + L"\\" + fd.cFileName);
			}
		}

	} while (FindNextFileW(hFind, &fd));
	FindClose(hFind);

	if (localFiles.empty()) {
		MessageBoxW(hwnd, L"No more media files.", L"Info", MB_ICONINFORMATION);
		return;
	}

	std::sort(localFiles.begin(), localFiles.end());

	auto it = std::find(localFiles.begin(), localFiles.end(), g_app.currentFilePath);
	size_t index = (it != localFiles.end()) ? std::distance(localFiles.begin(), it) : 0;

	if (forward) {
		index = (index + 1) % localFiles.size();
	}
	else {
		index = (index - 1 + localFiles.size()) % localFiles.size();
	}

	SetCurrentFilePath(localFiles[index]);
	LoadMediaFile(localFiles[index], hwnd);

	if (g_app.currentType == MediaType::Image) {
		RecomputeBaseZoom(hwnd);
		ResetZoom(hwnd);
	}
}

void ShowNext(HWND hwnd) {
	NavigateMedia(hwnd, true);
}

void ShowPrev(HWND hwnd) {
	NavigateMedia(hwnd, false);
}

void SetZoomFromSlider(HWND hwnd) {
	g_app.userResetZoom = false;
	if (!g_app.hZoomSlider || !g_app.currentImage || g_app.currentType != MediaType::Image) return;

	int pos = (int)SendMessage(g_app.hZoomSlider, TBM_GETPOS, 0, 0);
	float factor = pos / 100.0f;
	g_app.zoom = g_app.baseZoom * factor;
	InvalidateRect(hwnd, nullptr, TRUE);
}

void ZoomIn(HWND hwnd) {
	g_app.userResetZoom = false;
	if (!g_app.currentImage || g_app.currentType != MediaType::Image) return;
	g_app.zoom *= 1.25f;

	if (g_app.hZoomSlider) {
		int pos = (int)(g_app.zoom / g_app.baseZoom * 100.0f);
		if (pos < 10) pos = 10;
		if (pos > 400) pos = 400;
		SendMessage(g_app.hZoomSlider, TBM_SETPOS, TRUE, pos);
	}

	InvalidateRect(hwnd, nullptr, TRUE);
}

void ZoomOut(HWND hwnd) {
	g_app.userResetZoom = false;
	if (!g_app.currentImage || g_app.currentType != MediaType::Image) return;
	g_app.zoom /= 1.25f;

	if (g_app.hZoomSlider) {
		int pos = (int)(g_app.zoom / g_app.baseZoom * 100.0f);
		if (pos < 10) pos = 10;
		if (pos > 400) pos = 400;
		SendMessage(g_app.hZoomSlider, TBM_SETPOS, TRUE, pos);
	}

	InvalidateRect(hwnd, nullptr, TRUE);
}

HWND CreateZoomSlider(HWND parent) {
	INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_BAR_CLASSES | ICC_WIN95_CLASSES };
	InitCommonControlsEx(&icc);

	HWND hSlider = CreateWindowExW(
		0, TRACKBAR_CLASSW, nullptr,
		WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
		0, 0, 0, 0,
		parent, nullptr, GetModuleHandleW(nullptr), nullptr);

	SendMessage(hSlider, TBM_SETRANGE, TRUE, MAKELPARAM(10, 400));
	SendMessage(hSlider, TBM_SETPOS, TRUE, 100);
	SendMessage(hSlider, TBM_SETLINESIZE, 0, 5);
	SendMessage(hSlider, TBM_SETPAGESIZE, 0, 20);

	return hSlider;
}

void PaintImage(HWND hwnd, HDC hdc) {
	RECT rc;
	GetClientRect(hwnd, &rc);

	int width = rc.right - rc.left;
	int height = rc.bottom - rc.top;

	if (width <= 0 || height <= 0) return;

	if (g_app.currentType == MediaType::Video || g_app.currentType == MediaType::Audio) {
		HBRUSH bgBrush = CreateSolidBrush(RGB(15, 15, 15));
		FillRect(hdc, &rc, bgBrush);
		DeleteObject(bgBrush);
		return;
	}

	int sliderHeight = 30;
	RECT imgRc = rc;
	imgRc.bottom -= sliderHeight;

	if (!g_app.pBackBuffer || g_app.bufferWidth < width || g_app.bufferHeight < height) {
		delete g_app.pBackBuffer;

		g_app.bufferWidth = width + 100;
		g_app.bufferHeight = height + 100;
		g_app.pBackBuffer = new Bitmap(g_app.bufferWidth, g_app.bufferHeight, PixelFormat32bppARGB);
	}

	int savedDC = SaveDC(hdc);
	if (g_app.currentType == MediaType::Image) {
		ExcludeClipRect(hdc, 0, rc.bottom - sliderHeight, rc.right, rc.bottom);
	}

	Graphics gBuf(g_app.pBackBuffer);
	gBuf.SetInterpolationMode(InterpolationModeHighQualityBicubic);

	SolidBrush bgBrush(Color(240, 240, 240));
	Rect bgRect(0, 0, width, height);
	gBuf.FillRectangle(&bgBrush, bgRect);

	if (g_app.currentType == MediaType::Image && g_app.currentImage) {
		int imgW = g_app.currentImage->GetWidth();
		int imgH = g_app.currentImage->GetHeight();

		float scaledW = imgW * g_app.zoom;
		float scaledH = imgH * g_app.zoom;

		float clientW = (float)(imgRc.right - imgRc.left);
		float clientH = (float)(imgRc.bottom - imgRc.top);

		float x = imgRc.left + (clientW - scaledW) / 2.0f + g_app.panX;
		float y = imgRc.top + (clientH - scaledH) / 2.0f + g_app.panY;

		gBuf.DrawImage(g_app.currentImage, x, y, scaledW, scaledH);
	}
	Graphics gWin(hdc);
	gWin.DrawImage(g_app.pBackBuffer, 0, 0);

	RestoreDC(hdc, savedDC);
}

LRESULT CALLBACK VideoWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_ERASEBKGND:
		return 1;
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hwnd, &ps);
		RECT rc;
		GetClientRect(hwnd, &rc);
		HBRUSH hBlack = CreateSolidBrush(RGB(15, 15, 15));
		FillRect(hdc, &rc, hBlack);
		DeleteObject(hBlack);
		EndPaint(hwnd, &ps);
		return 0;
	}
	default:
		return DefWindowProcW(hwnd, msg, wParam, lParam);
	}
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE:
		UpdateMenu(hwnd);
		g_app.hZoomSlider = CreateZoomSlider(hwnd);

		g_app.hVideoWnd = CreateWindowExW(
			0, L"ShittyVideoHwnd", nullptr,
			WS_CHILD, 0, 0, 0, 0,
			hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);

		g_app.hPlayBtn = CreateWindowExW(
			0, L"BUTTON", L"Play",
			WS_CHILD | BS_PUSHBUTTON | BS_NOFOCUS, 0, 0, 0, 0,
			hwnd, (HMENU)ID_PLAY_PAUSE, GetModuleHandleW(nullptr), nullptr);

		g_app.hPrevBtn = CreateWindowExW(
			0, L"BUTTON", L"Start",
			WS_CHILD | BS_PUSHBUTTON | BS_NOFOCUS, 0, 0, 0, 0,
			hwnd, (HMENU)ID_MEDIA_BEGIN, GetModuleHandleW(nullptr), nullptr);

		g_app.hRewBtn = CreateWindowExW(
			0, L"BUTTON", L"BK 10s",
			WS_CHILD | BS_PUSHBUTTON | BS_NOFOCUS, 0, 0, 0, 0,
			hwnd, (HMENU)ID_MEDIA_REW, GetModuleHandleW(nullptr), nullptr);

		g_app.hFwdBtn = CreateWindowExW(
			0, L"BUTTON", L"FW 10s",
			WS_CHILD | BS_PUSHBUTTON | BS_NOFOCUS, 0, 0, 0, 0,
			hwnd, (HMENU)ID_MEDIA_FWD, GetModuleHandleW(nullptr), nullptr);

		g_app.hRepeatBtn = CreateWindowExW(
			0, L"BUTTON", L"Repeat: Off",
			WS_CHILD | BS_PUSHBUTTON | BS_NOFOCUS, 0, 0, 0, 0,
			hwnd, (HMENU)ID_MEDIA_REPEAT, GetModuleHandleW(nullptr), nullptr);

		g_app.hScrubTrackbar = CreateWindowExW(
			0, TRACKBAR_CLASSW, nullptr,
			WS_CHILD | TBS_AUTOTICKS, 0, 0, 0, 0,
			hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
		SendMessage(g_app.hScrubTrackbar, TBM_SETRANGE, TRUE, MAKELPARAM(0, 1000));

		g_app.hTimeStatic = CreateWindowExW(
			0, L"STATIC", L"00:00 / 00:00",
			WS_CHILD | SS_CENTER, 0, 0, 0, 0,
			hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);

		g_app.hNoMediaLabel = CreateWindowExW(
			0, L"STATIC", L"No media loaded, press ctrl+o to open media or go to file>open",
			WS_CHILD | SS_CENTER, 0, 0, 0, 0,
			hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);

		SetTimer(hwnd, 1, 200, nullptr);

		UpdateControlVisibility(hwnd);
		LayoutControls(hwnd);
		return 0;
	case WM_GETMINMAXINFO:
	{
		LPMINMAXINFO lpMMI = (LPMINMAXINFO)lParam;
		lpMMI->ptMinTrackSize.x = 500;
		lpMMI->ptMinTrackSize.y = 250;
	}
	return 0;
	case WM_SIZE: {
		if (g_app.currentType == MediaType::Audio) {
			LayoutControls(hwnd);
			return 0;
		}

		if (g_app.currentType == MediaType::Video) {
			LayoutControls(hwnd);
			return 0;
		}

		LayoutControls(hwnd);
		if (g_app.currentType == MediaType::None) {
			InvalidateRect(hwnd, nullptr, TRUE);
			UpdateWindow(hwnd);
		}

		if (g_app.currentType != MediaType::Image || !g_app.currentImage) return 0;

		g_app.resizeEventCount++;
		bool isClickEvent = (wParam == SIZE_MAXIMIZED || wParam == SIZE_RESTORED);

		if ((g_app.resizeEventCount % REPAINT_DEBOUNCE == 0) || isClickEvent) {
			float oldBaseZoom = g_app.baseZoom;
			float oldZoom = g_app.zoom;
			float oldPanX = g_app.panX;
			float oldPanY = g_app.panY;

			RecomputeBaseZoom(hwnd);

			float zoomRatio = g_app.baseZoom / oldBaseZoom;
			g_app.zoom = oldZoom * zoomRatio;
			g_app.panX = oldPanX * zoomRatio;
			g_app.panY = oldPanY * zoomRatio;

			if (g_app.hZoomSlider) {
				int pos = (int)(g_app.zoom / g_app.baseZoom * 100.0f);
				pos = max(10, min(400, pos));
				SendMessage(g_app.hZoomSlider, TBM_SETPOS, TRUE, pos);
			}

			if (isClickEvent) {
				InvalidateRect(hwnd, nullptr, TRUE);
				UpdateWindow(hwnd);
			}
		}
		return 0;
	}

	case WM_TIMER: {
		if ((g_app.currentType == MediaType::Video || g_app.currentType == MediaType::Audio) && g_app.mediaEngine) {
			double duration = g_app.mediaEngine->GetDuration();
			double curTime = g_app.mediaEngine->GetCurrentTime();

			BOOL isPaused = g_app.mediaEngine->IsPaused();
			SetWindowTextW(g_app.hPlayBtn, isPaused ? L"Play" : L"Pause");

			if (duration > 0 && !std::isnan(duration) && !std::isnan(curTime)) {
				if (!g_app.isScrubbing) {
					int pos = (int)((curTime / duration) * 1000.0);
					SendMessage(g_app.hScrubTrackbar, TBM_SETPOS, TRUE, pos);
				}

				int curMin = (int)curTime / 60;
				int curSec = (int)curTime % 60;
				int durMin = (int)duration / 60;
				int durSec = (int)duration % 60;
				wchar_t timeBuf[64];
				swprintf_s(timeBuf, L"%02d:%02d / %02d:%02d", curMin, curSec, durMin, durSec);
				SetWindowTextW(g_app.hTimeStatic, timeBuf);
			}
			else {
				if (!g_app.isScrubbing) {
					SendMessage(g_app.hScrubTrackbar, TBM_SETPOS, TRUE, 0);
				}
				SetWindowTextW(g_app.hTimeStatic, L"00:00 / 00:00");
			}
		}
		return 0;
	}

	case WM_EXITSIZEMOVE: {
		g_app.resizeEventCount = 0;

		if (g_app.currentType == MediaType::Audio) {
			LayoutControls(hwnd);
			return 0;
		}

		if (g_app.currentType == MediaType::Video) {
			LayoutControls(hwnd);
			return 0;
		}

		if (g_app.currentType != MediaType::Image || !g_app.currentImage) return 0;

		float oldBaseZoom = g_app.baseZoom;
		float oldZoom = g_app.zoom;
		float oldPanX = g_app.panX;
		float oldPanY = g_app.panY;

		RecomputeBaseZoom(hwnd);

		float zoomRatio = g_app.baseZoom / oldBaseZoom;
		g_app.zoom = oldZoom * zoomRatio;
		g_app.panX = oldPanX * zoomRatio;
		g_app.panY = oldPanY * zoomRatio;

		if (g_app.hZoomSlider) {
			int pos = (int)(g_app.zoom / g_app.baseZoom * 100.0f);
			pos = max(10, min(400, pos));
			SendMessage(g_app.hZoomSlider, TBM_SETPOS, TRUE, pos);
		}

		InvalidateRect(hwnd, nullptr, TRUE);
		UpdateWindow(hwnd);
		return 0;
	}
	case WM_LBUTTONDOWN:
		SetFocus(hwnd);
		break;

	case WM_RBUTTONDOWN: {
		if (g_app.currentType != MediaType::Image) break;
		g_app.isRButtonDown = true;
		SetCursor(LoadCursor(nullptr, IDC_CROSS));
		SetCapture(hwnd);

		g_app.dragStart.x = GET_X_LPARAM(lParam);
		g_app.dragStart.y = GET_Y_LPARAM(lParam);

		g_app.panStartX = g_app.panX;
		g_app.panStartY = g_app.panY;
		return 0;
	}
	case WM_MOUSEMOVE: {
		if (g_app.isRButtonDown && g_app.currentType == MediaType::Image) {
			int x = GET_X_LPARAM(lParam);
			int y = GET_Y_LPARAM(lParam);

			int dx = x - g_app.dragStart.x;
			int dy = y - g_app.dragStart.y;

			g_app.panX = g_app.panStartX + dx;
			g_app.panY = g_app.panStartY + dy;

			InvalidateRect(hwnd, nullptr, FALSE);
		}
		return 0;
	}

	case WM_RBUTTONUP: {
		if (g_app.isRButtonDown) {
			g_app.isRButtonDown = false;
			ReleaseCapture();
		}
		return 0;
	}

	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case ID_OPEN:
			OpenMediaDialog(hwnd);
			break;
		case ID_COPY:
			if (g_app.currentType == MediaType::Image) {
				CopyToClipboard(hwnd);
			}
			break;
		case ID_PREV:
			ShowPrev(hwnd);
			break;
		case ID_NEXT:
			ShowNext(hwnd);
			break;
		case ID_ZOOM_RESET:
			if (g_app.currentType == MediaType::Image) {
				ResetZoom(hwnd);
			}
			break;
		case ID_RELOAD_MEDIA:
			ReloadMedia(hwnd);
			break;
		case ID_PLAY_PAUSE:
			if (g_app.mediaEngine) {
				if (g_app.mediaEngine->IsPaused()) {
					g_app.mediaEngine->Play();
				}
				else {
					g_app.mediaEngine->Pause();
				}
			}
			break;
		case ID_MEDIA_BEGIN:
			if (g_app.mediaEngine) {
				g_app.mediaEngine->SetCurrentTime(0.0);
			}
			break;
		case ID_MEDIA_REW:
			if (g_app.mediaEngine) {
				double t = g_app.mediaEngine->GetCurrentTime();
				g_app.mediaEngine->SetCurrentTime(max(0.0, t - 10.0));
			}
			break;
		case ID_MEDIA_FWD:
			if (g_app.mediaEngine) {
				double t = g_app.mediaEngine->GetCurrentTime();
				double d = g_app.mediaEngine->GetDuration();
				if (std::isnan(d)) d = t;
				g_app.mediaEngine->SetCurrentTime(min(d, t + 10.0));
			}
			break;
		case ID_MEDIA_REPEAT:
			g_app.repeatMedia = !g_app.repeatMedia;
			SetWindowTextW(g_app.hRepeatBtn, g_app.repeatMedia ? L"Repeat: On" : L"Repeat: Off");
			break;

		case ID_ABOUT_WINDOW: {
			std::wstring szOtherStuff = L"";

			if (g_app.currentType == MediaType::Image && g_app.currentImage) {
				szOtherStuff += L"The image you are viewing is "
					+ std::to_wstring(g_app.currentImage->GetWidth())
					+ L" by "
					+ std::to_wstring(g_app.currentImage->GetHeight())
					+ L" pixels";
			}
			else if ((g_app.currentType == MediaType::Video || g_app.currentType == MediaType::Audio) && g_app.mediaEngine) {
				DWORD width = 0, height = 0;
				g_app.mediaEngine->GetNativeVideoSize(&width, &height);
				if (width > 0 && height > 0) {
					szOtherStuff += L"The video you are viewing is "
						+ std::to_wstring(width)
						+ L" by "
						+ std::to_wstring(height)
						+ L" pixels";
				}
				else {
					szOtherStuff += L"Viewing audio file.";
				}
			}
			else {
				szOtherStuff += L"No active media file currently loaded.";
			}
			ShowCustomAbout(hwnd, szOtherStuff);


			break;
		}
		case ID_FILTER_TYPE_VIDEO: {
			g_app.filterVideo = !g_app.filterVideo;
			break;
		}
		case ID_FILTER_TYPE_AUDIO: {
			g_app.filterAudio = !g_app.filterAudio;
			break;
		}
		case ID_FILTER_TYPE_PHOTO: {
			g_app.filterPhoto = !g_app.filterPhoto;
			break;
		}
		}
		SetFocus(hwnd);
		UpdateMenu(hwnd);
		return 0;

	case WM_HSCROLL: {
		HWND hScroll = (HWND)lParam;
		if (hScroll == g_app.hZoomSlider) {
			SetFocus(hwnd);
			SetZoomFromSlider(hwnd);
			return 0;
		}
		else if (hScroll == g_app.hScrubTrackbar) {
			int code = LOWORD(wParam);
			if (code == TB_THUMBTRACK) {
				g_app.isScrubbing = true;
			}
			else if (code == TB_ENDTRACK || code == TB_THUMBPOSITION) {
				g_app.isScrubbing = false;
				int pos = (int)SendMessage(g_app.hScrubTrackbar, TBM_GETPOS, 0, 0);
				if (g_app.mediaEngine) {
					double duration = g_app.mediaEngine->GetDuration();
					if (duration > 0 && !std::isnan(duration)) {
						double targetTime = (pos / 1000.0) * duration;
						g_app.mediaEngine->SetCurrentTime(targetTime);
					}
				}
				SetFocus(hwnd);
			}
			return 0;
		}
		break;
	}

	case WM_MEDIA_ENGINE_EVENT: {
		DWORD event = (DWORD)wParam;
		switch (event) {
		case MF_MEDIA_ENGINE_EVENT_CANPLAY:
			if (g_app.mediaEngine) {
				LayoutVideo(hwnd);
				g_app.mediaEngine->Play();
			}
			break;
		case MF_MEDIA_ENGINE_EVENT_LOADEDMETADATA:
			if (g_app.mediaEngine) {
				LayoutControls(hwnd);
			}
			return 0;
		case MF_MEDIA_ENGINE_EVENT_PLAY:
		case MF_MEDIA_ENGINE_EVENT_PAUSE:
			if (g_app.mediaEngine) {
				BOOL isPaused = g_app.mediaEngine->IsPaused();
				SetWindowTextW(g_app.hPlayBtn, isPaused ? L"Play" : L"Pause");
			}
			break;
		case MF_MEDIA_ENGINE_EVENT_ENDED:
			if (g_app.mediaEngine) {
				if (g_app.repeatMedia) {
					g_app.mediaEngine->SetCurrentTime(0.0);
					g_app.mediaEngine->Play();
				}
				else {
					g_app.mediaEngine->SetCurrentTime(0.0);
					g_app.mediaEngine->Pause();
				}
			}
			break;
		case MF_MEDIA_ENGINE_EVENT_ERROR:
			MessageBoxW(hwnd, L"Playback failed. Codec issue or file error.", L"Playback Error", MB_ICONERROR);
			break;
		}
		return 0;
	}

	case WM_MOUSEWHEEL: {
		short delta = GET_WHEEL_DELTA_WPARAM(wParam);
		bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
		bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;

		float step = (float)delta / WHEEL_DELTA * 30.0f;

		if (ctrl && shift) {
			if (g_app.currentType == MediaType::Image) {
				g_app.panX += step;
				InvalidateRect(hwnd, nullptr, TRUE);
			}
			return 0;
		}

		if (ctrl) {
			if (g_app.currentType != MediaType::Image || !g_app.currentImage) return 0;

			g_app.userResetZoom = false;

			POINT mousePos;
			mousePos.x = GET_X_LPARAM(lParam);
			mousePos.y = GET_Y_LPARAM(lParam);
			ScreenToClient(hwnd, &mousePos);

			RECT rc, imgRc;
			GetClientRect(hwnd, &rc);
			imgRc = rc;
			imgRc.bottom -= 30;

			float clientW = (float)(imgRc.right - imgRc.left);
			float clientH = (float)(imgRc.bottom - imgRc.top);

			float oldScaledW = g_app.currentImage->GetWidth() * g_app.zoom;
			float oldScaledH = g_app.currentImage->GetHeight() * g_app.zoom;

			float imgLeftBefore = imgRc.left + (clientW - oldScaledW) / 2.0f + g_app.panX;
			float imgTopBefore = imgRc.top + (clientH - oldScaledH) / 2.0f + g_app.panY;

			float imageMouseX = (mousePos.x - imgLeftBefore) / g_app.zoom;
			float imageMouseY = (mousePos.y - imgTopBefore) / g_app.zoom;

			if (delta > 0) {
				g_app.zoom *= 1.25f;
			}
			else {
				g_app.zoom /= 1.25f;
			}
			float newScaledW = g_app.currentImage->GetWidth() * g_app.zoom;
			float newScaledH = g_app.currentImage->GetHeight() * g_app.zoom;

			float imgLeftAfterNoPanShift = imgRc.left + (clientW - newScaledW) / 2.0f + g_app.panX;
			float imgTopAfterNoPanShift = imgRc.top + (clientH - newScaledH) / 2.0f + g_app.panY;

			float targetMouseX = imgLeftAfterNoPanShift + (imageMouseX * g_app.zoom);
			float targetMouseY = imgTopAfterNoPanShift + (imageMouseY * g_app.zoom);

			g_app.panX -= (targetMouseX - mousePos.x);
			g_app.panY -= (targetMouseY - mousePos.y);

			if (g_app.hZoomSlider) {
				int pos = (int)(g_app.zoom / g_app.baseZoom * 100.0f);
				pos = max(10, min(400, pos));
				SendMessage(g_app.hZoomSlider, TBM_SETPOS, TRUE, pos);
			}

			InvalidateRect(hwnd, nullptr, FALSE);
			return 0;
		}

		if (g_app.currentType == MediaType::Image) {
			g_app.panY += step;
			InvalidateRect(hwnd, nullptr, TRUE);
		}
		return 0;
	}

	case WM_ERASEBKGND:
		return 1;

	case WM_KEYDOWN: {
		bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;

		switch (wParam) {
		case VK_LEFT:
			ShowPrev(hwnd);
			break;

		case VK_RIGHT:
			ShowNext(hwnd);
			break;

		case VK_BACK:
			if (g_app.currentType == MediaType::Image) {
				ResetZoom(hwnd);
			}
			break;

		case VK_SPACE:
			if (g_app.mediaEngine) {
				if (g_app.mediaEngine->IsPaused()) {
					g_app.mediaEngine->Play();
				}
				else {
					g_app.mediaEngine->Pause();
				}
			}
			break;

		case VK_F5:
			ReloadMedia(hwnd);
			break;

		case VK_OEM_PLUS:
			if (ctrl && g_app.currentType == MediaType::Image) ZoomIn(hwnd);
			break;

		case VK_OEM_MINUS:
			if (ctrl && g_app.currentType == MediaType::Image) ZoomOut(hwnd);
			break;

		case 'O':
			if (ctrl) {
				SendMessage(hwnd, WM_COMMAND, ID_OPEN, 0);
			}
			break;

		case 'C':
			if (ctrl && g_app.currentType == MediaType::Image) {
				SendMessage(hwnd, WM_COMMAND, ID_COPY, 0);
			}
			break;
		}
		return 0;
	}

	case WM_GESTURE: {
		if (g_app.currentType != MediaType::Image) {
			CloseGestureInfoHandle((HGESTUREINFO)lParam);
			return 0;
		}

		GESTUREINFO gi;
		ZeroMemory(&gi, sizeof(GESTUREINFO));
		gi.cbSize = sizeof(GESTUREINFO);

		BOOL handled = FALSE;
		if (GetGestureInfo((HGESTUREINFO)lParam, &gi)) {
			switch (gi.dwID) {
			case GID_BEGIN:
				g_app.gestureLastPoint.x = gi.ptsLocation.x;
				g_app.gestureLastPoint.y = gi.ptsLocation.y;
				handled = TRUE;
				break;

			case GID_PAN: {
				int dx = gi.ptsLocation.x - g_app.gestureLastPoint.x;
				int dy = gi.ptsLocation.y - g_app.gestureLastPoint.y;

				g_app.panX += dx;
				g_app.panY += dy;

				g_app.gestureLastPoint.x = gi.ptsLocation.x;
				g_app.gestureLastPoint.y = gi.ptsLocation.y;

				InvalidateRect(hwnd, nullptr, FALSE);
				handled = TRUE;
				break;
			}
			}
		}
		CloseGestureInfoHandle((HGESTUREINFO)lParam);

		if (handled) return 0;
		break;
	}

	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hwnd, &ps);
		PaintImage(hwnd, hdc);
		EndPaint(hwnd, &ps);
		return 0;
	}
	case WM_MOUSEHWHEEL: {
		if (g_app.currentType == MediaType::Image) {
			short delta = GET_WHEEL_DELTA_WPARAM(wParam);
			float step = (float)delta / WHEEL_DELTA * -30.0f;

			g_app.panX += step;
			InvalidateRect(hwnd, nullptr, FALSE);
		}
		return 0;
	}
	case WM_DESTROY:
		CleanUpCurrentMedia();
		delete g_app.pBackBuffer;
		g_app.pBackBuffer = nullptr;
		KillTimer(hwnd, 1);
		PostQuitMessage(0);
		return 0;
	}

	return DefWindowProcW(hwnd, msg, wParam, lParam);
}



int WINAPI wWinMain(_In_ HINSTANCE hInst, _In_opt_ HINSTANCE, _In_ PWSTR cmdLine, _In_ int nCmdShow) {
	HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED | COINIT_DISABLE_OLE1DDE);
	if (FAILED(hr)) return 0;

	MFStartup(MF_VERSION);

	GdiplusStartupInput gdipInput;
	GdiplusStartup(&g_app.gdipToken, &gdipInput, nullptr);

	WNDCLASSW wcVideo{};
	wcVideo.lpfnWndProc = VideoWndProc;
	wcVideo.hInstance = hInst;
	wcVideo.lpszClassName = L"ShittyVideoHwnd";
	wcVideo.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wcVideo.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	RegisterClassW(&wcVideo);

	const wchar_t CLASS_NAME[] = L"ShittyMediaViewer";

	WNDCLASSW wc{};
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInst;
	wc.lpszClassName = CLASS_NAME;
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

	wc.hIcon = (HICON)LoadImage(hInst, MAKEINTRESOURCE(IDI_PHOTOVIEWER),
		IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);

	RegisterClassW(&wc);

	HWND hwnd = CreateWindowExW(
		0, CLASS_NAME, L"Shitty Media Viewer",
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT,
		900, 700,
		nullptr, nullptr, hInst, nullptr);

	ShowWindow(hwnd, nCmdShow);
	ShowWindow(hwnd, nCmdShow);

	InvalidateRect(hwnd, nullptr, TRUE);
	UpdateWindow(hwnd);
	int argc = 0;
	LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);

	if (argv && argc > 1) {
		wstring path = argv[1];
		LocalFree(argv);

		MediaType type = GetMediaType(path);
		if (type == MediaType::None) {
			MessageBoxW(hwnd, L"Not a supported media file.", L"Error", MB_ICONERROR);
			DestroyWindow(hwnd);
			return 0;
		}

		DWORD attr = GetFileAttributesW(path.c_str());
		if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY)) {
			MessageBoxW(hwnd, L"File does not exist or is a directory.", L"Error", MB_ICONERROR);
			DestroyWindow(hwnd);
			return 0;
		}

		SetCurrentFilePath(path);
		LoadMediaFile(path, hwnd);

		if (type == MediaType::Image) {
			if (!g_app.currentImage || g_app.currentImage->GetLastStatus() != Ok) {
				MessageBoxW(hwnd, L"Failed to load image.", L"Error", MB_ICONERROR);
				DestroyWindow(hwnd);
				return 0;
			}
			RecomputeBaseZoom(hwnd);
			ResetZoom(hwnd);
		}
		InvalidateRect(hwnd, nullptr, TRUE);
	}
	else if (argv) {
		LocalFree(argv);
	}
	SetFocus(hwnd);

	MSG msg;
	while (GetMessageW(&msg, nullptr, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	CleanUpCurrentMedia();
	GdiplusShutdown(g_app.gdipToken);

	MFShutdown();
	CoUninitialize();

	return 0;
}