#pragma once
#include "MenuUI.h"
#include <map>
#include <string>
#include <vector>

//チュートリアル画面(後ろのゲームを赤黒に透かし、真ん中の枠に動画と説明)
class TutorialUI :
	public MenuUI
{
public:
	~TutorialUI() override;

	void Init() override;
	void Update() override;
	void Draw() override;

	//ページを替える(dir: 1で次へ、-1で前へ。0なら動かさない)
	void SetPage(int index, int num, int dir);
	//media: 画像・動画のハンドル(2つまで) captions: 動画ごとの見出し(無くてもよい)
	void SetContent(const std::string& title, const std::string& text, const std::vector<int>& media, const std::vector<std::string>& captions);
	//閉じる演出を始める
	void StartClose();
	//閉じる演出が終わったか
	bool IsClosed() const;

private:
	void DrawBack();
	void DrawPanel();
	void DrawHeader(float x1, float y1, float x2);
	void DrawMedia();
	void DrawPageArrows();
	void DrawPageDiamonds();
	void DrawTutorialGuide();
	//開いてから delay フレーム後に出てくる(閉じる演出も入る)
	void ApplyOpen(int delay, float dir);
	//ページを替えたときの入り(ApplyOpen の後に重ねる)
	void ApplyPageIn();
	//X・Y・RB などをボタンの画像にして、真ん中ぞろえで折り返して描く
	void DrawRichTextCenter(float cx, float y, float width, float lineHeight, const std::string& text, unsigned int color, int font);
	//ボタンの画像を透明な余白を切って読む
	int LoadCroppedGraph(const char* path);

	//説明文の中で画像にするボタン(長い名前から先に調べる)//値は TutorialUI.cpp
	struct ButtonDef
	{
		const char* name;
		const char* path;
	};
	static const ButtonDef kButtonDefs[];

	//文字か、ボタンの画像
	struct Token
	{
		std::string str;
		int buttonHandle = -1;
	};
	std::vector<Token> Tokenize(const std::string& text) const;
	float TokenWidth(const Token& token, int font) const;

	std::string m_pageTitle;
	std::string m_pageText;
	std::vector<int> m_media;
	std::vector<std::string> m_captions;

	int m_pageIndex = 0;
	int m_pageNum = 1;
	int m_pageDir = 0;
	int m_pageFrame = 99;
	int m_openFrame = 0;
	int m_closeFrame = -1;

	int m_backScreen = -1;//後ろの画面を写す
	std::map<std::string, int> m_buttons;//"X" → 余白を切った画像
	std::vector<int> m_buttonSources;//切る元の画像(消すとき用)
};
