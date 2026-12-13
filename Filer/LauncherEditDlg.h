#pragma once

#pragma once
#include "D2DWDialog.h"
#include "DockPanel.h"
#include "Button.h"
#include "TextBlock.h"
#include "TextBox.h"
#include "CheckBox.h"
#include "Launcher.h"
#include "Dispatcher.h"

class CLauncherEditDlg : public CD2DWDialog2
{
protected:
	std::shared_ptr<CDockPanel> m_spFillDock;
	std::shared_ptr<CButton> m_spButtonOkay;
	std::shared_ptr<CButton> m_spButtonCancel;
	std::shared_ptr<CTextBlock> m_spTextBlockName;
	std::shared_ptr<CTextBox> m_spTextBoxName;
	std::shared_ptr<CTextBlock> m_spTextBlockPath;
	std::shared_ptr<CTextBox> m_spTextBoxPath;

	std::shared_ptr<CTextBlock> m_spTextBlockRunAs;
	//std::shared_ptr<CCheckBox> m_spCheckBoxRunAs; //TODOHIGH

	std::shared_ptr<CLauncher> m_launcher;

public:
	CLauncherEditDlg(CD2DWControl* pParentControl, std::shared_ptr<CLauncher> launcher)
		:CD2DWDialog2(),
		m_launcher(launcher),
		m_spFillDock(std::make_shared<CDockPanel>(this)),
		m_spButtonOkay(std::make_shared<CButton>(this)),
		m_spButtonCancel(std::make_shared<CButton>(this)),
		m_spTextBlockName(std::make_shared<CTextBlock>(this)),
		m_spTextBlockPath(std::make_shared<CTextBlock>(this)),
		m_spTextBlockRunAs(std::make_shared<CTextBlock>(this)),
		m_spTextBoxName(std::make_shared<CTextBox>(this)),
		m_spTextBoxPath(std::make_shared<CTextBox>(this))//,
		//m_spCheckBoxRunAs(std::make_shared<CCheckBox>(this))

	{
		m_spTitleTextBlock->Text.set(L"Launhcer Property");

		m_spTextBlockName->Text.set(L"Name");
		m_spTextBoxName->Text.set(*launcher->ShortName);

		m_spTextBlockPath->Text.set(L"Path");
		m_spTextBoxPath->Text.set(*launcher->Path);

		m_spTextBlockPath->Text.set(L"RunAs");
		m_spTextBoxPath->Text.set(*launcher->Path);

		m_spButtonOkay->Content.set(L"OK");
		m_spButtonCancel->Content.set(L"Cancel");

		m_spButtonOkay->Command.subscribe([this]()->void
			{
				m_launcher->ShortName.set(*m_spTextBoxName->Text);
				m_launcher->Path.set(*m_spTextBoxPath->Text);
				//m_launcher->RunAs.set(*m_spCheckBoxRunAs->State==CheckBoxState::True);

				CDispatcher::GetInstance()->PostInvoke([this]() { OnClose(CloseEvent(GetWndPtr(), NULL, NULL)); });
			}, Life);

		m_spButtonCancel->Command.subscribe([this]()->void
			{
				CDispatcher::GetInstance()->PostInvoke([this]() { OnClose(CloseEvent(GetWndPtr(), NULL, NULL)); });
			}, Life);

	}
	virtual ~CLauncherEditDlg() = default;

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
			pr(m_spTextBlockRunAs, DockEnum::Top),
			//pr(m_spCheckBoxRunAs, DockEnum::Top),
			pr(spBottomDock, DockEnum::Bottom)
		);

		m_spDockPanel->Add(pr(m_spFillDock, DockEnum::Top));

		//Base
		CD2DWDialog2::OnCreate(e);
	}
};

