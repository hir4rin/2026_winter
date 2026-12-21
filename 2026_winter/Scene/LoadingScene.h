#pragma once
#include "Scene.h"
#include "Stage/StageInfo.h"
#include "UI/Menu/LoadingUI.h"

/// <summary>
/// ステージに入る前の読み込み画面
/// System::BeginLoadStage で読み始め、毎フレーム少しずつ進めながら LoadingUI を描く。終わったら A を押して SceneMain へ
/// </summary>
class LoadingScene :
	public Scene
{
public:
	LoadingScene(SceneController& controller, StageType stageType);
	virtual ~LoadingScene();

	void Update() override;
	void FadeInUpdate() override;
	void NormalUpdate() override;
	void FadeOutUpdate() override;
	void WaitInputUpdate();//読み終わってAを待つ

	void Draw() override;
	void FadeInDraw() override;
	void NormalDraw() override;
	void FadeOutDraw() override;

private:
	StageType m_stageType;
	LoadingUI m_ui;
	int m_frame = 0;//画面を出してからのフレーム
	float m_showRate = 0.0f;//見せる進み具合(0〜1。本当の進み具合を少し遅れて追う)
	bool m_isLoaded = false;
	int m_doneFrame = -1;//読み終わってからのフレーム(まだなら-1)
	int m_exitFrame = -1;//Aを押してからのフレーム(まだなら-1)
};
