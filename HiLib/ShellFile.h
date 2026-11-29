#pragma once
#include "getter_macro.h"
#include "MyString.h"
#include "MyDC.h"
#include "MyIcon.h"
#include "IDL.h"
#include "ShellFunction.h"
#include "JsonSerializer.h"
#include "named_arguments.h"
#include <future>
#include <chrono>
#include <optional>
#include <atlcom.h>
#include "ShellComPtr.h"

#include <boost/preprocessor/cat.hpp>
#include <boost/preprocessor/seq/fold_left.hpp>
#include <boost/preprocessor/variadic/to_seq.hpp>
#include <boost/preprocessor/seq/for_each.hpp>

#include <commoncontrols.h>
#include <commctrl.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <wincodec.h>
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "windowscodecs.lib")

#include "reactive_vector.h"




#define OPT_RESET(r, data, elem) BOOST_PP_CAT(BOOST_PP_CAT(m_opt, elem), .reset());
#define DECLARE_RESET_OPTS(...) void ResetOpts(){BOOST_PP_SEQ_FOR_EACH(OPT_RESET, _, BOOST_PP_VARIADIC_TO_SEQ(__VA_ARGS__))}

#define OPT_RELEASE(r, data, elem) BOOST_PP_CAT(BOOST_PP_CAT(m_p, elem), .Release());
#define DECLARE_RELEASE_COMPTRS(...) void ReleaseComPtrs(){BOOST_PP_SEQ_FOR_EACH(OPT_RELEASE, _, BOOST_PP_VARIADIC_TO_SEQ(__VA_ARGS__))}


class CShellFolder;
struct FileSizeArgs;
struct FileTimeArgs;

bool GetDirSize(std::wstring path, ULARGE_INTEGER& size, std::function<void()> cancel);

struct findclose
{
	void operator()(HANDLE handle)const
	{
		if (!::FindClose(handle)) {
			//FILE_LINE_FUNC_TRACE;
		}
	}

};

enum class FileSizeStatus
{
	None,
	Available,
	Calculating,
	Unavailable,
};

enum class FileIconStatus
{
	None,
	Available,
	Loading,
};

enum class FileTimeStatus
{
	None,
	Available,
	AvailableLoading,
	Loading,
	Unavailable,
};

enum class FileStorageType
{
	LocalPhysical,
	VirtualCloud,
	NotFount,

};

class CImageList
{
private:
	CComPtr<IImageList> m_pImageList;
	CImageList()
	{
		::SHGetImageList(SHIL_SMALL, IID_PPV_ARGS(&m_pImageList));
	}
public:

	CIcon GetIcon(int iconIndex)
	{
		HICON hIcon = NULL;
		FAILED_THROW(m_pImageList->GetIcon(iconIndex, ILD_NORMAL, &hIcon));
		return hIcon;
	}
	int GetOverlayImage(int overlayIndex)
	{
		int iIndex;
		FAILED_THROW(m_pImageList->GetOverlayImage(overlayIndex, &iIndex));
		return iIndex;
	}
	static CImageList* GetInstance()
	{
		static CImageList list;
		return &list;
	}


};

class CShellFile: public std::enable_shared_from_this<CShellFile>
{
protected:
	CShellComPtr<IShellFolder> m_pParentShellFolder;
	CIDL m_parentIdl;
	CIDL m_childIdl;
	CIDL m_absoluteIdl;

	std::pair<FILETIME, FileTimeStatus> m_lastWriteTime = std::make_pair(FILETIME(), FileTimeStatus::None);
	std::pair<FileTimes, FileTimeStatus> m_fileTimes = std::make_pair(FileTimes(), FileTimeStatus::None);

	std::pair<ULARGE_INTEGER, FileSizeStatus> m_size = std::make_pair(ULARGE_INTEGER(), FileSizeStatus::None);
	//std::pair<std::shared_ptr<CIcon>, FileIconStatus> m_icon = std::make_pair(std::shared_ptr<CIcon>(nullptr), FileIconStatus::None);

public:
	//Constructor
	CShellFile() {}
	CShellFile(const std::wstring& path);

	CShellFile(CShellComPtr<IShellFolder> pParentShellFolder, CIDL&& parentIDL, CIDL&& childIDL, std::wstring&& path, std::wstring&& path_name, std::wstring&& path_ext)
		:m_pParentShellFolder(pParentShellFolder),
		m_parentIdl(std::forward<CIDL>(parentIDL)), 
		m_childIdl(std::forward<CIDL>(childIDL)),
		m_optPath(std::forward<std::wstring>(path)),
		m_optPathName(std::forward<std::wstring>(path_name)),
		m_optPathExt(std::forward<std::wstring>(path_ext)),
		m_absoluteIdl(m_parentIdl + m_childIdl)
	{
		if (!m_absoluteIdl) {
			::SHGetSpecialFolderLocation(NULL, CSIDL_DESKTOP, m_absoluteIdl.ptrptr());
		}
		//GetDispName();
		//GetPathName();
	}
	template<typename... _Args>
	CShellFile(CShellComPtr<IShellFolder> pParentShellFolder, const CIDL parentIdl, const CIDL childIdl, _Args... args)
		:m_pParentShellFolder(pParentShellFolder), m_absoluteIdl(parentIdl + childIdl), m_parentIdl(parentIdl), m_childIdl(childIdl),
		m_optPath(::get(arg<"path"_s>(), args..., default_(std::nullopt))),
		m_optPathName(::get(arg<"path_name"_s>(), args..., default_(std::nullopt))),
		m_optPathExt(::get(arg<"path_ext"_s>(), args..., default_(std::nullopt)))
	{
		if (!m_absoluteIdl) {
			::SHGetSpecialFolderLocation(NULL, CSIDL_DESKTOP, m_absoluteIdl.ptrptr());
		}
		//GetDispName();
		//GetPathName();
		//if (m_pHeaderColumn) {
		//	m_pHeaderColumn->SetSheetPtr(this);
		//	PushColumn(m_pHeaderColumn);
		//}

	}
	
	//Operator
	bool operator == (const CShellFile& rhs) const
	{
		return GetPath() == rhs.GetPath();
	}
	bool operator != (const CShellFile& rhs) const
	{
		return GetPath() != rhs.GetPath();
	}

	//Destructor
	virtual ~CShellFile();
	
	//Getter 
	CShellComPtr<IShellFolder> GetParentShellFolderPtr(){return m_pParentShellFolder;}
	const CIDL& GetAbsoluteIdl() const { return m_absoluteIdl; }
	const CIDL& GetParentIdl() const { return m_parentIdl; }
	const CIDL& GetChildIdl() const { return m_childIdl; }

	//Lazy Evaluation Getter
	DECLARE_LAZY_GETTER(std::wstring, Path);
	DECLARE_LAZY_GETTER(std::wstring, PathName);
	DECLARE_LAZY_GETTER(std::wstring, PathNameWithoutExt);
	DECLARE_LAZY_GETTER(std::wstring, PathExt);
	DECLARE_LAZY_GETTER(std::wstring, PathWithoutExt);
	DECLARE_LAZY_GETTER(std::wstring, DispName);
	DECLARE_LAZY_GETTER(std::wstring, DispExt);
	DECLARE_LAZY_GETTER(std::wstring, DispNameWithoutExt);
	
	DECLARE_LAZY_GETTER(std::wstring, TypeName);

	DECLARE_LAZY_GETTER(DWORD, Attributes);
	DECLARE_LAZY_GETTER(SFGAOF, SFGAO);
	DECLARE_LAZY_GETTER(FileStorageType, FileStorageType)

	DECLARE_LAZY_GETTER(int, IconFullIndex);
	const int GetIconIndex() const;
	const int GetIconOverlayIndex() const;


	//DECLARE_LAZY_GETTER(std::wstring, IconKey);

	DECLARE_RESET_OPTS(Path, PathName, PathNameWithoutExt, PathExt, PathWithoutExt, DispName, DispExt, DispNameWithoutExt, TypeName, Attributes, SFGAO, FileStorageType, IconFullIndex)
	
	
	//Non-lazy
	CBitmap GetIconBitmap() const;

	//CIcon GetIcon() const;
	bool GetIsExist();

	virtual void SetFileNameWithoutExt(const std::wstring& wstrNameWoExt, HWND hWnd = NULL);
	virtual void SetExt(const std::wstring& wstrExt, HWND hWnd = NULL);

	//LastWrite
	std::optional<FileTimes> GetFileTimes();
	virtual std::pair<FileTimes, FileTimeStatus> GetFileTimes(const FileTimeArgs& args, std::function<void()> changed = nullptr);

	std::optional<FILETIME> GetLastWriteTime();
	virtual std::pair<FILETIME, FileTimeStatus> GetLastWriteTime(const FileTimeArgs& args, std::function<void()> changed = nullptr);

	//Size
	bool GetFileSize(ULARGE_INTEGER& size/*, std::shared_future<void> future*/);
	virtual std::pair<ULARGE_INTEGER, FileSizeStatus> GetSize(const FileSizeArgs& args, std::function<void()> changed = nullptr);
	virtual std::pair<ULARGE_INTEGER, FileSizeStatus> ReadSize();

	//Icon
	//virtual std::pair<std::shared_ptr<CIcon>, FileIconStatus> GetIcon(std::function<void(CShellFile*)>& changedAction);

	//bool HasIconInCache();
	bool IsInvalid() const;
	bool IsDirectory() const;
	virtual void Reset();
	virtual void Execute(const wchar_t* lpVerb);
	virtual void Load(const std::wstring& path);
	virtual void Open();
	virtual void RunAs();
	virtual void AddToRecentDocs();

private:
	//virtual void ResetIcon();
	virtual void ResetSize();
	virtual void ResetTime();

	//std::pair<std::shared_ptr<CIcon>, FileIconStatus> GetLockIcon();
	//void SetLockIcon(std::pair<std::shared_ptr<CIcon>, FileIconStatus>& icon);
public:
	friend void to_json(json& j, const CShellFile& o)
	{
		json_safe_to(j, "Path", o.GetPath());
	}
	friend void from_json(const json& j, CShellFile& o)
	{
		std::wstring path;
		json_safe_from(j, "Path", path);
		o.CShellFile::Load(path);
	}
};


class CShellInvalidFile :public CShellFile
{
private:
	std::wstring m_null = std::wstring();
public:
	//Constructor
	CShellInvalidFile() {}

	//Destructor
	virtual ~CShellInvalidFile(){}

	virtual const std::wstring& GetPath() const override{ return m_null; }
	virtual const std::wstring& GetDispNameWithoutExt() const override { return m_null; }
	virtual const std::wstring& GetDispName() const override { return m_null; }
	virtual const std::wstring& GetDispExt() const override { return m_null; }
	virtual void Open() override {/* Do Nothing */ }

	//Icon
//	virtual std::pair<std::shared_ptr<CIcon>, FileIconStatus> GetIcon(std::function<void(CShellFile*)>& changedAction)override;
};

template<>
struct adl_vector_item<std::shared_ptr<CShellFile>>
{
	static std::shared_ptr<CShellFile> clone(const std::shared_ptr<CShellFile>& item)
	{
		return item;
	}

	static void bind(std::shared_ptr<CShellFile>& src, std::shared_ptr<CShellFile>& dst)
	{
		// Do Nothing, Shared pointer binding is not necessary in this context
	}
};

template<>
struct adl_vector<std::shared_ptr<CShellFile>>
{
	static std::vector<std::shared_ptr<CShellFile>> clone(const std::vector<std::shared_ptr<CShellFile>>& item)
	{
		return std::vector<std::shared_ptr<CShellFile>>(item);
	}

	// ここを要素型の参照ではなく vector の参照を受けるシグネチャに合わせる
	static void bind(std::vector<std::shared_ptr<CShellFile>>& src, std::vector<std::shared_ptr<CShellFile>>& dst)
	{
		// Do Nothing, Shared pointer binding is not necessary in this context
	}
};
