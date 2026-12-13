#pragma once
#include "D2DWDialog.h"
#include "DockPanel.h"
#include "Button.h"
#include "TextBlock.h"
#include "TextBox.h"
#include "Favorite.h"
#include "Dispatcher.h"

class CFavoriteEditDlg : public CD2DWDialog2
{
protected:
	std::shared_ptr<CDockPanel> m_spFillDock;
	std::shared_ptr<CButton> m_spButtonOkay;
	std::shared_ptr<CButton> m_spButtonCancel;
	std::shared_ptr<CTextBlock> m_spTextBlockName;
	std::shared_ptr<CTextBox> m_spTextBoxName;
	std::shared_ptr<CTextBlock> m_spTextBlockPath;
	std::shared_ptr<CTextBox> m_spTextBoxPath;

	std::shared_ptr<CFavorite> m_favorite;

public:
	CFavoriteEditDlg(CD2DWControl* pParentControl, std::shared_ptr<CFavorite> favorite)
		:CD2DWDialog2(),
		m_favorite(favorite),
		m_spFillDock(std::make_shared<CDockPanel>(this)),
		m_spButtonOkay(std::make_shared<CButton>(this)),
		m_spButtonCancel(std::make_shared<CButton>(this)),
		m_spTextBlockName(std::make_shared<CTextBlock>(this)),
		m_spTextBlockPath(std::make_shared<CTextBlock>(this)),
		m_spTextBoxName(std::make_shared<CTextBox>(this)),
		m_spTextBoxPath(std::make_shared<CTextBox>(this))

	{
		m_spTitleTextBlock->Text.set(L"Favorite Property");

		m_spTextBlockName->Text.set(L"Name");
		m_spTextBoxName->Text.set(*favorite->ShortName);

		m_spTextBlockPath->Text.set(L"Path");
		m_spTextBoxPath->Text.set(*favorite->Path);

		m_spButtonOkay->Content.set(L"OK");
		m_spButtonCancel->Content.set(L"Cancel");

		m_spButtonOkay->Command.subscribe([this]()->void
			{
				m_favorite->ShortName.set(*m_spTextBoxName->Text);
				m_favorite->Path.set(*m_spTextBoxPath->Text);

				CDispatcher::GetInstance()->PostInvoke([this]() { OnClose(CloseEvent(GetWndPtr(), NULL, NULL)); });
			}, Life);

		m_spButtonCancel->Command.subscribe([this]()->void
			{
				CDispatcher::GetInstance()->PostInvoke([this]() { OnClose(CloseEvent(GetWndPtr(), NULL, NULL)); });
			}, Life);

	}
	virtual ~CFavoriteEditDlg() = default;

	void OnCreate(const CreateEvt& e)
	{
		using pr = std::pair<std::shared_ptr<CD2DWControl>, DockEnum>;

		auto spBottomDock = std::make_shared<CDockPanel>(this);
		spBottomDock->Add(
			pr(m_spButtonOkay, DockEnum::Right),
			pr(m_spButtonCancel, DockEnum::Right)
		);

		m_spFillDock->Add(
			pr(m_spTextBlockName, DockEnum::Top),
			pr(m_spTextBoxName, DockEnum::Top),
			pr(m_spTextBlockPath, DockEnum::Top),
			pr(m_spTextBoxPath, DockEnum::Top),
			pr(spBottomDock, DockEnum::Bottom)
		);

		m_spDockPanel->Add(pr(m_spFillDock, DockEnum::Top));

		//Base
		CD2DWDialog2::OnCreate(e);
	}
};
