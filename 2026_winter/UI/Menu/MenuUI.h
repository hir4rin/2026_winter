#pragma once
#include <string>
#include <vector>
#include <utility>

//メニュー画面(左に項目リスト、右に詳細)
//座標は設計解像度(1280x720)で書き、描画時にScaleする
class MenuUI
{
public:
	MenuUI() = default;
	virtual ~MenuUI();

	virtual void Init();
	virtual void Update();
	virtual void Draw();

	void SetTitle(const std::string& title) { m_title = title; }
	void SetListHeader(const std::string& header) { m_listHeader = header; }
	void SetItems(const std::vector<std::string>& items) { m_items = items; }
	//項目の上に小さい字で出す札(空なら出さない)。名前はその下に出す
	void SetItemLabels(const std::vector<std::string>& labels) { m_itemLabels = labels; }
	//一覧を丸ごと入れ替える(isForward: 右から入る。戻るときは左から)
	void ChangeList(const std::vector<std::string>& items, const std::vector<std::string>& labels, int cursor, bool isForward);
	//下のボタン説明に「B 戻る」を出すか
	void SetShowBackGuide(bool isShow) { m_isShowBackGuide = isShow; }
	//カーソルが変わったら選択帯のアニメをやり直す
	void SetCursor(int cursor);
	//image: 画像モードのときに敷く画像(-1 なら画像なし)。名前が変わると前の画像から斬って替わる
	void SetDetail(const std::string& header, const std::string& name, const std::string& text, int image = -1);
	//右のパネルを大きくして画像を敷き、文字を重ねる(ステージセレクト用)
	void SetDetailImageMode(bool isEnable);
	//画像の下に並べる備考(見出し, 中身)
	void SetDetailNotes(const std::vector<std::pair<std::string, std::string>>& notes) { m_detailNotes = notes; }
	//決定の演出(選んだ項目が白く光って右へ抜ける)を始める
	void StartDecide();

protected:
	void DrawBackground();
	//x1〜x2 に線を引いて真ん中にタイトル
	void DrawTitle(float x1, float x2);
	void DrawListPanel();
	void DrawDetailPanel();
	void DrawDetailImagePanel();
	//画像をはみ出さないように切って描く(画像なしなら NO IMAGE)
	void DrawDetailImage(int image, const std::string& name, float x, float y, float w, float h);
	//上の辺の slashTop・下の辺の slashBottom を結ぶ斜めの線より左だけ描く(線が左から右へ進んで新しい画像が出る)
	void DrawDetailImageSlashed(int image, float x, float y, float w, float h, float slashTop, float slashBottom);
	void DrawNoImage(const std::string& name, float x, float y, float w, float h);
	//暗い色のグラデーション(a1 から a2 へ。isVertical なら上から下)
	void DrawShade(float x1, float y1, float x2, float y2, int a1, int a2, bool isVertical);
	void DrawGuide();
	void DrawSelectBar(float x, float y, float w, float h);
	//選んだ項目の文字の横のずれ(選ぶと飛び出し、外れると戻る)
	float ItemTextOffsetX(int index) const;
	//一覧が入れ替わった直後の、項目の出てくる割合(0〜1)
	float ItemInRate(int index) const;
	//選択帯のY(前の項目から滑ってくる)
	float SelectBarY() const;
	//項目の札と名前を描く(枠からはみ出す分は切る)
	virtual void DrawItemText(int index, float x, float y, unsigned int color, unsigned int labelColor);
	//札がある項目があるか(あれば項目を2段にする)
	bool HasItemLabels() const;
	//項目を2段の高さにするか(標準は札があるとき)
	virtual bool IsTallItems() const { return HasItemLabels(); }
	virtual float ItemPitch() const;
	virtual float ItemHeight() const;
	//「詳細」のような見出しと右へ伸びる線
	void DrawHeaderLine(float x1, float y, float x2, const std::string& label);
	//線が左から右へ薄くなる横線
	void DrawFadeLine(float x1, float y1, float x2, float y2);
	//m_alpha を掛けたアルファ値
	int Alpha(int a) const;

	//9スライスの枠
	void DrawFrame(float x1, float y1, float x2, float y2, int r, int g, int b);
	//繰り返し貼る(u,vはずらし量、タイル単位)
	void DrawTiled(int handle, float x1, float y1, float x2, float y2, float tileSize, float u, float v, int r, int g, int b, int a);
	//幅に収まるように改行して描く(Shift-JIS)
	void DrawWrapText(float x, float y, float width, float lineHeight, const std::string& text, unsigned int color, int font);

	int ToScreenX(float x) const;
	int ToScreenY(float y) const;

	std::string m_title;
	std::string m_listHeader;
	std::vector<std::string> m_items;
	std::vector<std::string> m_itemLabels;
	std::string m_detailHeader;
	std::string m_detailName;
	std::string m_detailText;
	std::vector<std::pair<std::string, std::string>> m_detailNotes;
	bool m_isDetailImageMode = false;
	int m_detailImage = -1;
	int m_prevDetailImage = -1;
	std::string m_prevDetailName;
	int m_detailFrame = 999;//詳細が替わってからのフレーム

	int m_cursor = 0;
	int m_frame = 0;
	int m_selectFrame = 0;//カーソルが変わってからのフレーム
	int m_prevCursor = -1;//1つ前のカーソル(まだ動かしていなければ-1)
	int m_decideFrame = -1;//決定してからのフレーム(決定していなければ-1)
	int m_listFrame = 999;//一覧が入れ替わってからのフレーム
	float m_listInDir = 1.0f;//項目が入ってくる側(1:右 -1:左)
	bool m_isShowBackGuide = false;

	//出てくる演出用(パネルごとに変えて描く)
	float m_alpha = 1.0f;
	float m_offsetX = 0.0f;

	int m_frameHandle = -1;
	int m_selectBaseHandle = -1;
	int m_halftoneHandle = -1;
	int m_glowHandle = -1;
	int m_bracketHandle = -1;
	int m_lineFadeHandle = -1;
	int m_gridHandle = -1;
	int m_rainHandle = -1;
	int m_vignetteHandle = -1;
	int m_buttonAHandle = -1;
	int m_buttonBHandle = -1;

	int m_titleFont = -1;
	int m_itemFont = -1;
	int m_smallFont = -1;
	int m_bigFont = -1;//画像モードの名前
};
