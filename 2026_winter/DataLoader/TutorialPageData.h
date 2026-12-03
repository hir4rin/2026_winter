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
