#include "imguiApp.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"
#include "Main/Game.h"
#include <d3d11.h>
#include <cmath>
#include <algorithm>
#include <iterator>
#include <cstring>

//imgui_impl_win32.hはwindows.hへの依存を避けるため、
//WndProcHandlerの宣言をコメントアウトしている。使う側でこの宣言をコピーする必要がある。
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace
{
	constexpr float kPi = 3.14159265358979323846f;
	constexpr float kDegToRad = DX_PI_F / 180.0f;//度→ラジアン変換用(sinf/cosfはラジアン単位でしか計算できないため)
	constexpr float kRadToDeg = 180.0f / DX_PI_F;//ラジアン→度変換用(画面表示は度のほうが人間に分かりやすいため)

	const ImVec2 kCameraDebugItemSpacing = ImVec2(8.0f, 16.0f);//カメラデバッグウィンドウ内の項目間隔(横,縦)

	constexpr float kPosDragSpeed = 1.0f;//座標(Position/Target)のドラッグ感度
	constexpr float kAngleDragSpeed = 0.5f;//角度(Angle H/V)のドラッグ感度
	constexpr float kAngleHDegMin = -180.0f;//水平角度の最小値(度)
	constexpr float kAngleHDegMax = 180.0f;//水平角度の最大値(度)
	constexpr float kAngleVDegMin = -89.0f;//垂直角度の最小値(度)
	constexpr float kAngleVDegMax = 89.0f;//垂直角度の最大値(度)
	constexpr float kDistanceDragSpeed = 1.0f;//距離のドラッグ感度
	constexpr float kDistanceMin = 10.0f;//注視点までの距離の最小値
	constexpr float kDistanceMax = 5000.0f;//注視点までの距離の最大値
	constexpr float kFovDragSpeed = 0.5f;//視野角のドラッグ感度
	constexpr float kFovDegMin = 10.0f;//視野角の最小値(度)
	constexpr float kFovDegMax = 120.0f;//視野角の最大値(度)
	constexpr float kFovDegDefault = 60.0f;//視野角の標準値(度)

	constexpr float kMinDistanceEpsilon = 0.0001f;//距離がこれ以下だと0割りに近くなり不安定になるため計算を中断する閾値

	using BlendMode = CameraStateBase::BlendSetting::Mode;
	const char* const kBlendModeItems[] = { "None", "Lerp", "Slerp" };//Combo表示用。BlendMode enumの並び順と一致させること
	constexpr int kBlendModeItemCount = sizeof(kBlendModeItems) / sizeof(kBlendModeItems[0]);

	const char* const kOrbitDirectionItems[] = { "Shortest", "Clockwise", "CounterClockwise" };//Combo表示用。OrbitDirection enumの並び順と一致させること
	constexpr int kOrbitDirectionItemCount = sizeof(kOrbitDirectionItems) / sizeof(kOrbitDirectionItems[0]);

	const char* const kEasingModeItems[] = { "EaseIn", "EaseOut", "EaseInOut", "EaseOutBack", "EaseOutExpo" };//Combo表示用。EasingMode enumの並び順と一致させること
	constexpr int kEasingModeItemCount = sizeof(kEasingModeItems) / sizeof(kEasingModeItems[0]);

	constexpr BlendMode kDefaultBlendMode = BlendMode::Lerp;//Save Cameraで新しく保存するキーフレームの、遷移モードの初期値
	constexpr float kDefaultBlendDurationFrames = 60.0f;//Save Cameraで新しく保存するキーフレームの、遷移フレーム数の初期値(60fps想定で約1秒)
	constexpr float kDefaultEasingPower = 1.0f;//イージングの初期値(1.0=等速)

	constexpr float kBlendDurationDragSpeed = 1.0f;//遷移フレーム数のドラッグ感度
	constexpr float kBlendDurationMin = 0.0f;//遷移フレーム数の最小値。0にすると次のキーフレームへ瞬間移動する
	constexpr float kBlendDurationMax = 600.0f;//遷移フレーム数の最大値(60fps想定で10秒)

	constexpr float kEasingPowerDragSpeed = 0.02f;//イージング係数のドラッグ感度
	constexpr float kEasingPowerMin = 0.1f;//イージング係数の最小値
	constexpr float kEasingPowerMax = 10.0f;//イージング係数の最大値

	constexpr float kChaseRateMin = 0.01f;//追いかけ率の最小値
	constexpr float kChaseRateMax = 1.0f;//追いかけ率の最大値(1.0だと追いかけずにイージングの点そのまま)

	constexpr float kFovDurationSameAsPos = -1.0f;//視野角の遷移フレーム数の最小値。負の値は位置のDurationと同じ

	const char* const kJapaneseFontPath = "C:\\Windows\\Fonts\\meiryo.ttc";//日本語を出すためのフォント
	constexpr float kJapaneseFontSize = 15.0f;
	constexpr UINT kShiftJisCodePage = 932;

	//DebugWindow の並びと合わせる
	const char* const kDebugWindowNames[] = { "Frame Time", "Camera Check", "Enemy Debug (Boss)", "Boss Arm Editor", "Stage Lights", "Character Look", "Sword Look" };
	const char* const kDebugWindowIniKeys[] = { "FrameTime", "CameraCheck", "EnemyDebug", "BossArm", "StageLights", "CharacterLook", "SwordLook" };
	const char* const kDebugSelectorIniType = "DebugWindows";//imgui.ini の [DebugWindows][Visible]

	const char* const kOutsideWindowName = "Frame Time";//ゲームのウィンドウの外に出してよいウィンドウ
	constexpr float kInsideMargin = 4.0f;//ほかのウィンドウをゲームのウィンドウの端から離す距離
}

//ImGuiを使えるようにする初期化処理。ここで「ImGuiの入れ物を作る」→「入力と描画の係(バックエンド)を登録する」→
//「DxLibのウィンドウにImGuiの入力処理を割り込ませる」の3段階を行う
void imguiApp::Init(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* context)
{
	if (m_initialized)return;//すでに初期化済みなら何もしない(二重初期化防止)

	IMGUI_CHECKVERSION();//ヘッダファイルとライブラリ本体のバージョンが一致しているかチェックする(imgui定番のおまじない)
	ImGui::CreateContext();//ImGuiが内部で使うデータ(フォント、各ウィンドウの状態など)の入れ物を新しく作る
	ImGuiIO& io = ImGui::GetIO();//入出力まわりの設定を取得する
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;//キーボードだけでもImGuiのUIを操作できるようにする設定
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;//ウィンドウ同士をくっつけられるようにする(docking版の機能)
	//ゲームのウィンドウの外に出す機能。F2 の「Frame Time」だけ最初から外に出す(FrameProfiler::SetupWindowPlacement)
	//ほかのウィンドウはドラッグしない限り中のまま。外のウィンドウを出す Present がたまに止まってカクつくことがあるので、「Frame Time」の「Outside game window」で切れる
	//(ImGui の決まりで、最初の NewFrame より前に入れておく)
	io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

	ImGui::StyleColorsDark();//見た目のテーマをダーク(黒っぽい配色)にする

	//出す窓の選択を imgui.ini に残す
	static_assert(std::size(kDebugWindowNames) == static_cast<int>(DebugWindow::Num));
	static_assert(std::size(kDebugWindowIniKeys) == static_cast<int>(DebugWindow::Num));
	ImGuiSettingsHandler handler;
	handler.TypeName = kDebugSelectorIniType;
	handler.TypeHash = ImHashStr(kDebugSelectorIniType);
	handler.ReadOpenFn = [](ImGuiContext*, ImGuiSettingsHandler*, const char*) -> void* { return &imguiApp::GetInstance(); };
	handler.ReadLineFn = [](ImGuiContext*, ImGuiSettingsHandler*, void*, const char* line)
		{
			char key[64] = {};
			int value = 0;
			if (sscanf_s(line, "%63[^=]=%d", key, static_cast<unsigned>(sizeof(key)), &value) != 2) return;
			auto& app = imguiApp::GetInstance();
			for (int i = 0; i < static_cast<int>(DebugWindow::Num); ++i)
			{
				if (strcmp(key, kDebugWindowIniKeys[i]) == 0) app.m_debugWindowVisible[i] = value != 0;
			}
		};
	handler.WriteAllFn = [](ImGuiContext*, ImGuiSettingsHandler* h, ImGuiTextBuffer* buf)
		{
			auto& app = imguiApp::GetInstance();
			buf->appendf("[%s][Visible]\n", h->TypeName);
			for (int i = 0; i < static_cast<int>(DebugWindow::Num); ++i)
			{
				buf->appendf("%s=%d\n", kDebugWindowIniKeys[i], app.m_debugWindowVisible[i] ? 1 : 0);
			}
			buf->append("\n");
		};
	ImGui::AddSettingsHandler(&handler);

	//外に出したウィンドウはOSのウィンドウになるので、角を丸めず背景を不透明にする(imguiのサンプルと同じ設定)
	ImGuiStyle& style = ImGui::GetStyle();
	style.WindowRounding = 0.0f;
	style.Colors[ImGuiCol_WindowBg].w = 1.0f;

	//日本語を出せるようにメイリオを使う(無ければImGuiの標準フォントのまま)
	if (GetFileAttributesA(kJapaneseFontPath) != INVALID_FILE_ATTRIBUTES)
	{
		io.Fonts->AddFontFromFileTTF(kJapaneseFontPath, kJapaneseFontSize);
	}

	ImGui_ImplWin32_Init(hwnd);//「このウィンドウのマウス/キーボード入力を見るよ」とImGuiに教える(入力係の登録)
	ImGui_ImplDX11_Init(device, context);//「この描画デバイスを使って絵を出すよ」とImGuiに教える(描画係の登録)
	m_context = context;

	//DxLibが内部で作ったウィンドウプロシージャに、ImGuiの入力処理を割り込ませる
	//SetWindowLongPtrで「次からこのウィンドウ宛てのメッセージはWndProcHandlerに先に渡してね」と入れ替えている
	//戻り値(入れ替え前の関数)をm_prevWndProcに保存しておき、WndProcHandlerの中から元の処理も呼べるようにする
	m_prevWndProc = reinterpret_cast<WNDPROC>(
		SetWindowLongPtr(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WndProcHandler)));

	m_initialized = true;
}

//Init()の後片付け。Init()で確保したものを、作った時と逆の順番で解放する
void imguiApp::Uninit()
{
	if (!m_initialized)return;//初期化されていないなら何もしない

	ImGui_ImplDX11_Shutdown();//描画バックエンドの後片付け
	ImGui_ImplWin32_Shutdown();//入力バックエンドの後片付け
	ImGui::DestroyContext();//Init()で作ったImGuiのデータの入れ物を破棄する

	m_initialized = false;
}

//毎フレームの最初に呼ぶ関数。「これから今フレーム分のUIを組み立てます」という合図
//これを呼んだ後でないと、ImGui::Begin()などのUI構築関数は使えない
void imguiApp::NewFrame()
{
	if (!m_initialized)return;

	ImGui_ImplDX11_NewFrame();//描画側の1フレーム分の準備
	ImGui_ImplWin32_NewFrame();//入力側の1フレーム分の準備(マウス座標などの更新)
	//描く画面(1920x1080)とウィンドウの大きさが違うので、その比で拡大して描く(マウスはウィンドウの座標のまま)
	ImGuiIO& io = ImGui::GetIO();
	if (io.DisplaySize.x > 0.0f && io.DisplaySize.y > 0.0f)
	{
		io.DisplayFramebufferScale = ImVec2(Game::GetScreenWidth() / io.DisplaySize.x, Game::GetScreenHeight() / io.DisplaySize.y);
	}
	ImGui::NewFrame();//ImGui本体に「新しいフレームが始まった」と伝える
	if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) KeepWindowsInsideGame();
}

void imguiApp::KeepWindowsInsideGame()
{
	ImGuiContext& g = *ImGui::GetCurrentContext();
	const ImGuiViewport* mainViewport = ImGui::GetMainViewport();
	const ImVec2 areaMin(mainViewport->Pos.x + kInsideMargin, mainViewport->Pos.y + kInsideMargin);
	const ImVec2 areaMax(mainViewport->Pos.x + mainViewport->Size.x - kInsideMargin, mainViewport->Pos.y + mainViewport->Size.y - kInsideMargin);
	if (areaMax.x <= areaMin.x || areaMax.y <= areaMin.y) return;//最小化中など

	//はみ出さない位置と大きさにする。変わったら true
	auto fit = [&](ImVec2& pos, ImVec2& size)
		{
			const ImVec2 newSize((std::min)(size.x, areaMax.x - areaMin.x), (std::min)(size.y, areaMax.y - areaMin.y));
			const ImVec2 newPos((std::clamp)(pos.x, areaMin.x, areaMax.x - newSize.x), (std::clamp)(pos.y, areaMin.y, areaMax.y - newSize.y));
			const bool isChanged = newPos.x != pos.x || newPos.y != pos.y || newSize.x != size.x || newSize.y != size.y;
			pos = newPos;
			size = newSize;
			return isChanged;
		};
	//外に出すウィンドウと、ドラッグ中のウィンドウはそのまま
	ImGuiWindow* outsideWindow = ImGui::FindWindowByName(kOutsideWindowName);
	ImGuiDockNode* outsideNode = (outsideWindow && outsideWindow->DockNode) ? ImGui::DockNodeGetRootNode(outsideWindow->DockNode) : nullptr;
	ImGuiWindow* movingWindow = g.MovingWindow ? g.MovingWindow->RootWindowDockTree : nullptr;

	//ドッキングしたウィンドウのまとまり(一番上のノード)
	for (int i = 0; i < g.DockContext.Nodes.Data.Size; ++i)
	{
		auto* node = static_cast<ImGuiDockNode*>(g.DockContext.Nodes.Data[i].val_p);
		if (!node || !node->IsFloatingNode() || node == outsideNode) continue;
		if (node->HostWindow && node->HostWindow == movingWindow) continue;
		ImVec2 pos = node->Pos;
		ImVec2 size = node->Size;
		if (!fit(pos, size)) continue;
		node->Pos = pos;
		node->Size = size;
		if (node->HostWindow)
		{
			ImGui::SetWindowPos(node->HostWindow, pos);
			ImGui::SetWindowSize(node->HostWindow, size);
		}
	}
	//ドッキングしていないウィンドウ
	for (ImGuiWindow* window : g.Windows)
	{
		if (window->Flags & (ImGuiWindowFlags_ChildWindow | ImGuiWindowFlags_Popup | ImGuiWindowFlags_Tooltip | ImGuiWindowFlags_DockNodeHost)) continue;
		if (window->DockNode || window->DockNodeAsHost || window->IsFallbackWindow) continue;
		if (window == outsideWindow || window == movingWindow) continue;
		ImVec2 pos = window->Pos;
		ImVec2 size = window->SizeFull;
		if (!fit(pos, size)) continue;
		ImGui::SetWindowPos(window, pos);
		ImGui::SetWindowSize(window, size);
	}
}

//組み立てたImGuiのウィンドウを、実際に画面に描画する関数
//NewFrame()〜Render()の間にImGui::Begin~Endで組み立てた内容がここでGPUに送られる
void imguiApp::Render()
{
	if (!m_initialized)return;

	ImGui::Render();//ここまでに組み立てたUIを、描画用のデータ(頂点情報)に変換する
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());//その頂点情報を実際にDirectX11でGPUに描かせる
}

void imguiApp::RenderPlatformWindows()
{
	if (!m_initialized)return;
	//ゲームのウィンドウの外に出したImGuiのウィンドウを描く
	if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
	{
		//外のウィンドウを描くときに描画先が切り替わるので、DxLibの描画先を覚えておいて最後に戻す
		ID3D11DeviceContext* context = m_context;
		ID3D11RenderTargetView* prevRtv = nullptr;
		ID3D11DepthStencilView* prevDsv = nullptr;
		UINT viewportNum = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
		D3D11_VIEWPORT prevViewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
		context->OMGetRenderTargets(1, &prevRtv, &prevDsv);
		context->RSGetViewports(&viewportNum, prevViewports);

		ImGui::UpdatePlatformWindows();//外のウィンドウを作る・動かす・消す
		ImGui::RenderPlatformWindowsDefault();//外のウィンドウを描いて表示する

		context->OMSetRenderTargets(1, &prevRtv, prevDsv);
		context->RSSetViewports(viewportNum, prevViewports);
		//OMGetRenderTargetsで参照カウントが増えているので減らす
		if (prevRtv)prevRtv->Release();
		if (prevDsv)prevDsv->Release();
	}
}

void imguiApp::DrawDebugWindowSelector()
{
	if (!m_initialized || !m_isDebugUIVisible)return;

	ImGui::SetNextWindowPos(ImVec2(10.0f, 40.0f), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Debug Windows", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
	{
		bool isChanged = false;
		if (ImGui::SmallButton("All"))
		{
			for (bool& visible : m_debugWindowVisible) visible = true;
			isChanged = true;
		}
		ImGui::SameLine();
		if (ImGui::SmallButton("None"))
		{
			for (bool& visible : m_debugWindowVisible) visible = false;
			isChanged = true;
		}
		for (int i = 0; i < static_cast<int>(DebugWindow::Num); ++i)
		{
			isChanged |= ImGui::Checkbox(kDebugWindowNames[i], &m_debugWindowVisible[i]);
		}
		ImGui::TextDisabled("F2: hide all");
		if (isChanged) ImGui::MarkIniSettingsDirty();
	}
	ImGui::End();
}

//カメラ調整用のデバッグウィンドウの中身を組み立てる関数
//座標(Position)・注視点(Target)・角度(Angle H/V)・距離(Distance)はお互いに連動していて、
//どれか1つを編集すると、残りが自動で計算し直される(軌道カメラの考え方)
void imguiApp::DrawCameraDebugWindow(const Vector3& currentPos, const Vector3& currentTarget)
{
	if (!m_initialized)return;
	if (!m_isDebugUIVisible)return;//F2で非表示にされている間は、ウィンドウを組み立てない

	//このBeginからEndの間だけ、項目間の縦の間隔を広げる(x=横の間隔, y=縦の間隔)
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, kCameraDebugItemSpacing);

	ImGui::Begin("Camera Debug");//"Camera Debug"という名前のウィンドウを開始する(ここから下がウィンドウの中身)

	//今実際に使われているカメラの座標・注視点を、文字として表示するだけ(この2行は編集できない)
	ImGui::Text("Current Pos    : (%.1f, %.1f, %.1f)", currentPos.x, currentPos.y, currentPos.z);
	ImGui::Text("Current Target : (%.1f, %.1f, %.1f)", currentTarget.x, currentTarget.y, currentTarget.z);
	ImGui::Text("Current FOV    : %.1f deg", GetCameraFov() * kRadToDeg);

	//ボタンが押された瞬間だけtrueを返す。押されたら、実際のカメラの値をこのクラスの編集用変数にコピーする
	if (ImGui::Button("Sync From Current"))
	{
		m_camPos = currentPos;
		m_camTarget = currentTarget;
		m_camFovDeg = GetCameraFov() * kRadToDeg;
		RecalcAngleDistanceFromPos();//座標を書き換えたので、角度・距離の表示もそれに合わせて計算し直す
	}

	ImGui::Separator();//区切り線を1本描くだけ(見た目を整えるための飾り)
	if(ImGui::Checkbox("Override Camera", &m_overrideCamera))//チェックボックス。ON/OFFがそのままm_overrideCameraに入る
	{
		RecalcAngleDistanceFromPos();//座標を書き換えたので、角度・距離の表示もそれに合わせて計算し直す
	}
	//DragFloat3は「マウスでドラッグして値を変更できる、float3個(x,y,z)組の入力欄」を1個作る関数
	//戻り値は「今フレームで値が変わったかどうか」
	bool changed = false;

	// |= は論理和(OR)を計算して代入する演算子
	// ||には短絡評価(ショートサーキット)という性質があって
	// changed = changed || ImGui::DragFloat3("Target", &m_camTarget.x, 1.0f);
	//左側がtrueなら右側の関数が呼ばれなくなるー＞から困る
	//ので、この式にして、trueでもよばれるようにする
	changed |= ImGui::DragFloat3("Position", &m_camPos.x, kPosDragSpeed);
	changed |= ImGui::DragFloat3("Target", &m_camTarget.x, kPosDragSpeed);
	if (changed)
	{
		//座標側を直接いじったので、角度・距離の表示もズレないように計算し直す
		RecalcAngleDistanceFromPos();
	}

	//角度(度)と距離の入力欄。DragFloatの引数は(ラベル名, 対象の値, ドラッグ感度, 最小値, 最大値)
	bool changedByAngle = false;
	// |= は論理和(OR)を計算して代入する演算子
	//詳しくは上↑を見ること
	changedByAngle |= ImGui::DragFloat("Angle H (deg)", &m_angleHDeg, kAngleDragSpeed, kAngleHDegMin, kAngleHDegMax);
	changedByAngle |= ImGui::DragFloat("Angle V (deg)", &m_angleVDeg, kAngleDragSpeed, kAngleVDegMin, kAngleVDegMax);
	changedByAngle |= ImGui::DragFloat("Distance", &m_distance, kDistanceDragSpeed, kDistanceMin, kDistanceMax);
	if (changedByAngle)
	{
		//角度か距離を直接いじったので、座標側もそれに合わせて計算し直す
		RecalcPosFromAngleDistance();
	}

	//視野角(フォトモード・Override Camera中に使われる)
	ImGui::DragFloat("FOV (deg)", &m_camFovDeg, kFovDragSpeed, kFovDegMin, kFovDegMax);
	ImGui::SameLine();
	if (ImGui::Button("Reset FOV"))
	{
		m_camFovDeg = kFovDegDefault;
	}

	ImGui::End();//"Camera Debug"ウィンドウの中身の記述はここまで、という合図
	ImGui::PopStyleVar();//8Pushした分をここで戻す
}

//カメラアニメーター用のデバッグウィンドウの中身を組み立てる関数
//"Save Camera"で現在のカメラをキーフレームとして保存し、"Execute"で保存した順番に沿って
//キーフレーム間を指定した時間でブレンドしながら再生する(Unityのアニメーターに近いイメージ)
void imguiApp::DrawCameraAnimatorWindow(const Vector3& currentPos, const Vector3& currentTarget)
{
	if (!m_initialized)return;

	//再生中の進行はウィンドウの表示/非表示に関わらず続ける
	//(F2でウィンドウを隠しても、実行中のカメラアニメーションはそのまま流れ続けるようにするため)
	UpdateCameraAnimatorPlayback();

	if (!m_isDebugUIVisible)return;//ここから下はウィンドウの見た目の組み立てなので、非表示中は行わない

	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, kCameraDebugItemSpacing);

	ImGui::Begin("Camera Animator");//"Camera Animator"という名前のウィンドウを開始する

	//現在のカメラ座標・注視点を、新しいキーフレームとしてリストの末尾に追加する
	if (ImGui::Button("Save Camera"))
	{
		CameraKeyframe keyframe;
		keyframe.pos = currentPos;
		keyframe.target = currentTarget;
		keyframe.fov = GetOverrideCameraFov();
		keyframe.blendSetting.mode = kDefaultBlendMode;
		keyframe.blendSetting.duration = kDefaultBlendDurationFrames;
		keyframe.blendSetting.easingPower = kDefaultEasingPower;
		m_cameraKeyframes.push_back(keyframe);
	}

	ImGui::SameLine();

	//キーフレームが2個未満だと補間する相手がいないので、再生できないようにする
	const bool canPlay = m_cameraKeyframes.size() >= 2 && !m_isAnimatorPlaying;
	if (!canPlay)ImGui::BeginDisabled();
	if (ImGui::Button("Execute"))
	{
		m_isAnimatorPlaying = true;
		m_animatorSegmentIndex = 0;
		m_animatorSegmentElapsed = 0.0f;
		m_isAnimatorChaseArrived = false;
		//再生開始した瞬間、次のフレームまで補間結果が更新されないと1フレームだけ(0,0,0)へ飛んでしまうので、
		//ここで先頭のキーフレームの値を入れておく
		m_animatorCamPos = m_cameraKeyframes[0].pos;
		m_animatorCamTarget = m_cameraKeyframes[0].target;
		m_animatorCamFov = m_cameraKeyframes[0].fov;
	}
	if (!canPlay)ImGui::EndDisabled();

	if (m_isAnimatorPlaying)
	{
		ImGui::SameLine();
		if (ImGui::Button("Stop"))
		{
			m_isAnimatorPlaying = false;
		}
		ImGui::Text("Playing : Keyframe %d -> %d", m_animatorSegmentIndex, m_animatorSegmentIndex + 1);
	}

	ImGui::Separator();

	//保存済みキーフレームの一覧。ここでは選択/削除だけを行い、詳細な編集(Position/Target/Blend Setting)は
	//Camera Keyframe Editorウィンドウ側に分けている(1つのウィンドウに全部詰め込むと窮屈だったため)
	int deleteIndex = -1;//今フレームで削除するキーフレームのindex(-1なら削除なし)
	for (int i = 0; i < static_cast<int>(m_cameraKeyframes.size()); ++i)
	{
		//ボタンのラベルがキーフレームごとに重複しても、別々の項目として扱われるようにする
		ImGui::PushID(i);

		const CameraKeyframe& keyframe = m_cameraKeyframes[i];
		ImGui::Text("Keyframe %d : Pos(%.1f, %.1f, %.1f) FOV %.1f", i, keyframe.pos.x, keyframe.pos.y, keyframe.pos.z, keyframe.fov * kRadToDeg);

		ImGui::SameLine();
		const bool isSelected = (m_selectedKeyframeIndex == i);
		if (isSelected)ImGui::BeginDisabled();//すでにCamera Keyframe Editorで編集中のものは、押しても意味がないので無効化する
		if (ImGui::Button(isSelected ? "Selected" : "Select"))
		{
			//Camera Keyframe Editorウィンドウ側で、このキーフレームの詳細を編集できるようにする
			m_selectedKeyframeIndex = i;
		}
		if (isSelected)ImGui::EndDisabled();

		ImGui::SameLine();
		if (ImGui::Button("Delete"))
		{
			deleteIndex = i;
		}

		ImGui::PopID();
	}
	if (deleteIndex >= 0)
	{
		m_cameraKeyframes.erase(m_cameraKeyframes.begin() + deleteIndex);
		//削除でキーフレームの並びが変わり、再生中の区間がズレてしまうので、再生中なら止める
		m_isAnimatorPlaying = false;

		//削除でリストがズレるので、選択中のindexも合わせて調整する
		if (m_selectedKeyframeIndex == deleteIndex)
		{
			m_selectedKeyframeIndex = -1;//選択中のものが消えたので選択解除
		}
		else if (m_selectedKeyframeIndex > deleteIndex)
		{
			--m_selectedKeyframeIndex;//前が消えた分、繰り上がる
		}
	}

	ImGui::End();//"Camera Animator"ウィンドウの中身の記述はここまで、という合図
	ImGui::PopStyleVar();//Pushした分をここで戻す
}

//Camera Animatorで選択中のキーフレーム1個の詳細(Position/Target/Blend Setting)を編集するウィンドウ
void imguiApp::DrawCameraKeyframeEditorWindow(const Vector3& playerPos)
{
	if (!m_initialized)return;
	if (!m_isDebugUIVisible)return;//F2で非表示にされている間は、ウィンドウを組み立てない

	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, kCameraDebugItemSpacing);
	ImGui::Begin("Camera Keyframe Editor");

	//インデックスが範囲外(未選択、または選択後に削除された)なら、その旨だけ表示して終わる
	if (m_selectedKeyframeIndex < 0 || m_selectedKeyframeIndex >= static_cast<int>(m_cameraKeyframes.size()))
	{
		ImGui::TextUnformatted(ToUtf8("Camera Animator側でSelectを押して、編集したいキーフレームを選んでください").c_str());
		ImGui::End();
		ImGui::PopStyleVar();
		return;
	}

	CameraKeyframe& keyframe = m_cameraKeyframes[m_selectedKeyframeIndex];

	ImGui::Text("Editing Keyframe %d", m_selectedKeyframeIndex);
	ImGui::Separator();

	ImGui::DragFloat3("Position", &keyframe.pos.x, kPosDragSpeed);
	ImGui::DragFloat3("Target", &keyframe.target.x, kPosDragSpeed);
	float fovDeg = keyframe.fov * kRadToDeg;
	if (ImGui::DragFloat("FOV (deg)", &fovDeg, kFovDragSpeed, kFovDegMin, kFovDegMax))
	{
		keyframe.fov = fovDeg * kDegToRad;
	}

	ImGui::Separator();
	//最後のキーフレームには次が無いので、ブレンド設定は使われない
	if (m_selectedKeyframeIndex + 1 < static_cast<int>(m_cameraKeyframes.size()))
	{
		ImGui::Text("Blend Setting (-> Keyframe %d)", m_selectedKeyframeIndex + 1);
	}
	else
	{
		ImGui::TextUnformatted("Blend Setting (last keyframe: unused)");
	}

	//EaseOutBack/EaseOutExpoはpowerを使わない(Easing.h)
	auto usesEasingPower = [](EasingMode mode)
		{
			return mode != EasingMode::EaseOutBack && mode != EasingMode::EaseOutExpo;
		};

	int modeIndex = static_cast<int>(keyframe.blendSetting.mode);
	if (ImGui::Combo("Blend Mode", &modeIndex, kBlendModeItems, kBlendModeItemCount))
	{
		keyframe.blendSetting.mode = static_cast<BlendMode>(modeIndex);
	}
	ImGui::DragFloat("Duration (frames)", &keyframe.blendSetting.duration, kBlendDurationDragSpeed, kBlendDurationMin, kBlendDurationMax);
	int easingIndex = static_cast<int>(keyframe.blendSetting.easingMode);
	if (ImGui::Combo("Easing Mode", &easingIndex, kEasingModeItems, kEasingModeItemCount))
	{
		keyframe.blendSetting.easingMode = static_cast<EasingMode>(easingIndex);
	}
	const bool usesPower = usesEasingPower(keyframe.blendSetting.easingMode);
	if (!usesPower)ImGui::BeginDisabled();
	ImGui::DragFloat("Easing Power", &keyframe.blendSetting.easingPower, kEasingPowerDragSpeed, kEasingPowerMin, kEasingPowerMax);
	if (!usesPower)ImGui::EndDisabled();
	//Chase:イージングの点を追いかけて、最後はたどり着かずに追い続ける
	ImGui::Checkbox("Chase", &keyframe.blendSetting.isChase);
	if (keyframe.blendSetting.isChase)
	{
		ImGui::SliderFloat("Chase Rate", &keyframe.blendSetting.chaseRate, kChaseRateMin, kChaseRateMax);
	}
	//Pivot(回転の中心)はSlerpのときだけ意味を持つので、Slerpを選んだときだけ表示する
	if (keyframe.blendSetting.mode == BlendMode::Slerp)
	{
		ImGui::DragFloat3("Slerp Pivot", &keyframe.blendSetting.pivot.x, kPosDragSpeed);
		//ゲームのカメラのSlerpはプレイヤー中心なので、同じ位置を入れられるようにする
		if (ImGui::Button("Pivot = Player"))
		{
			keyframe.blendSetting.pivot = playerPos;
		}
		int orbitDirIndex = static_cast<int>(keyframe.blendSetting.orbitDirection);
		if (ImGui::Combo("Orbit Direction", &orbitDirIndex, kOrbitDirectionItems, kOrbitDirectionItemCount))
		{
			keyframe.blendSetting.orbitDirection = static_cast<OrbitDirection>(orbitDirIndex);
		}
	}
	//視野角は位置とは別のイージング(CameraStateBase::UpdateBlendと同じ)
	int fovEasingIndex = static_cast<int>(keyframe.blendSetting.fovEasingMode);
	if (ImGui::Combo("FOV Easing Mode", &fovEasingIndex, kEasingModeItems, kEasingModeItemCount))
	{
		keyframe.blendSetting.fovEasingMode = static_cast<EasingMode>(fovEasingIndex);
	}
	const bool usesFovPower = usesEasingPower(keyframe.blendSetting.fovEasingMode);
	if (!usesFovPower)ImGui::BeginDisabled();
	ImGui::DragFloat("FOV Easing Power", &keyframe.blendSetting.fovEasingPower, kEasingPowerDragSpeed, kEasingPowerMin, kEasingPowerMax);
	if (!usesFovPower)ImGui::EndDisabled();
	ImGui::DragFloat("FOV Duration (-1 = Duration)", &keyframe.blendSetting.fovDuration, kBlendDurationDragSpeed, kFovDurationSameAsPos, kBlendDurationMax);

	ImGui::End();
	ImGui::PopStyleVar();
}

//カメラアニメーターの再生を1フレーム分進める関数
//再生中でなければ何もしない。再生中は、今の区間の経過フレーム数を進め→区間のduration(フレーム数)を使い切っていたら
//次の区間へ進め(使い切った分は次の区間に持ち越す)→最後の区間まで進んだらそこで再生を終える
//区間内の実際の補間は、CameraStateBase::UpdateBlend()と同じ考え方(Mode/duration/easingPower/pivot)で行う
void imguiApp::UpdateCameraAnimatorPlayback()
{
	if (!m_isAnimatorPlaying)return;

	//再生中にキーフレームがDeleteされて2個未満になった場合の保険
	if (m_cameraKeyframes.size() < 2)
	{
		m_isAnimatorPlaying = false;
		return;
	}

	m_animatorSegmentElapsed += 1.0f;//1フレーム分進める(CameraStateBase::UpdateBlendのm_blendElapsedと同じ数え方)

	//区間の長さ//視野角のほうが長いときは視野角に合わせる(CameraStateBase::IsBlendingと同じ)
	auto segmentLength = [](const CameraStateBase::BlendSetting& setting)
		{
			return (std::max)(setting.duration, setting.GetFovDuration());
		};

	//今の区間のdurationを使い切っていたら(duration<=0のときは即座に)、経過分を持ち越しながら次の区間へ進む
	while (m_isAnimatorPlaying)
	{
		const CameraStateBase::BlendSetting& segment = m_cameraKeyframes[m_animatorSegmentIndex].blendSetting;
		float duration = segmentLength(segment);

		if (m_animatorSegmentElapsed < duration)break;//まだ今の区間の途中
		if (segment.isChase && !m_isAnimatorChaseArrived)break;//isChaseは追いつくまで今の区間のまま(CameraStateBase::IsBlendingと同じ)

		//isChaseは追いつくまでの待ち時間を次の区間に持ち越さない
		m_animatorSegmentElapsed = segment.isChase ? 0.0f : m_animatorSegmentElapsed - duration;
		m_isAnimatorChaseArrived = false;
		++m_animatorSegmentIndex;

		//最後のキーフレームまで着いたら、そこで再生終了(区間・経過時間は最後の区間の終端に固定する)
		if (m_animatorSegmentIndex >= static_cast<int>(m_cameraKeyframes.size()) - 1)
		{
			m_animatorSegmentIndex = static_cast<int>(m_cameraKeyframes.size()) - 2;
			m_animatorSegmentElapsed = segmentLength(m_cameraKeyframes[m_animatorSegmentIndex].blendSetting);
			m_isAnimatorPlaying = false;
		}
	}

	//今の区間の開始・終了キーフレームの間を、開始側キーフレームのBlendSettingに従って補間する
	const CameraKeyframe& from = m_cameraKeyframes[m_animatorSegmentIndex];
	const CameraKeyframe& to = m_cameraKeyframes[m_animatorSegmentIndex + 1];
	const CameraStateBase::BlendSetting& blend = from.blendSetting;

	//経過時間の割合(0~1)。duration<=0なら即座に到達済みとして扱う(CameraStateBase::UpdateBlendと同じ)
	float t = (blend.duration > 0.0f) ? std::clamp(m_animatorSegmentElapsed / blend.duration, 0.0f, 1.0f) : 1.0f;
	//イージング。CameraStateBase::UpdateBlendと同じ関数を使う
	float tEased = Easing::Apply(blend.easingMode, t, blend.easingPower);

	//このフレームのイージング上の点(isChaseならこれを追いかける。CameraStateBase::UpdateBlendと同じ)
	Vector3 easedPos = to.pos;
	Vector3 easedTarget = to.target;

	switch (blend.mode)
	{
	case BlendMode::None:
		easedPos = to.pos;
		easedTarget = to.target;
		break;

	case BlendMode::Slerp:
	{
		const Vector3& pivot = blend.pivot;

		Vector3 dirFrom = (from.pos - pivot).Normalize();
		Vector3 dirTo = (to.pos - pivot).Normalize();
		float distFrom = (from.pos - pivot).Magnitude();
		float distTo = (to.pos - pivot).Magnitude();

		//距離をLerp、方向を水平回転で補間してから合成して座標を求める
		float dist = std::lerp(distFrom, distTo, tEased);
		easedPos = Vector3::EaseOrbitLerp(dirFrom, dirTo, t, blend.easingMode, blend.easingPower, blend.orbitDirection) * dist + pivot;

		//注視点はLerp
		easedTarget = Vector3::EaseLerp(from.target, to.target, t, blend.easingMode, blend.easingPower);
		break;
	}

	case BlendMode::Lerp:
	default:
		easedPos = Vector3::EaseLerp(from.pos, to.pos, t, blend.easingMode, blend.easingPower);
		easedTarget = Vector3::EaseLerp(from.target, to.target, t, blend.easingMode, blend.easingPower);
		break;
	}

	//視野角は位置とは別のイージング(カット切り替えのときはすぐに目標値にする。CameraStateBase::UpdateBlendと同じ)
	if (blend.mode == BlendMode::None)
	{
		m_animatorCamFov = to.fov;
	}
	else
	{
		float fovDuration = blend.GetFovDuration();
		float tFov = (fovDuration > 0.0f) ? std::clamp(m_animatorSegmentElapsed / fovDuration, 0.0f, 1.0f) : 1.0f;
		tFov = Easing::Apply(blend.fovEasingMode, tFov, blend.fovEasingPower);
		m_animatorCamFov = std::lerp(from.fov, to.fov, tFov);
	}

	if (blend.isChase)
	{
		CameraStateBase::ChaseStep(m_animatorCamPos, m_animatorCamTarget, easedPos, easedTarget, blend);

		//イージングが終わった後、目標にほぼ重なったらそこで終了(CameraStateBase::UpdateBlendと同じ)
		if (m_animatorSegmentElapsed >= blend.duration &&
			(to.pos - m_animatorCamPos).Magnitude() < CameraStateBase::kChaseArriveDistance &&
			(to.target - m_animatorCamTarget).Magnitude() < CameraStateBase::kChaseArriveDistance)
		{
			m_animatorCamPos = to.pos;
			m_animatorCamTarget = to.target;
			m_isAnimatorChaseArrived = true;
		}
	}
	else
	{
		m_animatorCamPos = easedPos;
		m_animatorCamTarget = easedTarget;
	}
}

//角度・距離から座標を求める関数(注視点を中心にした球面上の1点を、三角関数を使って計算している)
//イメージ:注視点を原点として、水平角度・垂直角度の向きに、距離ぶんだけ離れた点を求めている
void imguiApp::RecalcPosFromAngleDistance()
{
	//度をラジアンに変換する(C++の三角関数sinf/cosfはラジアン単位でしか計算できないため)
	float radH = m_angleHDeg * kDegToRad;
	float radV = m_angleVDeg * kDegToRad;

	//「注視点から見てこの角度・距離の場所」までのずれ(オフセット)ベクトルを求める
	//Angle Hはカメラ→注視点の向きで、ゲームのm_angleHと同じ
	float x = -m_distance * sinf(radH) * cosf(radV);
	float y = m_distance * sinf(radV);
	float z = -m_distance * cosf(radH) * cosf(radV);

	//注視点にオフセットを足したものが、カメラの座標になる
	m_camPos = m_camTarget + Vector3(x, y, z);
}

//座標・注視点から、角度・距離を逆算する関数(RecalcPosFromAngleDistanceの逆の計算)
void imguiApp::RecalcAngleDistanceFromPos()
{
	Vector3 diff = m_camPos - m_camTarget;//注視点から見た、カメラの相対的な位置(ベクトル)
	m_distance = diff.Magnitude();//そのベクトルの長さ = 注視点までの距離
	if (m_distance <= kMinDistanceEpsilon)return;//距離がほぼ0だと下の計算で0割りに近くなり不安定になるので中断する

	//asinf/atan2fで、ベクトルの向きから角度(ラジアン)を求め、kRadToDegを掛けて度に変換している
	m_angleVDeg = asinf(std::clamp(diff.y / m_distance, -1.0f, 1.0f)) * kRadToDeg;
	m_angleHDeg = atan2f(-diff.x, -diff.z) * kRadToDeg;
}

//Shift-JIS→(ワイド文字)→UTF-8の順に変換する
std::string imguiApp::ToUtf8(const std::string& sjis)
{
	if (sjis.empty())return {};

	const int wideLen = MultiByteToWideChar(kShiftJisCodePage, 0, sjis.c_str(), -1, nullptr, 0);
	std::wstring wide(wideLen, L'\0');
	MultiByteToWideChar(kShiftJisCodePage, 0, sjis.c_str(), -1, wide.data(), wideLen);

	const int utf8Len = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
	std::string utf8(utf8Len, '\0');
	WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, utf8.data(), utf8Len, nullptr, nullptr);
	utf8.pop_back();//終端の\0の分
	return utf8;
}

//DxLibのウィンドウにマウス/キーボードのメッセージが届くたびにWindowsから呼ばれる関数
//(Init()内のSetWindowLongPtrによって、この関数が呼ばれるように設定されている)
LRESULT CALLBACK imguiApp::WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	//まずImGuiにメッセージを見せる。ImGuiが「これは自分が処理した」と判断したら(trueが返ったら)ここで終わり
	if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
	{
		return true;
	}

	//ImGuiが使わなかったメッセージは、DxLib本来のウィンドウプロシージャに渡す(ゲーム側の入力を壊さないため)
	auto& instance = imguiApp::GetInstance();
	if (instance.m_prevWndProc)
	{
		return CallWindowProc(instance.m_prevWndProc, hWnd, msg, wParam, lParam);
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}
