#pragma once
#include "FileIconCell.h"
#include "BindColumn.h"
#include "Launcher.h"
#include "ShellFile.h"
#include "ShellFolder.h"
#include "CellProperty.h"
#include "KnownFolder.h"
#include "ResourceIDFactory.h"
#include "FilerWnd.h"
#include "FilerApplication.h"


class CLauncherCell:public CFileIconCell
{
	using item_type = std::shared_ptr<CLauncher>;
	using base = CFileIconCell;
private:
	virtual std::wstring GetShortName();
public:
	using CFileIconCell::CFileIconCell;
	virtual ~CLauncherCell() = default;

	virtual std::shared_ptr<CShellFile> GetShellFile() const override;
	virtual void PaintContent(CDirect2DWrite* pDirect, CRectF rcPaint) override;
	virtual void OnLButtonDblClk(const LButtonDblClkEvent& e) override;
	//virtual void OnContextMenu(const ContextMenuEvent& e) override;
};