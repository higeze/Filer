#pragma once
#include "BindGridview.h"
#include "Favorite.h"

class CShellFile;

class CFavoritesGridView : public CBindGridView<std::shared_ptr<CFavorite>>
{
public:
	std::function<void(const std::shared_ptr<CShellFile>&)> FileChosen;

public:
	CFavoritesGridView( CD2DWControl* pParentControl = nullptr);
	virtual ~CFavoritesGridView(void) = default;

	virtual void OnCreate(const CreateEvt& e) override;
	virtual void OnKeyDown(const KeyDownEvent& e) override;
	virtual void OnContextMenu(const ContextMenuEvent& e) override;

	
	void OnCommandDelete();
	void OnCommandEdit();


	void OnCellLButtonDblClk(const CellEventArgs& e);
	void OpenFavorites();
	void UpdateFilter() override {/*Do nothing*/}
	void Reload();

	virtual void MoveRow(int indexTo, typename RowTag::SharedPtr spFrom) override;
};

