#include "FavoriteCell.h"

std::wstring CFavoriteCell::GetShortName()
{
	if (auto pBindRow = dynamic_cast<CBindRow<item_type>*>(this->m_pRow)) {
		return *pBindRow->GetItem<item_type>()->ShortName;
	} else {
		return L"";
	}
}

std::shared_ptr<CShellFile> CFavoriteCell::GetShellFile() const
{
	if (auto pBindRow = dynamic_cast<CBindRow<item_type>*>(this->m_pRow)) {
		return pBindRow->GetItem<item_type>()->GetShellFile(
			[wp = std::weak_ptr(std::dynamic_pointer_cast<const CFavoriteCell>(this->shared_from_this()))]() {
				if (auto sp = wp.lock()) {
					if (auto nonconst_sp = std::const_pointer_cast<CFavoriteCell>(sp)) {
						nonconst_sp->GetGridPtr()->DelayUpdate();
					}
				}
			});
	} else {
		return nullptr;
	}
}

 void CFavoriteCell::PaintContent(CDirect2DWrite* pDirect, CRectF rcPaint)
{
	//Paint Icon
	base::PaintContent(pDirect, rcPaint);

	//Paint Text
	pDirect->DrawTextInRect(GetFormat(), GetShortName(), this->Content2InnerBorder(rcPaint));
}
