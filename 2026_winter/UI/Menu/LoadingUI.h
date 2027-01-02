#pragma once
#include "Stage/StageInfo.h"
#include <string>
#include <vector>

/// <summary>
/// ステージに入る前の読み込み画面の絵(LoadingScene が持つ)
/// 次のステージの墨絵がにじんで広がり、右に縦書きのステージ名、下に心得の帯、右下に円相(読み終わると朱印)
/// 案は tools/LoadingMock の ★ L5＋L4＋L1、画像は tools/LoadingGen
/// </summary>
class LoadingUI
{
public:
	LoadingUI();
	~LoadingUI();

	void Init(StageType type);
	/// <param name="frame">画面を出してからのフレーム</param>
	/// <param name="rate">見せる進み具合(0〜1)</param>
	/// <param name="doneFrame">読み終わってからのフレーム(まだなら-1)</param>
	/// <param name="isWaitInput">Aを待っているか(円相の中にAボタンを出す)</param>
	void Update(int frame, float rate, int doneFrame, bool isWaitInput);
	void Draw() const;

private:
	void DrawPhoto() const;
	void DrawShade(float alpha) const;
	void DrawTitle() const;
	void DrawTipBand() const;
	void DrawEnso() const;
	void DrawPrompt() const;

	//心得の1行(文字とボタンの画像に分けたもの)
	struct Token
	{
		std::string str;
		int handle = -1;//ボタンの画像(文字なら-1)
		float drawScale = 1.0f;
	};
	std::vector<Token> Tokenize(const std::string& text) const;
	float TokenWidth(const Token& token) const;

	static float Clamp01(float v);
	static float EaseOut(float t);
	static float EaseOut3(float t);
	static int ToAlpha(float a);
	static bool IsSjisLead(unsigned char c);

	StageType m_type = StageType::Train;
	int m_frame = 0;
	float m_rate = 0.0f;
	int m_doneFrame = -1;
	int m_tipStart = 0;//最初に出す心得
	int m_promptFrame = -1;//「A で進む」を出してからのフレーム(出していなければ-1)
	int m_promptHandle = -1;//Aボタンの画像

	int m_photoHandle = -1;//次のステージの画面
	int m_ensoHandle = -1;
	int m_bandHandle = -1;
	//ボタンの画像(X.png は周りの余白が大きいので大きめに描く)//値は LoadingUI.cpp
	struct ButtonDef
	{
		const char* name;
		const char* path;
		float drawScale;//枠の高さに対する描く大きさ
	};
	static const ButtonDef kButtonDefs[];
	struct Button
	{
		std::string name;//「{X}」
		int handle = -1;
		float drawScale = 1.0f;
	};
	std::vector<Button> m_buttons;

	int m_titleFont = -1;
	int m_chapterFont = -1;
	int m_labelFont = -1;
	int m_tipFont = -1;
};
