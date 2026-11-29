#pragma once
#include "KnownFolder.h"

class CDriveFolder :public CKnownDriveBaseFolder
{
public:
	CDriveFolder(CShellComPtr<IShellFolder> pParentShellFolder, CIDL parentIdl, CIDL childIdl, CShellComPtr<IShellFolder> pShellFolder = nullptr);
	virtual ~CDriveFolder() {}
	std::shared_ptr<CDriveFolder> Clone()const;
	virtual const std::wstring& GetDispExt() const override;
	virtual std::pair<ULARGE_INTEGER, FileSizeStatus> GetSize(const FileSizeArgs& args, std::function<void()> changed = nullptr)override;
	std::tuple<ULARGE_INTEGER, ULARGE_INTEGER, ULARGE_INTEGER> GetSizes();
};


class CDriveFolderManager
{
private:
	std::vector<std::shared_ptr<CDriveFolder>> m_driveFolders;
public:
	static CDriveFolderManager* GetInstance()
	{
		static CDriveFolderManager mgr;
		return &mgr;
	}

public:
	CDriveFolderManager();
	void Update();
	bool IsExist(const std::wstring& path);
	std::shared_ptr<CDriveFolder> GetDriveFolderByIDL(CIDL& idl);
	std::shared_ptr<CDriveFolder> GetDriveFolderByPath(const std::wstring& path);
};
