#include "DriveFolder.h"
#include "Debug.h"
#include "ThreadSafeDriveFolderManager.h"

CDriveFolder::CDriveFolder(CShellComPtr<IShellFolder> pParentShellFolder, CIDL parentIdl, CIDL childIdl, CShellComPtr<IShellFolder> pShellFolder)
	:CKnownDriveBaseFolder(pParentShellFolder, parentIdl, childIdl, pShellFolder)
{
}

std::shared_ptr<CDriveFolder> CDriveFolder::Clone()const
{
	return std::make_shared<CDriveFolder>(m_pParentShellFolder, m_parentIdl, m_childIdl, GetShellFolderPtr());
}

const std::wstring& CDriveFolder::GetDispExt() const
{
	if (!m_optDispExt.has_value()) {
		m_optDispExt.emplace(L"drive");
	}
	return m_optDispExt.value();
}

std::pair<ULARGE_INTEGER, FileSizeStatus> CDriveFolder::GetSize(const FileSizeArgs& spArgs, std::function<void()> changed)
{
	auto [avail, total, free] = GetSizes();
	if (total.QuadPart == 0) {
		return std::make_pair(ULARGE_INTEGER{ 0 }, FileSizeStatus::Unavailable);
	} else {
		ULARGE_INTEGER used = { 0 };
		used.QuadPart = total.QuadPart - free.QuadPart;
		return std::make_pair(used, FileSizeStatus::Available);
	}
}

std::tuple<ULARGE_INTEGER, ULARGE_INTEGER, ULARGE_INTEGER> CDriveFolder::GetSizes()
{
	ULARGE_INTEGER avail = { 0 };
	ULARGE_INTEGER total = { 0 };
	ULARGE_INTEGER free = { 0 };
	if (::GetDiskFreeSpaceExW(GetPath().c_str(), &avail, &total, &free)) {
		return { avail, total, free };
	} else {
		return { {0}, {0}, {0} };
	}
}



CDriveFolderManager::CDriveFolderManager()
{
	Update();
}

void CDriveFolderManager::Update()
{
	shell::CThreadSafeDriveFolderManager::GetInstance()->Update();

	m_driveFolders.clear();
	
	CShellComPtr<IShellFolder> pDesktopFolder;
	::SHGetDesktopFolder(&pDesktopFolder);

	auto& map = shell::CThreadSafeDriveFolderManager::GetInstance()->GetPathIdlMap();
	for(auto& pair : map){
		auto parentIdl = pair.second.CloneParentIDL();
		auto childIdl = pair.second.CloneLastID();

		CShellComPtr<IShellFolder> pShellFolder;
		CShellComPtr<IShellFolder> pParentShellFolder;

		if (SUCCEEDED(pDesktopFolder.Call(&IShellFolder::BindToObject, pair.second.ptr(), nullptr, IID_IShellFolder, (void**)&pShellFolder)) &&
			((parentIdl && SUCCEEDED(pDesktopFolder.Call(&IShellFolder::BindToObject, parentIdl.ptr(), nullptr, IID_IShellFolder, (void**)&pParentShellFolder))) ||
			(!parentIdl && SUCCEEDED(::SHGetDesktopFolder(&pParentShellFolder))))) {
			m_driveFolders.push_back(std::make_shared<CDriveFolder>(pParentShellFolder, parentIdl, childIdl, pShellFolder));
		} else {
			LOG_THIS_1("nonenum");
		}
	}

}

bool CDriveFolderManager::IsExist(const std::wstring& path)
{
	auto iter = std::find_if(m_driveFolders.begin(), m_driveFolders.end(), [path](const auto& folder)->bool {return boost::iequals(folder->GetPath(), path); });
	return iter != m_driveFolders.end();
}

std::shared_ptr<CDriveFolder> CDriveFolderManager::GetDriveFolderByIDL(CIDL& idl)
{
	auto iter = std::find_if(m_driveFolders.begin(), m_driveFolders.end(), [idl](const auto& folder)->bool {return folder->GetAbsoluteIdl() == idl; });
	if (iter == m_driveFolders.end()) {
		return nullptr;
	} else {
		return *iter;
	}
}

std::shared_ptr<CDriveFolder> CDriveFolderManager::GetDriveFolderByPath(const std::wstring& path)
{
	auto iter = std::find_if(m_driveFolders.begin(), m_driveFolders.end(), [path](const auto& folder)->bool {return boost::iequals(folder->GetPath(), path); });
	if (iter == m_driveFolders.end()) {
		return nullptr;
	} else {
		return *iter;
	}
}

