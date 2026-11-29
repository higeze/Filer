#include "ShellFile.h"
#include "MyIcon.h"
#include "MyString.h"
#include "MyCom.h"
#include "FileSizeArgs.h"
#include "ShellFunction.h"
#include "KnownFolderManager.h"
#include "KnownFolder.h"
#include "WICImagingFactory.h"
#include <propkey.h>
#include <propvarutil.h>
#pragma comment(lib, "Propsys.lib")

bool GetDirSize(std::wstring path, ULARGE_INTEGER& size, std::function<void()> checkExit)
{
	try {
		size.QuadPart = 0;
		ULARGE_INTEGER childSize = { 0 };

		WIN32_FIND_DATA findData;
		std::unique_ptr <std::remove_pointer<HANDLE>::type, findclose> upFind(FindFirstFile((path + L"\\*").c_str(), &findData));
		if (upFind.get() == INVALID_HANDLE_VALUE) {
			return false;
		}

		do {
			checkExit();

			if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
				//Ignore "." ".."
				if (!_tcscmp(_T("."), findData.cFileName) || !_tcscmp(_T(".."), findData.cFileName)) {
					continue;
				}
				std::wstring nextPath(path + L"\\" + findData.cFileName);
				if (!GetDirSize(nextPath.c_str(), childSize, checkExit)) {
					return false;
				}
				size.QuadPart += childSize.QuadPart;
			} else {
				childSize.HighPart = findData.nFileSizeHigh;
				childSize.LowPart = findData.nFileSizeLow;
				size.QuadPart += childSize.QuadPart;
			}
		} while (FindNextFile(upFind.get(), &findData));

		if (GetLastError() != ERROR_NO_MORE_FILES) {
			return false;
		} else {
			return true;
		}
	} catch (...) {
		return false;
	}
}

CShellFile::CShellFile(const std::wstring& path)
	:m_optPath(path)
{
	Load(path);
}

CShellFile::~CShellFile() = default;

const std::wstring& CShellFile::GetPath() const
{
	if (!m_optPath.has_value()) {
		m_optPath.emplace(shell::GetDisplayNameOf(m_pParentShellFolder, m_childIdl.ptr(), SHGDN_FORPARSING));
	}
	return m_optPath.value();
}

const std::wstring& CShellFile::GetPathName() const
{
	if (!m_optPathName.has_value()) {
		m_optPathName.emplace(::PathFindFileNameW(GetPath().c_str()));
	}
	return m_optPathName.value();
}

const std::wstring& CShellFile::GetPathNameWithoutExt() const
{
	if (!m_optPathNameWithoutExt.has_value()) {
		std::wstring ret = GetPathName();
		::PathRemoveExtensionW(::GetBuffer(ret, MAX_PATH));
		::ReleaseBuffer(ret);
		m_optPathNameWithoutExt.emplace(ret);
	}
	return m_optPathNameWithoutExt.value();
}


const std::wstring& CShellFile::GetPathExt() const
{
	if(!m_optPathExt.has_value()){
		m_optPathExt.emplace(::PathFindExtensionW(GetPath().c_str()));
	}
	return m_optPathExt.value();
}

const std::wstring& CShellFile::GetPathWithoutExt() const
{
	if (!m_optPathWithoutExt.has_value()) {
		std::wstring ret = GetPath();
		::PathRemoveExtensionW(::GetBuffer(ret, MAX_PATH));
		::ReleaseBuffer(ret);
		m_optPathWithoutExt.emplace(ret);
	}
	return m_optPathWithoutExt.value();
}

const std::wstring& CShellFile::GetDispName() const
{
	return GetPathName();
}

const std::wstring& CShellFile::GetDispNameWithoutExt() const
{
	return GetPathNameWithoutExt();
}

const std::wstring& CShellFile::GetDispExt() const
{
	return GetPathExt();
}

void CShellFile::SetFileNameWithoutExt(const std::wstring& wstrNameWoExt, HWND hWnd)
{
	//m_pParentShellFolder.CallAsync(
	//	&IShellFolder::SetNameOf,
	//	nullptr,
	//	m_childIdl.ptr(),
	//	(wstrNameWoExt + GetDispExt()).c_str(),
	//	SHGDN_FORPARSING | SHGDN_INFOLDER,
	//	nullptr);

	m_pParentShellFolder.p->SetNameOf(
		hWnd,
		m_childIdl.ptr(),
		(wstrNameWoExt + GetDispExt()).c_str(),
		SHGDN_FORPARSING | SHGDN_INFOLDER,
		nullptr);
}

void CShellFile::SetExt(const std::wstring& wstrExt, HWND hWnd)
{
	//m_pParentShellFolder.CallAsync(
	//	&IShellFolder::SetNameOf,
	//	nullptr,
	//	m_childIdl.ptr(),
	//	(GetDispNameWithoutExt() + wstrExt).c_str(),
	//	SHGDN_FORPARSING | SHGDN_INFOLDER,
	//	nullptr);
	m_pParentShellFolder.p->SetNameOf(
		hWnd,
		m_childIdl.ptr(),
		(GetDispNameWithoutExt() + wstrExt).c_str(),
		SHGDN_FORPARSING | SHGDN_INFOLDER,
		nullptr);
}

const std::wstring& CShellFile::GetTypeName() const
{
	if (!m_optTypeName.has_value()) {
		SHFILEINFO sfi = { 0 };
		::SHGetFileInfo((LPCTSTR)m_childIdl.ptr(), 0, &sfi, sizeof(SHFILEINFO), SHGFI_PIDL | SHGFI_TYPENAME);
		m_optTypeName.emplace(sfi.szTypeName);
	}
	return m_optTypeName.value();
}

const DWORD& CShellFile::GetAttributes() const
{
	if (!m_optAttributes.has_value()) {	
		WIN32_FIND_DATA wfd = { 0 };
		if (SUCCEEDED(::SHGetDataFromIDList(m_pParentShellFolder, m_childIdl.ptr(), SHGDFIL_FINDDATA, &wfd, sizeof(WIN32_FIND_DATA)))) {
			m_optAttributes.emplace(wfd.dwFileAttributes);
		} else {
			m_optAttributes.emplace(0);
		}
	}
	return m_optAttributes.value();
}

const SFGAOF& CShellFile::GetSFGAO() const
{
	if (!m_optSFGAO.has_value()) {
		SFGAOF sfgao{SFGAO_CAPABILITYMASK | SFGAO_GHOSTED | SFGAO_LINK | SFGAO_SHARE | SFGAO_FOLDER | SFGAO_FILESYSTEM};
		m_pParentShellFolder.Call(&IShellFolder::GetAttributesOf, static_cast<UINT>(1), m_childIdl.constptrptr(), &sfgao);
		m_optSFGAO.emplace(sfgao);
	}
	return m_optSFGAO.value();
}

const FileStorageType& CShellFile::GetFileStorageType() const
{
	if (!m_optFileStorageType.has_value()) {
		if (GetAttributes() == INVALID_FILE_ATTRIBUTES) {
			m_optFileStorageType.emplace(FileStorageType::NotFount);
		} else if(GetAttributes() & FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS || GetAttributes() & FILE_ATTRIBUTE_RECALL_ON_OPEN || GetAttributes() & FILE_ATTRIBUTE_REPARSE_POINT){
			m_optFileStorageType.emplace(FileStorageType::VirtualCloud);
		} else {
			std::wstring volumePath;
			if (::GetVolumePathName(GetPath().c_str(), ::GetBuffer(volumePath, MAX_PATH), MAX_PATH)) {
				::ReleaseBuffer(volumePath);
				std::wstring fileSystemName;
				if (::GetVolumeInformationW(volumePath.c_str(), nullptr, 0, nullptr, nullptr, nullptr, ::GetBuffer(fileSystemName, MAX_PATH), MAX_PATH)) {
					static std::set<std::wstring> localPhysicalNameSet({L"NTFS", L"FAT32", L"exFAT", L"ReFS"});
					if (localPhysicalNameSet.find(fileSystemName) == localPhysicalNameSet.end()) {
						m_optFileStorageType.emplace(FileStorageType::VirtualCloud);
					}
				}
			}
		}
		if (!m_optFileStorageType.has_value()) {
			m_optFileStorageType.emplace(FileStorageType::LocalPhysical);
		}

	}
	return m_optFileStorageType.value();
}

const int& CShellFile::GetIconFullIndex() const
{
	if (!m_optIconFullIndex.has_value()) {
		SHFILEINFO sfi = {};
		SHGetFileInfo((LPCTSTR)m_absoluteIdl.ptr(),
			0,
			&sfi,
			sizeof(sfi),
			SHGFI_PIDL | SHGFI_ICON | SHGFI_SYSICONINDEX | SHGFI_OVERLAYINDEX);
		m_optIconFullIndex.emplace(sfi.iIcon);
	}
	return m_optIconFullIndex.value();
}

const int CShellFile::GetIconIndex() const
{
	return GetIconFullIndex() & 0x00FFFFFF;
}

const int CShellFile::GetIconOverlayIndex() const
{
	return GetIconFullIndex() >> 24;
}

CBitmap CShellFile::GetIconBitmap() const
{
	CIcon iconBase = CImageList::GetInstance()->GetIcon(GetIconIndex());
	FALSE_THROW(iconBase);

	CIcon iconOverlay;
	if (GetIconOverlayIndex()) {
		int overlayImageIndex = CImageList::GetInstance()->GetOverlayImage(GetIconOverlayIndex());
		iconOverlay = CImageList::GetInstance()->GetIcon(overlayImageIndex);
		FALSE_THROW(iconOverlay);
	} 

	CDC dc;
	dc.CreateCompatibleDC(NULL);
	FALSE_THROW(dc)

	//Create Bitmap
	BITMAPINFO bmi = {};
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = 16;
	bmi.bmiHeader.biHeight = -16; // top-down
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	void* pvBits = nullptr;
	CBitmap bmp;
	bmp.CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &pvBits, nullptr, 0);
	HGDIOBJ old = dc.SelectObject(bmp);

	//Small Icon
	dc.DrawIconEx(iconBase, CRect(0, 0, 16, 16), 0, nullptr, DI_NORMAL);
	//Overlay Icon
	if (iconOverlay) {
		dc.DrawIconEx(iconOverlay, CRect(0, 0, 16, 16), 0, nullptr, DI_NORMAL);
	}
	//Reset DC
	dc.SelectObject(old);

	return bmp;
}

//const std::wstring& CShellFile::GetIconKey() const
//{
//	if (!m_optIconKey.has_value()) {
//		static std::set<std::wstring> excludeExtSet({L".exe", L".ico", L".lnk", L"known", L"drive"});
//		std::wstring key = L"DEFAULT";
//		if (!m_absoluteIdl || GetPath().empty()) {
//			key = L"DEFAULT";
//		} else if (!GetDispExt().empty() && excludeExtSet.find(GetDispExt()) == excludeExtSet.end() && GetAttributes() != 0/* && GetFileStorageType() == FileStorageType::LocalPhysical*/) {
//			key = GetDispExt();
//		} else {
//			key = GetPath();
//		}
//		m_optIconKey.emplace(key);
//	}
//	return m_optIconKey.value();
//}
//
//CIcon CShellFile::GetIcon() const
//{
//	return CImageList::GetInstance()->GetIcon(GetIconIndex());
//	//SHFILEINFO sfi = { 0 };
//	//::SHGetFileInfo((LPCTSTR)m_absoluteIdl.ptr(), 0, &sfi, sizeof(SHFILEINFO), SHGFI_PIDL | SHGFI_ICON | SHGFI_SMALLICON | SHGFI_ADDOVERLAYS);
//	//return CIcon(sfi.hIcon);
//}


//std::pair<std::shared_ptr<CIcon>, FileIconStatus> CShellFile::GetLockIcon()
//{
//	std::lock_guard<std::mutex> lock(m_mtxIcon);
//	return m_icon;
//}
//
//void CShellFile::SetLockIcon(std::pair<std::shared_ptr<CIcon>, FileIconStatus>& icon)
//{
//	std::lock_guard<std::mutex> lock(m_mtxIcon);
//	m_icon = icon;
//}

std::optional<FileTimes> CShellFile::GetFileTimes()
{
	return shell::GetFileTimes(GetParentShellFolderPtr(), GetChildIdl());
}

std::optional<FILETIME> CShellFile::GetLastWriteTime()
{
	PROPVARIANT pv{};

	CShellComPtr<IShellFolder2> pShellFolder2;
	FAILED_THROW(GetParentShellFolderPtr().QueryInterface(&pShellFolder2));

	if (SUCCEEDED(pShellFolder2.Call(
		&IShellFolder2::GetDetailsEx,
		GetChildIdl().ptr(),
		reinterpret_cast<const SHCOLUMNID*>(&PKEY_DateModified),
		reinterpret_cast<VARIANT*>(&pv)))){
		if (pv.vt == VT_FILETIME || pv.vt == VT_DATE) {
			FILETIME ft{};
			FAILED_THROW(::PropVariantToFileTime(
				pv,
				PSTF_LOCAL,
				&ft));
			FAILED_THROW(::PropVariantClear(&pv));
			return ft;
		} else {
			FAILED_THROW(::PropVariantClear(&pv));
			return std::nullopt;
		}
	} else {
		return std::nullopt;
	}


}

bool CShellFile::GetFileSize(ULARGE_INTEGER& size/*, std::shared_future<void> future*/)
{
	return shell::GetFileSize(size, m_pParentShellFolder, m_childIdl);
}

std::pair<ULARGE_INTEGER, FileSizeStatus> CShellFile::ReadSize()
{
	return m_size;
}


std::pair<ULARGE_INTEGER, FileSizeStatus> CShellFile::GetSize(const FileSizeArgs& args, std::function<void()> changed)
{
	switch (m_size.second) {
	case FileSizeStatus::None:
	{
		ULARGE_INTEGER size = { 0 };
		if (GetFileSize(size/*, nullptr*/)) {
			m_size = std::make_pair(size, FileSizeStatus::Available);
		} else {
			m_size = std::make_pair(size, FileSizeStatus::Unavailable);
		}
	}
		break;
	case FileSizeStatus::Available:
	case FileSizeStatus::Unavailable:
	case FileSizeStatus::Calculating:
		break;
	}
	return m_size;
}

std::pair<FileTimes, FileTimeStatus> CShellFile::GetFileTimes(const FileTimeArgs& args, std::function<void()> changed)
{
	switch (m_fileTimes.second) {
	case FileTimeStatus::None:
	{
		if (auto times = GetFileTimes(); times.has_value()) {
			m_fileTimes = std::make_pair(times.value(), FileTimeStatus::Available);
		} else {
			m_fileTimes = std::make_pair(FileTimes(), FileTimeStatus::Unavailable);
		}
	}
	break;
	case FileTimeStatus::Available:
	case FileTimeStatus::Unavailable:
		break;
	}
	return m_fileTimes;
}

std::pair<FILETIME, FileTimeStatus> CShellFile::GetLastWriteTime(const FileTimeArgs& args, std::function<void()> changed)
{
	switch (m_lastWriteTime.second) {
	case FileTimeStatus::None:
	{
		if (auto time = GetLastWriteTime(); time.has_value()) {
			m_lastWriteTime = std::make_pair(time.value(), FileTimeStatus::Available);
		} else {
			m_lastWriteTime = std::make_pair(FILETIME(), FileTimeStatus::Unavailable);
		}
	}
	break;
	case FileTimeStatus::Available:
	case FileTimeStatus::Unavailable:
		break;
	}
	return m_lastWriteTime;
}

bool CShellFile::GetIsExist()
{
	auto a = ::PathFileExistsW(GetPath().c_str());
	auto b = shell::GetDisplayNameOf(m_pParentShellFolder, m_childIdl.ptr(), SHGDN_FORPARSING);

	ULONG chEaten = 0;
	ULONG dwAttributes = 0;
	auto desktop(CKnownFolderManager::GetInstance()->GetDesktopFolder());
	CIDL absIdl;
	auto c = SUCCEEDED(desktop->GetShellFolderPtr().Call(
		&IShellFolder::ParseDisplayName,
		nullptr,
		nullptr,
		const_cast<LPWSTR>(GetPath().c_str()),
		&chEaten,
		absIdl.ptrptr(),
		&dwAttributes));

	if (b.empty() || !c) {
		return false;
	} else {
		return true;
	}

}


void CShellFile::ResetSize()
{
	m_size = std::make_pair(ULARGE_INTEGER{ 0 }, FileSizeStatus::None);
}

void CShellFile::ResetTime()
{
	m_fileTimes = std::make_pair(FileTimes(), FileTimeStatus::None);
}

void CShellFile::Reset()
{
	ResetOpts();

	ResetSize();
	ResetTime();
}

bool CShellFile::IsInvalid() const
{
	return !::PathFileExists(GetPath().c_str());
}


bool CShellFile::IsDirectory() const
{
	return GetAttributes() & FILE_ATTRIBUTE_DIRECTORY;
}

void CShellFile::Execute(const wchar_t* lpVerb)
{
	SHELLEXECUTEINFO	sei = { 0 };
	sei.cbSize = sizeof(SHELLEXECUTEINFO);
	sei.fMask = SEE_MASK_INVOKEIDLIST | SEE_MASK_NOASYNC ;
	sei.lpVerb = lpVerb;
	sei.nShow = SW_SHOWNORMAL;
	sei.lpIDList = (LPVOID)(GetAbsoluteIdl().ptr());

	::ShellExecuteEx(&sei);
}

void CShellFile::Load(const std::wstring& path)
{
	ResetOpts();
	m_optPath.emplace(path);
	if (path.empty() || path[0] != L':' && !::PathFileExistsW(path.c_str())) {
		//Invalid
	} else {
		m_absoluteIdl = CIDL(path.c_str());
		m_parentIdl = m_absoluteIdl.CloneParentIDL();
		m_childIdl = m_absoluteIdl.CloneLastID();
		m_pParentShellFolder = shell::DesktopBindToShellFolder(m_parentIdl);
	}
}

void CShellFile::Open()
{
	Execute(nullptr);
}

void CShellFile::RunAs()
{
	Execute(L"RunAs");
}

void CShellFile::AddToRecentDocs()
{
	::SHAddToRecentDocs(SHARD::SHARD_PIDL, m_parentIdl.m_pIDL);
	::SHAddToRecentDocs(SHARD::SHARD_PIDL, m_absoluteIdl.m_pIDL);
}



