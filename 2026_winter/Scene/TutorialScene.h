#pragma once
#include "Scene.h"
#include <string>
#include <vector>

/// <summary>
/// チュートリアルシーン(下のシーンに重ねて出す。A/左右でページ送り、Bで閉じる)
/// </summary>
class TutorialScene :
	public Scene
{
private:
	//画像か動画1つ
	struct Media
	{
		int handle = -1;
		bool isMovie = false;
	};
	struct Page
	{
		std::vector<Media> media;//2つまで
		std::string title;
		std::string text;
	};
public:
	//id: Tutorial.csv の id
	TutorialScene(SceneController& controller, const std::string& id);
	virtual ~TutorialScene();

	void Update() override;
	void FadeInUpdate() override;
	void NormalUpdate() override;
	void FadeOutUpdate() override;

	void Draw() override;
	void FadeInDraw() override;
	void NormalDraw() override;
	void FadeOutDraw() override;
private:
	void StartFadeOut();
	//ページを替える(動画は頭から流す)
	void ChangePage(int next);
	//0:透明 1:表示
	void DrawContent(float alpha);
	//画像・動画を描く(2つなら横に並べる)
	void DrawMedia(const Page& page);
private:
	std::vector<Page> m_pages;
	int m_pageIndex = 0;

	int m_fadeFrame = 0;
};
