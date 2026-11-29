#pragma once
#include "TextCell.h"
#include "BindRow.h"
#include "FileLastWriteColumn.h"
#include "ShellFile.h"
#include "ShellFolder.h"
#include "CellProperty.h"
#include <sigslot/signal.hpp>

template<typename T>
class CFileLastWriteCell:public CTextCell
{
private:
	mutable sigslot::connection m_conDelayUpdateAction;
	mutable sigslot::connection m_conLastWriteChanged;

public:
	virtual const FileTimeArgs& GetFileTimeArgs() const
	{
		static const FileTimeArgs value; return value;
	}


public:
	CFileLastWriteCell(CGridView* pSheet, CRow* pRow, CColumn* pColumn)
		:CTextCell(pSheet, pRow, pColumn)
	{
	}

	virtual ~CFileLastWriteCell()
	{
		m_conDelayUpdateAction.disconnect();
		m_conLastWriteChanged.disconnect();
	}

	virtual std::wstring GetString() const override
	{
		try {
			auto spFile = GetShellFile();
			auto changed = [wp = std::weak_ptr<const CFileLastWriteCell>(std::dynamic_pointer_cast<const CFileLastWriteCell<T>>(shared_from_this()))]()->void {
				if (auto sp = wp.lock()) {
					sp->m_conDelayUpdateAction = sp->GetGridPtr()->SignalPreDelayUpdate.connect(
						[wp]()->void {
							if (auto sp = wp.lock()) {
								if (auto nonconst_sp = std::const_pointer_cast<CFileLastWriteCell<T>>(sp)) {
									nonconst_sp->OnPropertyChanged(L"value");
								}
							}
						});
					sp->GetGridPtr()->DelayUpdate();
				}
			};

			auto time = spFile->GetLastWriteTime(GetFileTimeArgs(), changed);
			switch (time.second) {
				case FileTimeStatus::None:
					return L"-";
				case FileTimeStatus::Available:
				case FileTimeStatus::AvailableLoading:
					if (!time.first.dwLowDateTime && !time.first.dwHighDateTime) {
						return L"-";
					} else {
						return shell::FileTime2String(&(time.first));
					}
				case FileTimeStatus::Loading:
					return L"...";
				case FileTimeStatus::Unavailable:
					return L"-";
				default:
					return L"";
			}
		}
		catch (...) {
			return L"err";
		}
	}


private:
	virtual std::shared_ptr<CShellFile> GetShellFile() const
	{
		if (auto p = dynamic_cast<CBindRow<T>*>(m_pRow)) {
			return p->GetItem<std::shared_ptr<CShellFile>>();
		} else {
			return nullptr;
		}
	}
};

