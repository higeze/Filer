#include "FavoritesGridView.h"
#include "FavoriteEditDlg.h"
#include "BindColumn.h"
#include "BindRow.h"
#include "FavoritesColumn.h"
#include "FavoriteCell.h"

#include "ShellFile.h"
#include "ShellFolder.h"

#include "Debug.h"
#include "ApplicationProperty.h"
#include "SheetEventArgs.h"
#include "Cursorer.h"
#include "FavoritesItemDragger.h"
#include "FilerWnd.h"
#include "Celler.h"
#include "MyMenu.h"
#include "TextBlock.h"
#include "DockPanel.h"
#include "Dispatcher.h"

extern std::shared_ptr<CApplicationProperty> g_spApplicationProperty;

CFavoritesGridView::CFavoritesGridView(CD2DWControl* pParentControl)
	:CBindGridView(pParentControl,
		arg<"bindtype"_s>() = BindType::Row,
		arg<"columns"_s>() = std::vector<std::shared_ptr<CColumn>>{std::make_shared<CFavoritesColumn>(this)})
{
	IsFocusable.set(false);
	m_pVScroll->SetVisibility(Visibility::Hidden);
	m_pHScroll->SetVisibility(Visibility::Disabled);

	m_spItemDragger = std::make_shared<CFavoritesItemDragger>();

	CellLButtonDblClk.connect(std::bind(&CFavoritesGridView::OnCellLButtonDblClk,this,std::placeholders::_1));
}

void CFavoritesGridView::OnCreate(const CreateEvt& e)
{
	//Base Create
	CBindGridView::OnCreate(e);

	//List
	OpenFavorites();

	SubmitUpdate();
}

void CFavoritesGridView::OnKeyDown(const KeyDownEvent& e)
{
	//m_keepEnsureVisibleFocusedCell = false;
	switch (e.Char) {
		case 'R':
			if (::IsKeyDown(VK_CONTROL)) {
				Reload();
				(*e.HandledPtr) = true;
			}
			break;
		default:
			CBindGridView::OnKeyDown(e);
	}
}

void CFavoritesGridView::OnContextMenu(const ContextMenuEvent& e)
{
	//
	auto me = std::dynamic_pointer_cast<CFavoritesGridView>(shared_from_this());
	CContextMenu2 menu;
	menu.Add(
		std::make_unique<CMenuItem2>(L"Edit", &CFavoritesGridView::OnCommandEdit, me),
		std::make_unique<CMenuItem2>(L"Delete", &CFavoritesGridView::OnCommandDelete, me)
	);
	menu.Popup(GetWndPtr()->m_hWnd, CPointU(e.PointInScreen.x, e.PointInScreen.y));
	*e.HandledPtr = TRUE;
}

void CFavoritesGridView::OnCommandEdit()
{
	auto spDlg = std::make_shared<CFavoriteEditDlg>(this, ItemsSource.get_unconst()->at(m_spCursorer->GetFocusedCell()->GetRowPtr()->GetIndex<VisTag>()));

	spDlg->OnCreate(CreateEvt(GetWndPtr(), GetWndPtr(), CRectF()));
	spDlg->Measure(CSizeF(FLT_MAX, FLT_MAX));
	spDlg->Arrange(CRectF(GetWndPtr()->GetCursorPosInWnd(), spDlg->DesiredSize()));
	GetWndPtr()->SetFocusToControl(spDlg);
}

void CFavoritesGridView::OnCommandDelete()
{
	if (m_spCursorer->GetFocusedCell()) {
		ItemsSource.erase(ItemsSource.get_unconst()->cbegin() + m_spCursorer->GetFocusedCell()->GetRowPtr()->GetIndex<VisTag>());
		SubmitUpdate();
	}
}

void CFavoritesGridView::OpenFavorites()
{
	LOG_THIS_1("CFavoritesGridView::OpenFavorites");

	LOG_SCOPED_TIMER_THIS_1("OpenFavorites Total");

	//Celler
	m_spCeller->Clear();
	//Cursor
	m_spCursorer->Clear();

	m_allCells.clear();
	//for (auto colPtr : m_allCols) {
	//	std::dynamic_pointer_cast<CMapColumn>(colPtr)->Clear();
	//	colPtr->SetIsMeasureValid(false);
	//}

	PostUpdate(Updates::Sort);
	PostUpdate(Updates::ColumnVisible);
	PostUpdate(Updates::RowVisible);
	PostUpdate(Updates::Column);
	PostUpdate(Updates::Row);
	PostUpdate(Updates::Invalidate);
}

void CFavoritesGridView::OnCellLButtonDblClk(const CellEventArgs& e)
{
	if(auto p = dynamic_cast<CFavoriteCell*>(e.CellPtr)){
		auto pFile = p->GetShellFile();
		if (pFile != nullptr && typeid(*pFile) != typeid(CShellInvalidFile)) {
			FileChosen(p->GetShellFile());
		}
	}
	SubmitUpdate();
}

void CFavoritesGridView::MoveRow(int indexTo, typename RowTag::SharedPtr spFrom)
{
	::OutputDebugStringW(L"BeforeMove\n");
	for (auto iter = ItemsSource.get_unconst()->begin(); iter != ItemsSource.get_unconst()->end(); ++iter) {
		::OutputDebugStringW(std::format(L"{}, {}\n", *(*iter)->Path, *(*iter)->ShortName).c_str());
	}

	int from = spFrom->GetIndex<VisTag>();
	int to = indexTo > from ? indexTo - 1 : indexTo;

	auto fromIter = ItemsSource->cbegin() + (from - GetFrozenCount<RowTag>());
	auto temp = *fromIter;
	ItemsSource.erase(fromIter);
	
	::OutputDebugStringW(L"AfterEraseFrom\n");
	for (auto iter = ItemsSource.get_unconst()->begin(); iter != ItemsSource.get_unconst()->end(); ++iter) {
		::OutputDebugStringW(std::format(L"{}, {}\n", *(*iter)->Path, *(*iter)->ShortName).c_str());
	}
	::OutputDebugStringW(L"ErasedFrom\n");
	::OutputDebugStringW(std::format(L"{}, {}\n", *temp->Path, *temp->ShortName).c_str());

	auto toIter = ItemsSource->cbegin() + (to - GetFrozenCount<RowTag>());
	ItemsSource.insert(toIter, temp);

	::OutputDebugStringW(L"ErasedFrom\n");
	::OutputDebugStringW(std::format(L"{}, {}\n", *temp->Path, *temp->ShortName).c_str());

	::OutputDebugStringW(L"AfterMove\n");
	for (auto iter = ItemsSource.get_unconst()->begin(); iter != ItemsSource.get_unconst()->end(); ++iter) {
		::OutputDebugStringW(std::format(L"{}, {}\n", *(*iter)->Path, *(*iter)->ShortName).c_str());
	}

	Reload();
}

void CFavoritesGridView::Reload()
{
	for (auto iter = ItemsSource.get_unconst()->begin(); iter != ItemsSource.get_unconst()->end(); ++iter) {
		(*iter)->SetLockShellFile(nullptr);
	}
	OpenFavorites();
	SubmitUpdate();
}
