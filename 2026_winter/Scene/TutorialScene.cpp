#include "TutorialScene.h"
#include "SceneController.h"
#include "DxLib.h"
#include "Main/Input.h"
#include "Main/Game.h"
#include "Main/System.h"
#include "DataLoader/DataManager.h"
#include "UI/Menu/TutorialUI.h"
#include <cassert>


namespace
{
	constexpr int kFadeFrame = 10;//開く演出の間は入力を受けない

	const std::string kTutorialDir = "data/Tutorial/";

}

TutorialScene::TutorialScene(SceneController& controller, const std::string& id) :Scene(controller)
{

	for (const auto& data : DataManager::GetInstance().GetTutorialPages(id))
	{
		Page page;
		for (int i = 0; i < static_cast<int>(data.files.size()); i++)
		{
			Media media;
			media.handle = LoadGraph((kTutorialDir + data.files[i]).c_str());
			media.isMovie = (data.types[i] == "Movie");
			page.media.push_back(media);
		}
		page.title = data.title;
		page.text = data.text;
		page.captions = data.captions;
		m_pages.push_back(page);
	}
	assert(!m_pages.empty() && "Tutorial.csvにそのidがありません");
	m_ui = std::make_unique<TutorialUI>();
	m_ui->Init();
	ChangePage(0, 0);

	m_updateFunc = static_cast<UpdateFunc_t>(&TutorialScene::FadeInUpdate);
	m_drawFunc = static_cast<DrawFunc_t>(&TutorialScene::FadeInDraw);
}

TutorialScene::~TutorialScene()
{
	for (auto& page : m_pages)
	{
		for (auto& media : page.media)
		{
			DeleteGraph(media.handle);
		}
	}
}

void TutorialScene::Update()
{
	//下のシーンはUpdateされないので、ここで入力を更新する
	Input::GetInstance().Update();
	m_ui->Update();
	(this->*m_updateFunc)();
}

void TutorialScene::FadeInUpdate()
{
	m_fadeFrame++;
	if (m_fadeFrame >= kFadeFrame)
	{
		m_fadeFrame = 0;
		m_updateFunc = static_cast<UpdateFunc_t>(&TutorialScene::NormalUpdate);
		m_drawFunc = static_cast<DrawFunc_t>(&TutorialScene::NormalDraw);
	}
}

void TutorialScene::NormalUpdate()
{
	auto& input = Input::GetInstance();

	if (input.IsTriggered("Left") && m_pageIndex > 0)
	{
		ChangePage(m_pageIndex - 1, -1);
		return;
	}
	if (input.IsTriggered("A") || input.IsTriggered("Right"))
	{
		if (m_pageIndex + 1 < static_cast<int>(m_pages.size()))
		{
			ChangePage(m_pageIndex + 1, 1);
		}
		else if (input.IsTriggered("A"))
		{
			StartFadeOut();//最後のページはAで閉じる(右キーでは閉じない)
		}
	}
	if (input.IsTriggered("B"))
	{
		System::GetInstance().GetSoundManager().PlaySE("Cancel");
		StartFadeOut();
	}
}

void TutorialScene::StartFadeOut()
{
	m_fadeFrame = 0;
	m_ui->StartClose();
	m_updateFunc = static_cast<UpdateFunc_t>(&TutorialScene::FadeOutUpdate);
	m_drawFunc = static_cast<DrawFunc_t>(&TutorialScene::FadeOutDraw);
}

void TutorialScene::ChangePage(int next, int dir)
{
	//前の動画を止める
	for (const auto& media : m_pages[m_pageIndex].media)
	{
		if (media.isMovie)
		{
			PauseMovieToGraph(media.handle);
		}
	}
	m_pageIndex = next;
	System::GetInstance().GetSoundManager().PlaySE("PageTurn");
	//動画は頭からループ
	for (const auto& media : m_pages[m_pageIndex].media)
	{
		if (media.isMovie)
		{
			SeekMovieToGraph(media.handle, 0);
			PlayMovieToGraph(media.handle, DX_PLAYTYPE_LOOP);
		}
	}

	const Page& page = m_pages[m_pageIndex];
	std::vector<int> handles;
	for (const auto& media : page.media)
	{
		handles.push_back(media.handle);
	}
	m_ui->SetPage(m_pageIndex, static_cast<int>(m_pages.size()), dir);
	m_ui->SetContent(page.title, page.text, handles, page.captions);
}

void TutorialScene::FadeOutUpdate()
{
	//閉じる演出が終わるまで待つ
	if (m_ui->IsClosed())
	{
		//このシーンは破棄されるので、呼んだ後は何もしない
		m_controller.PopScene();
	}
}

void TutorialScene::Draw()
{
	(this->*m_drawFunc)();
}

void TutorialScene::FadeInDraw()
{
	m_ui->Draw();
}

void TutorialScene::NormalDraw()
{
	m_ui->Draw();
}

void TutorialScene::FadeOutDraw()
{
	m_ui->Draw();
}
