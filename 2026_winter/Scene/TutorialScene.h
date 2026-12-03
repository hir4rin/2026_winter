#pragma once
#include "Scene.h"
#include <memory>
#include <string>
#include <vector>

class TutorialUI;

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
		std::vector<std::string> captions;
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
	//ページを替える(動画は頭から流す。dir: 1で次へ、-1で前へ、0は最初)
	void ChangePage(int next, int dir);
private:
	std::vector<Page> m_pages;
	int m_pageIndex = 0;

	int m_fadeFrame = 0;
	std::unique_ptr<TutorialUI> m_ui;
};
