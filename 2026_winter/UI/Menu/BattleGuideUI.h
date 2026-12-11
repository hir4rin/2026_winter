#pragma once
#include "PauseUI.h"

//操作指南(ポーズと同じ見た目。右上は任務の記録のかわりに選んだガイドの中身)
class BattleGuideUI :
	public PauseUI
{
public:
	//category: 札 pageTitles: 中のページの見出し
	void SetGuide(const std::string& category, const std::vector<std::string>& pageTitles);

protected:
	void DrawDescription() override;
	void DrawRecord() override;

private:
	std::string m_category;
	std::vector<std::string> m_pageTitles;
};
