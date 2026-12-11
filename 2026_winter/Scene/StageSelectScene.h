#pragma once
#include "Scene.h"
#include "UI/Menu/MenuUI.h"
#include <array>
#include "Stage/StageInfo.h"

/// <summary>
/// ステージセレクトシーン
/// 上下でステージを選んでAで決定すると、選んだステージでSceneMainを始める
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
	//カーソルの項目のステージ
	StageType GetCursorStage() const;
	int m_fadeFrame = 0;//フェードの経過フレーム
	//長押しで進める(↑↓の押している長さ)
	int m_holdUp = 0, m_holdDown = 0;

	//押した瞬間か、長押しで繰り返すフレームなら true(isFirst: 押した瞬間か)
	static bool IsRepeat(const char* name, int& holdFrame, bool& isFirst);
	//NG4風のメニュー
	MenuUI m_menu;
	//ステージごとの画像(data/UI/StageSelect/stage番号.jpg。無ければ-1)
	std::array<int, static_cast<int>(StageType::Num)> m_stageImages;
	std::array<int, static_cast<int>(StageType::Num)> m_bestScores;
	//右のパネルに今のステージの説明を入れる
	void ApplyCursor();
};
