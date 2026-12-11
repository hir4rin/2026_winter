#pragma once
#include <string>
#include <vector>

//Tutorial.csv の1行(1ページ)
struct TutorialPageData
{
	std::string id;
	int page = 0;
	std::vector<std::string> types;//Image / Movie(;で2つまで)
	std::vector<std::string> files;//画像・動画(;で2つまで)
	std::string title;//タイトル文字
	std::string text;//中のテキスト
	std::vector<std::string> captions;//2つ並べるときの動画ごとの見出し(;区切り・省略可)
};

//BattleGuide.csv の1行(ポーズの操作指南の1項目)
struct BattleGuideData
{
	std::string id;//Tutorial.csv の id
	std::string name;//一覧に出す名前
	std::string category;//移動・潜入・戦闘など
	std::string text;//説明
};
