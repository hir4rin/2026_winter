#pragma once
#include "MenuUI.h"

//ポーズ画面(左に一覧と説明、右上に任務の記録。右はゲーム画面を少し暗くして見せる)
class PauseUI :
	public MenuUI
{
public:
	//右上に出す記録
	struct Record
	{
		std::string stageName;
		int elapsedFrame = 0;//実フレーム
		int killCount = 0;
	};

	~PauseUI() override;

	void Init() override;
	void Update() override;
	void Draw() override;

	void SetRecord(const Record& record) { m_record = record; }
	//項目の右に出す値(空の項目は出さない。選んでいる間は＜＞が付く)
	void SetItemValues(const std::vector<std::string>& values) { m_itemValues = values; }
	//値が変わった演出(dir: 1で右へ、-1で左へ)
	void StartItemValueChange(int dir);

	//閉じる演出を始める(パネルが来た方へ引っ込む。isShadeOut で後ろの幕も消す)
	void StartClose(bool isShadeOut = false);
	bool IsClosing() const { return m_closeFrame >= 0; }
	bool IsCloseEnd() const;
	//開く演出をやり直す(上に積んだ画面から戻ったとき)
	void RestartOpen();
	//後ろの暗い幕を最初から濃く描く(ポーズから開いた画面・戻ったポーズ)
	void SetShadeFull(bool isFull) { m_isShadeFull = isFull; }
	//暗い幕だけ描く(上に積んだ画面が閉じたフレーム用)
	void DrawShadeOnly();

protected:
	void DrawShade();
	//一覧の下(ポーズは説明)・右上(ポーズは任務の記録)・下のボタン説明//トレーニングの設定メニューが上書きする
	virtual void DrawDescription();
	virtual void DrawRecord();
	virtual void DrawPauseGuide();
	//開いてから delay フレーム後に横から出てくる(dir: 1で左から、-1で右から、0でその場)
	void ApplyOpen(int delay, float dir);
	void DrawItemValues();

	Record m_record;
	int m_openFrame = 0;
	int m_closeFrame = -1;//閉じてからのフレーム(閉じていなければ-1)
	bool m_isShadeFull = false;
	bool m_isShadeOut = false;//閉じるときに幕も消す
	int m_buttonBHandle = -1;
	std::vector<std::string> m_itemValues;
	int m_valueChangeDir = 1;
	int m_valueChangeFrame = -1;//値が変わってからのフレーム(変わっていなければ-1)
};
