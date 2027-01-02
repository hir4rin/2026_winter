#pragma once
#include "Scene.h"
#include "UI/Menu/MenuUI.h"
#include <array>
#include "Stage/StageInfo.h"

/// <summary>
/// ステージセレクトシーン
/// 上下でステージを選んでAで決定すると、選んだステージでSceneMainを始める
/// 「ボスチャレンジ」でAを押すと、左の一覧がボスの一覧に入れ替わる(Bで戻る)
/// </summary>
class StageSelectScene :
	public Scene
{
public:
	StageSelectScene(SceneController& controller);
	virtual ~StageSelectScene();

	void Update() override;
	void FadeInUpdate() override;
	void NormalUpdate() override;
	void FadeOutUpdate() override;

	void Draw() override;
	void FadeInDraw() override;
	void NormalDraw() override;
	void FadeOutDraw() override;

private:
	//フェード用の黒い板を描画する
	void DrawFade();
	//「Now Loading」を出してからステージに入る
	void LoadingUpdate();
	void LoadingDraw();

	//選択中の項目(kSelectStagesの番号)
	//シーンを作り直しても前回選んだステージにカーソルを合わせておく
	static int s_cursor;
	//ボスの一覧を開いているか・そのカーソル(戦った後はボスの一覧に戻る)
	static bool s_isBossList;
	static int s_bossCursor;
	//カーソルの項目のステージ(「ボスチャレンジ」ならkBossGroup)
	StageType GetCursorStage() const;
	//今の一覧のカーソルと項目の数
	int& GetCursor();
	int GetItemNum() const;
	//今の一覧の項目名と札を作る
	void MakeList(std::vector<std::string>& items, std::vector<std::string>& labels) const;
	//ステージの一覧とボスの一覧を切り替える
	void ChangeBossList(bool isBossList);
	//見出しとボタン説明を今の一覧に合わせる
	void ApplyListHeader();
	int m_fadeFrame = 0;//フェードの経過フレーム
	//長押しで進める(↑↓の押している長さ)
	int m_holdUp = 0, m_holdDown = 0;

	//押した瞬間か、長押しで繰り返すフレームなら true(isFirst: 押した瞬間か)
	static bool IsRepeat(const char* name, int& holdFrame, bool& isFirst);
	//NG4風のメニュー
	MenuUI m_menu;
	//ステージごとの画像(data/UI/StageSelect/stage番号.jpg。無ければ-1)
	std::array<int, static_cast<int>(StageType::Num)> m_stageImages;
	int m_bossGroupImage = -1;//「ボスチャレンジ」の画像
	std::array<int, static_cast<int>(StageType::Num)> m_bestScores;
	std::array<int, static_cast<int>(StageType::Num)> m_bestTimes;//強敵挑戦の撃破タイム(フレーム)
	//右のパネルに今のステージの説明を入れる
	void ApplyCursor();
	void ApplyBossGroup();
};
