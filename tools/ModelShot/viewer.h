#pragma once
// 画面を見ながら撮るモード(modelshot.cpp の最後に取り込む)
#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"
#include <d3d11.h>
#include <shellapi.h>
#pragma comment(lib, "shell32")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

class Viewer
{
public:
	//testSnap: 操作の確認用。決まった操作を流し込んで、画面を撮って終わる
	bool Run(const std::string& outDir, const char* testSnap);

	static constexpr int kView = 800;//絵の大きさ(正方形)
	static constexpr int kPanel = 420;//右の操作欄の幅
	static constexpr int kWindowW = kView + kPanel;
	static constexpr int kWindowH = kView;

private:
	static constexpr const char* kWeaponOnly = "weapon";
	struct WeaponItem { const char* type; const char* label; };
	static const std::vector<WeaponItem>& Weapons();
	bool IsWeaponOnly() const { return std::string(Characters()[m_character].type) == kWeaponOnly; }
	void SelectWeapon(const char* type);
	void DrawWeaponPart();

	struct Character { const char* type; const char* label; float bright; };
	struct Preset { const char* type; const char* label; const char* anim; float time, yaw, pitch; bool isBust; };
	static const std::vector<Character>& Characters();
	static const std::vector<Preset>& Presets();

	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
	void InitImGui();
	void SelectCharacter(int index);
	void SelectAnim(int index);
	void ApplyPreset(const Preset& p);
	void Fit();
	void FitBust();
	VECTOR Pivot();
	View MakeView();
	void HandleMouse();
	void DrawModelView();
	void DrawBackground(int size);
	void DrawPanel();
	void DrawCharacterPart();
	void DrawAnimPart();
	void DrawViewPart();
	void DrawSavePart();
	void Save();
	void Copy();
	void InjectTest(int frame);

	static WNDPROC s_prevWndProc;

	Actor m_actor;
	std::string m_outDir;
	int m_character = 0;
	int m_anim = -1;
	float m_time = 0.0f;
	bool m_isPlaying = false;
	bool m_hasWeapon = true;
	int m_background = 0;
	float m_yaw = 25.0f, m_pitch = 3.0f, m_roll = 0.0f, m_fov = 30.0f, m_bright = 1.0f;
	float m_dist = 500.0f;
	VECTOR m_offset = VGet(0, 0, 0);//腰から見た、見る所の位置
	char m_filter[64] = {};
	std::string m_savedPath, m_message;
	int m_viewScreen = -1, m_saveScreen = -1;
	bool m_wantSave = false, m_wantCopy = false;
	bool m_isDragging = false;
	bool m_isScrollList = false;//選んだアニメを一覧で見える所に出す
};

WNDPROC Viewer::s_prevWndProc = nullptr;

const std::vector<Viewer::Character>& Viewer::Characters()
{
	static const std::vector<Character> list = {
		{ "player", "プレイヤー", 1.15f }, { "swordman", "剣兵", 0.9f }, { "gunner", "銃兵", 0.9f },
		{ "bazooka", "バズーカ兵", 0.9f }, { "kingmech", "Kingmech", 1.15f }, { kWeaponOnly, "武器だけ", 1.15f } };
	return list;
}

const std::vector<Viewer::WeaponItem>& Viewer::Weapons()
{
	static const std::vector<WeaponItem> list = {
		{ "katana", "刀" }, { "ultkatana", "必殺技の刀" }, { "sword", "剣兵の剣" },
		{ "ak74", "銃(AK74)" }, { "rpg7", "RPG7" }, { "gatling", "ガトリング" },
		{ "swordarm", "剣兵の腕" }, { "gunarm", "銃兵の腕" }, { "swordhead", "敵の頭" } };
	return list;
}

const std::vector<Viewer::Preset>& Viewer::Presets()
{
	static const std::vector<Preset> list = {
		{ "player", "立ち", "Ninja_Idle_Standing_SwordDrawn", 0, 0, 3, false },
		{ "player", "顔のアップ", "Ninja_Idle_Standing_SwordDrawn", 0, 25, 0, true },
		{ "player", "構え", "Combo_Attack_01_01", 32, 10, 3, false },
		{ "player", "斬り", "Combo_Attack_02_04", 38.7f, 15, 3, false },
		{ "player", "振りかぶり", "Combo_Attack_03_04", 20.7f, 15, -3, false },
		{ "player", "跳び", "Boss_LeapSlash", 8.2f, 15, -5, false },
		{ "player", "着地", "Boss_LeapSlash", 32.9f, 15, 3, false },
		{ "player", "走り", "Run_Attack_01", 0, 20, 3, false },
		{ "player", "宙返り", "Ninja_Acrobatic_Backflip", 18, 70, 0, false },
		{ "swordman", "立ち", "Idle", 0, 25, 3, false },
		{ "swordman", "攻撃", "Combo_Attack_04_01", 7, -30, 3, false },
		{ "swordman", "ガード", "Block_Loop", 0, 15, 3, false },
		{ "gunner", "立ち", "Rifle Idle", 0, 25, 3, false },
		{ "gunner", "走り", "Rifle Run", 5, 30, 3, false },
		{ "bazooka", "立ち", "Rifle Idle", 0, 25, 3, false },
		{ "bazooka", "走り", "Rifle Run", 5, 30, 3, false },
		{ "kingmech", "立ち", "Idle3", 0, 25, 0, false },
		{ "kingmech", "顔のアップ", "Idle3", 0, 20, 0, true },
		{ "kingmech", "攻撃", "Attack1", 77.8f, 20, -5, false },
		{ "kingmech", "咆哮", "Roar", 21.7f, 20, -5, false } };
	return list;
}

LRESULT CALLBACK Viewer::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;
	return CallWindowProc(s_prevWndProc, hWnd, msg, wParam, lParam);
}

void Viewer::InitImGui()
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\meiryo.ttc", 18.0f);
	ImGui::StyleColorsLight();
	ImGuiStyle& style = ImGui::GetStyle();
	style.FrameRounding = 4.0f;
	style.FrameBorderSize = 1.0f;
	style.FramePadding = ImVec2(8, 5);
	const HWND hwnd = GetMainWindowHandle();
	ImGui_ImplWin32_Init(hwnd);
	ImGui_ImplDX11_Init(
		const_cast<ID3D11Device*>(static_cast<const ID3D11Device*>(GetUseDirect3D11Device())),
		const_cast<ID3D11DeviceContext*>(static_cast<const ID3D11DeviceContext*>(GetUseDirect3D11DeviceContext())));
	s_prevWndProc = reinterpret_cast<WNDPROC>(SetWindowLongPtr(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WndProc)));
}

void Viewer::SelectCharacter(int index)
{
	if (m_actor.model >= 0) MV1DeleteModel(m_actor.model);
	if (m_actor.weapon >= 0) MV1DeleteModel(m_actor.weapon);
	m_actor.model = m_actor.weapon = m_actor.hand = m_actor.attach = m_actor.armFrame = m_actor.headFrame = -1;
	m_actor.isCutArm = m_actor.isCutHead = false;
	m_character = index;
	m_anim = -1;
	m_hasWeapon = true;
	m_bright = Characters()[index].bright;
	m_roll = 0.0f;
	if (IsWeaponOnly())
	{
		m_roll = 30.0f;
		SelectWeapon(Weapons()[0].type);
		return;
	}
	LoadActor(m_actor, Characters()[index].type);
	for (const Preset& p : Presets())
	{
		if (m_actor.type != p.type) continue;
		ApplyPreset(p);
		break;
	}
}

void Viewer::SelectWeapon(const char* type)
{
	if (m_actor.model >= 0) MV1DeleteModel(m_actor.model);
	m_actor.model = m_actor.weapon = m_actor.hand = m_actor.attach = m_actor.armFrame = m_actor.headFrame = -1;
	m_actor.isCutArm = m_actor.isCutHead = false;
	LoadActor(m_actor, type);
	m_anim = -1;
	m_isPlaying = false;
	m_yaw = m_pitch = 0.0f;
	Fit();
}

void Viewer::DrawWeaponPart()
{
	ImGui::SeparatorText("2. 武器");
	int count = 0;
	for (const WeaponItem& w : Weapons())
	{
		if (count % 3 != 0) ImGui::SameLine();
		if (ImGui::RadioButton(w.label, m_actor.type == w.type)) SelectWeapon(w.type);
		++count;
	}
	ImGui::TextDisabled("先が右になるように真横から置いてあります");
}

void Viewer::SelectAnim(int index)
{
	m_anim = index;
	m_time = 0.0f;
	SetPose(m_actor, MV1GetAnimName(m_actor.model, index), m_time);
}

void Viewer::ApplyPreset(const Preset& p)
{
	m_isScrollList = true;
	SelectAnim(MV1GetAnimIndex(m_actor.model, p.anim));
	m_isPlaying = false;
	m_time = p.time;
	m_yaw = p.yaw;
	m_pitch = p.pitch;
	SetPose(m_actor, p.anim, m_time);
	if (p.isBust) FitBust();
	else Fit();
}

VECTOR Viewer::Pivot()
{
	//アニメで体が動いても真ん中に写るように、腰を基準にする
	int frame = MV1SearchFrame(m_actor.model, "pelvis");
	if (frame < 0) frame = MV1SearchFrame(m_actor.model, "mixamorig:Hips");
	if (frame < 0) return VGet(0, 0, 0);
	return MV1GetFramePosition(m_actor.model, frame);
}

void Viewer::Fit()
{
	//体と武器の全部の頂点が、今の向きで画面に収まる所までカメラを寄せる
	std::vector<VECTOR> points;
	MV1RefreshReferenceMesh(m_actor.model, -1, TRUE);
	const MV1_REF_POLYGONLIST body = MV1GetReferenceMesh(m_actor.model, -1, TRUE);
	for (int i = 0; i < body.VertexNum; ++i) points.push_back(body.Vertexs[i].Position);
	if (m_actor.weapon >= 0 && m_hasWeapon)
	{
		UpdateWeapon(m_actor);
		MV1RefreshReferenceMesh(m_actor.weapon, -1, TRUE);
		const MV1_REF_POLYGONLIST weapon = MV1GetReferenceMesh(m_actor.weapon, -1, TRUE);
		for (int i = 0; i < weapon.VertexNum; ++i) points.push_back(weapon.Vertexs[i].Position);
	}
	if (points.empty()) return;

	const VECTOR front = ViewDir(MakeView());
	const VECTOR right = ViewRight(MakeView());
	const VECTOR up = ViewUp(MakeView());
	VECTOR lo = VGet(1e9f, 1e9f, 1e9f), hi = VGet(-1e9f, -1e9f, -1e9f);
	for (const VECTOR& p : points)
	{
		const VECTOR q = VGet(VDot(p, right), VDot(p, up), VDot(p, front));
		lo = VGet((std::min)(lo.x, q.x), (std::min)(lo.y, q.y), (std::min)(lo.z, q.z));
		hi = VGet((std::max)(hi.x, q.x), (std::max)(hi.y, q.y), (std::max)(hi.z, q.z));
	}
	const VECTOR c = VScale(VAdd(lo, hi), 0.5f);
	const VECTOR target = VAdd(VAdd(VScale(right, c.x), VScale(up, c.y)), VScale(front, c.z));
	const float slope = tanf(m_fov * kDeg * 0.5f) * 0.92f;//少し余白を残す
	m_dist = 20.0f;
	for (const VECTOR& p : points)
	{
		const VECTOR d = VSub(p, target);
		const float side = (std::max)(fabsf(VDot(d, right)), fabsf(VDot(d, up)));
		m_dist = (std::max)(m_dist, side / slope + VDot(d, front));
	}
	m_offset = VSub(target, Pivot());
}

void Viewer::FitBust()
{
	VECTOR target;
	if (!BustTarget(m_actor, m_fov * kDeg, target, m_dist)) return;
	m_offset = VSub(target, Pivot());
}

View Viewer::MakeView()
{
	View v;
	v.target = VAdd(Pivot(), m_offset);
	v.yaw = m_yaw * kDeg;
	v.pitch = m_pitch * kDeg;
	v.roll = m_roll * kDeg;
	v.fov = m_fov * kDeg;
	v.dist = m_dist;
	return v;
}

void Viewer::HandleMouse()
{
	ImGuiIO& io = ImGui::GetIO();
	const bool isInView = io.MousePos.x >= 0 && io.MousePos.x < kView && io.MousePos.y >= 0 && io.MousePos.y < kView;
	const bool isDown = ImGui::IsMouseDown(0) || ImGui::IsMouseDown(1) || ImGui::IsMouseDown(2);
	if (!isDown) m_isDragging = false;
	else if (isInView && !io.WantCaptureMouse && (ImGui::IsMouseClicked(0) || ImGui::IsMouseClicked(1) || ImGui::IsMouseClicked(2))) m_isDragging = true;

	if (isInView && !io.WantCaptureMouse && io.MouseWheel != 0.0f)
	{
		m_dist = std::clamp(m_dist * powf(0.9f, io.MouseWheel), 20.0f, 8000.0f);
	}
	if (!m_isDragging) return;
	if (ImGui::IsMouseDown(0))
	{
		m_yaw += io.MouseDelta.x * 0.4f;
		if (m_yaw > 180.0f) m_yaw -= 360.0f;
		if (m_yaw < -180.0f) m_yaw += 360.0f;
		m_pitch = std::clamp(m_pitch + io.MouseDelta.y * 0.3f, -85.0f, 85.0f);
	}
	else
	{
		//つかんだ所がマウスについてくるように動かす
		const VECTOR right = ViewRight(MakeView());
		const VECTOR up = ViewUp(MakeView());
		const float unit = 2.0f * m_dist * tanf(m_fov * kDeg * 0.5f) / kView;
		m_offset = VAdd(m_offset, VScale(right, -io.MouseDelta.x * unit));
		m_offset = VAdd(m_offset, VScale(up, io.MouseDelta.y * unit));
	}
}

void Viewer::DrawBackground(int size)
{
	if (m_background == 1) { DrawBox(0, 0, size, size, GetColor(248, 243, 234), TRUE); return; }
	if (m_background == 2) { DrawBox(0, 0, size, size, GetColor(74, 59, 46), TRUE); return; }
	const int cell = size / 40;
	for (int y = 0; y < 40; ++y)
	{
		for (int x = 0; x < 40; ++x)
		{
			int c = 255;
			if ((x + y) % 2 == 1) c = 222;
			DrawBox(x * cell, y * cell, (x + 1) * cell, (y + 1) * cell, GetColor(c, c, c), TRUE);
		}
	}
}

void Viewer::DrawModelView()
{
	const int size = kView * 2;//2倍で描いて縮める
	SetDrawScreen(m_viewScreen);
	ClearDrawScreen();
	DrawBackground(size);
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(TRUE);
	const View v = MakeView();
	SetLights(v, m_bright);
	SetView(v, 0, 0, static_cast<float>(size), static_cast<float>(size));
	DrawActor(m_actor, m_hasWeapon);
	SetDrawScreen(DX_SCREEN_BACK);
	ClearDrawScreen();
	SetDrawMode(DX_DRAWMODE_BILINEAR);
	DrawExtendGraph(0, 0, kView, kView, m_viewScreen, FALSE);
	SetDrawMode(DX_DRAWMODE_NEAREST);
}

void Viewer::DrawCharacterPart()
{
	ImGui::SeparatorText("1. キャラ");
	for (int i = 0; i < static_cast<int>(Characters().size()); ++i)
	{
		if (i % 3 != 0) ImGui::SameLine();
		if (ImGui::RadioButton(Characters()[i].label, m_character == i) && m_character != i) SelectCharacter(i);
	}
}

void Viewer::DrawAnimPart()
{
	ImGui::SeparatorText("2. ポーズ");
	int count = 0;
	for (const Preset& p : Presets())
	{
		if (m_actor.type != p.type) continue;
		if (count % 4 != 0) ImGui::SameLine();
		ImGui::PushID(count);
		if (ImGui::Button(p.label, ImVec2(94, 0))) ApplyPreset(p);
		ImGui::PopID();
		++count;
	}
	ImGui::SetNextItemWidth(-1);
	ImGui::InputTextWithHint("##filter", "ほかのアニメを名前で探す(例: Attack)", m_filter, sizeof(m_filter));
	if (ImGui::BeginListBox("##anims", ImVec2(-1, 66)))
	{
		ImGuiTextFilter filter(m_filter);
		for (int i = 0; i < MV1GetAnimNum(m_actor.model); ++i)
		{
			const char* name = MV1GetAnimName(m_actor.model, i);
			if (!filter.PassFilter(name)) continue;
			ImGui::PushID(i);
			if (ImGui::Selectable(name, i == m_anim) && i != m_anim)
			{
				SelectAnim(i);
				Fit();
				m_isPlaying = true;
			}
			if (i == m_anim && m_isScrollList) ImGui::SetScrollHereY();
			ImGui::PopID();
		}
		m_isScrollList = false;
		ImGui::EndListBox();
	}
	if (m_anim < 0) return;
	const float len = MV1GetAnimTotalTime(m_actor.model, m_anim);
	const char* playLabel = "再生";
	if (m_isPlaying) playLabel = "止める";
	if (ImGui::Button(playLabel, ImVec2(80, 0)) || (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Space, false))) m_isPlaying = !m_isPlaying;
	ImGui::SameLine();
	ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat, true);
	if (ImGui::ArrowButton("##prev", ImGuiDir_Left)) { m_time -= 0.5f; m_isPlaying = false; }
	ImGui::SameLine();
	if (ImGui::ArrowButton("##next", ImGuiDir_Right)) { m_time += 0.5f; m_isPlaying = false; }
	ImGui::PopItemFlag();
	ImGui::SameLine();
	ImGui::SetNextItemWidth(-1);
	if (ImGui::SliderFloat("##time", &m_time, 0.0f, len, "%.1f コマ目")) m_isPlaying = false;
	m_time = std::clamp(m_time, 0.0f, len);
}

void Viewer::DrawViewPart()
{
	ImGui::SeparatorText("3. 向きと大きさ");
	ImGui::TextDisabled("左ドラッグ: 回す  右ドラッグ: 動かす  ホイール: 寄る");
	const char* names[] = { "正面", "斜め", "横", "後ろ" };
	const float yaws[] = { 0.0f, 30.0f, 90.0f, 180.0f };
	for (int i = 0; i < 4; ++i)
	{
		if (i != 0) ImGui::SameLine();
		if (ImGui::Button(names[i], ImVec2(94, 0))) { m_yaw = yaws[i]; m_pitch = 3.0f; if (IsWeaponOnly()) m_pitch = 0.0f; }
	}
	if (IsWeaponOnly())
	{
		if (ImGui::Button("全体を入れる", ImVec2(-1, 0))) Fit();
	}
	else
	{
		if (ImGui::Button("全身を入れる", ImVec2(192, 0))) Fit();
		ImGui::SameLine();
		if (ImGui::Button("顔のアップ", ImVec2(192, 0))) FitBust();
	}
	ImGui::SetNextItemWidth(200);
	ImGui::SliderFloat("傾き", &m_roll, -180.0f, 180.0f, "%.0f 度");
	ImGui::SameLine();
	if (ImGui::Button("水平に戻す")) m_roll = 0.0f;
	ImGui::SetNextItemWidth(260);
	ImGui::SliderFloat("明るさ", &m_bright, 0.4f, 2.0f, "%.2f");
	if (m_actor.type == "player")
	{
		ImGui::SetNextItemWidth(260);
		ImGui::SliderFloat("髪の黒さ", &m_actor.hairBlack, 0.0f, 1.0f, "%.2f");
	}
	if (m_actor.weapon >= 0) ImGui::Checkbox("武器を持つ", &m_hasWeapon);
	if (m_actor.armFrame >= 0)
	{
		if (m_actor.weapon >= 0) ImGui::SameLine();
		ImGui::Checkbox("左腕を切る", &m_actor.isCutArm);
		ImGui::SameLine();
		ImGui::Checkbox("頭を切る", &m_actor.isCutHead);
	}
	ImGui::TextUnformatted("背景(見るだけ):");
	ImGui::SameLine();
	ImGui::RadioButton("透明", &m_background, 0);
	ImGui::SameLine();
	ImGui::RadioButton("明", &m_background, 1);
	ImGui::SameLine();
	ImGui::RadioButton("暗", &m_background, 2);
}

void Viewer::DrawSavePart()
{
	ImGui::SeparatorText("4. 保存");
	ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.59f, 0.31f, 0.12f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.70f, 0.39f, 0.17f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.48f, 0.24f, 0.08f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, 1));
	if (ImGui::Button("画像を保存", ImVec2(192, 42))) m_wantSave = true;
	ImGui::SameLine();
	if (ImGui::Button("保存してコピー", ImVec2(192, 42))) m_wantSave = m_wantCopy = true;
	ImGui::PopStyleColor(4);
	if (ImGui::Button("保存先のフォルダを開く", ImVec2(-1, 0))) ShellExecuteA(nullptr, "open", m_outDir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
	ImGui::TextWrapped("%s", m_message.c_str());
}

void Viewer::DrawPanel()
{
	ImGui::SetNextWindowPos(ImVec2(static_cast<float>(kView), 0));
	ImGui::SetNextWindowSize(ImVec2(static_cast<float>(kPanel), static_cast<float>(kWindowH)));
	ImGui::Begin("panel", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoNav);
	DrawCharacterPart();
	if (IsWeaponOnly()) DrawWeaponPart();
	else DrawAnimPart();
	DrawViewPart();
	DrawSavePart();
	ImGui::End();
}

void Viewer::Save()
{
	m_isPlaying = false;
	SetLights(MakeView(), m_bright);
	std::string base = m_actor.type;
	if (m_anim >= 0) base += std::string("_") + MV1GetAnimName(m_actor.model, m_anim);
	for (char& c : base)
	{
		if (!isalnum(static_cast<unsigned char>(c))) c = '_';
	}
	//前の画像を上書きしないように番号を付ける
	std::string name;
	for (int i = 1; i < 1000; ++i)
	{
		name = base + "_" + std::to_string(i) + ".png";
		if (GetFileAttributesA((m_outDir + "\\" + name).c_str()) == INVALID_FILE_ATTRIBUTES) break;
	}
	m_savedPath = m_outDir + "\\" + name;
	int w = 0, h = 0;
	if (!SaveView(m_actor, MakeView(), m_hasWeapon, m_saveScreen, m_savedPath, w, h))
	{
		m_savedPath.clear();
		m_message = "保存できませんでした(モデルが画面に写っているか確認)";
		return;
	}
	m_message = "保存しました: " + name + " (" + std::to_string(w) + "x" + std::to_string(h) + ")";
}

void Viewer::Copy()
{
	if (m_savedPath.empty()) return;
	//透明のまま貼れるように、PNG の形でクリップボードに入れる
	std::ifstream file(m_savedPath, std::ios::binary);
	const std::string data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	const HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, data.size());
	if (data.empty() || !memory) return;
	memcpy(GlobalLock(memory), data.data(), data.size());
	GlobalUnlock(memory);
	bool ok = false;
	if (OpenClipboard(GetMainWindowHandle()))
	{
		EmptyClipboard();
		ok = SetClipboardData(RegisterClipboardFormatA("PNG"), memory) != nullptr;
		CloseClipboard();
	}
	if (ok) m_message += "\nコピーしました。PowerPoint で Ctrl+V";
	else
	{
		GlobalFree(memory);
		m_message += "\nコピーはできませんでした";
	}
}

void Viewer::InjectTest(int frame)
{
	ImGuiIO& io = ImGui::GetIO();
	io.AddFocusEvent(true);
	if (frame < 10) io.AddMousePosEvent(400, 400);
	if (frame == 10) io.AddMouseButtonEvent(0, true);
	if (frame > 10 && frame <= 20) io.AddMousePosEvent(400.0f - (frame - 10) * 10.0f, 400.0f - (frame - 10) * 2.0f);
	if (frame == 21) io.AddMouseButtonEvent(0, false);
	if (frame == 24) io.AddMouseButtonEvent(1, true);
	if (frame > 24 && frame <= 30) io.AddMousePosEvent(300.0f + (frame - 24) * 10.0f, 380);
	if (frame == 31) io.AddMouseButtonEvent(1, false);
	if (frame == 34) io.AddMouseWheelEvent(0, 2);
	if (frame == 40) m_wantSave = true;
	//Kingmech → 攻撃 → 保存してコピー
	const ImVec2 clicks[] = { ImVec2(922, 82), ImVec2(1059, 142), ImVec2(1104, 568) };
	for (int i = 0; i < 3; ++i)
	{
		const int start = 50 + i * 10;
		if (frame == start) io.AddMousePosEvent(clicks[i].x, clicks[i].y);
		if (frame == start + 3) io.AddMouseButtonEvent(0, true);
		if (frame == start + 5) io.AddMouseButtonEvent(0, false);
	}
}

bool Viewer::Run(const std::string& outDir, const char* testSnap)
{
	m_outDir = outDir;
	CreateDirectoryA(outDir.c_str(), nullptr);
	InitImGui();
	m_viewScreen = MakeScreen(kView * 2, kView * 2, FALSE);
	m_saveScreen = MakeScreen(kRender, kRender, FALSE);
	SelectCharacter(0);
	m_message = "ポーズを選んで「画像を保存」を押してください";
	int frame = 0;
	while (ProcessMessage() == 0)
	{
		ImGui_ImplDX11_NewFrame();
		ImGui_ImplWin32_NewFrame();
		if (testSnap) InjectTest(frame);
		ImGui::NewFrame();
		HandleMouse();
		DrawPanel();
		if (m_isPlaying && m_anim >= 0)
		{
			m_time += 0.5f;
			if (m_time > MV1GetAnimTotalTime(m_actor.model, m_anim)) m_time = 0.0f;
		}
		if (m_actor.attach >= 0) MV1SetAttachAnimTime(m_actor.model, m_actor.attach, m_time);
		if (m_wantSave) Save();
		if (m_wantCopy) Copy();
		m_wantSave = m_wantCopy = false;

		DrawModelView();
		RenderVertex();//DxLib の描画をためずに出してから ImGui を重ねる
		ImGui::Render();
		ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
		RefreshDxLibDirect3DSetting();
		if (testSnap && frame == 90)
		{
			SaveDrawScreenToPNG(0, 0, kWindowW, kWindowH, testSnap);
			break;
		}
		ScreenFlip();
		++frame;
	}
	SetWindowLongPtr(GetMainWindowHandle(), GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(s_prevWndProc));
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
	return true;
}
