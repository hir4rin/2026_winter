// ポートフォリオ用に、モデルを背景が透明な PNG で撮る(使い方は README.md)
// 引数なしで開くと、画面を見ながら撮れる(viewer.h)
// modelshot.exe shots 一覧.csv 出力フォルダ [名前]   一覧の分を全部(名前を付けるとその1枚だけ)撮る
// modelshot.exe strip キャラ アニメ名 出力.png 向き   アニメを10コマに分けて並べる(時間を選ぶ用)
// modelshot.exe list キャラ 出力.txt                  アニメの名前と長さ
// 2026_winter(data と Render がある所)で実行する
#include "DxLib.h"
#include "Render/ModelShaderManager.h"
#include "Render/CharacterLook.h"
#include "Render/SwordLook.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
	constexpr int kRender = 4096;//描く大きさ
	constexpr int kHalf = kRender / 2;//仕上がり(半分に縮めて縁をなめらかにする)
	constexpr float kDeg = DX_PI_F / 180.0f;
	constexpr float kFill = 0.94f;//画像いっぱいに入れる割合
	constexpr int kStrip = 10;//strip のコマ数
	const char* const kLookCsv = "data/Player/Look/PlayerLook.csv";
}

struct Actor
{
	std::string type;
	int model = -1;
	int weapon = -1;
	int hand = -1;
	int attach = -1;
	float hairBlack = 0.6f;//髪の黒さ(0 でゲームと同じ色、1 で真っ黒)
	int armFrame = -1, headFrame = -1;//部位破壊で消す骨(EnemyStatus.csv と同じ番号)
	bool isCutArm = false, isCutHead = false;
	CharacterLook look;
	SwordLook swordLook;
};

struct View
{
	VECTOR target = VGet(0, 0, 0);
	float yaw = 0.0f, pitch = 0.0f, roll = 0.0f;//ラジアン
	float dist = 1000.0f, fov = 25.0f * kDeg;
	float cx = 0.5f, cy = 0.5f;//画面の中心(0〜1)
};

//武器だけを撮るもの。mv1 と、並べたときの向き(先が右・刃や引き金が下になるように)。turn は長い軸まわり、tilt は画面の中の回転(度)
struct WeaponModel { const char* type; const char* path; bool flipX; bool flipY; float turn; float tilt; };
static const WeaponModel kWeaponModels[] = {
	{ "katana", "data/Player_Weapon/katana_blend.mv1", false, false, 90.0f, 0.0f },
	{ "ultkatana", "data/Player_Weapon/red_katana_ult.mv1", false, false, 0.0f, 0.0f },
	{ "sword", "data/Enemy/Part/Swordman/Sword.mv1", true, false, 0.0f, 15.0f },
	{ "ak74", "data/Enemy/EnemyGun/AK74.mv1", false, false, 0.0f, 0.0f },
	{ "rpg7", "data/Enemy/EnemyBazooka/RPG7.mv1", false, false, 0.0f, 0.0f },
	{ "gatling", "data/Enemy/ToiletMech/KingmechGatling.mv1", true, false, 0.0f, 0.0f },
	{ "swordarm", "data/Enemy/Part/Swordman/LeftArm.mv1", false, false, 0.0f, -90.0f },
	{ "gunarm", "data/Enemy/Part/Gunner/LeftArm.mv1", false, false, 0.0f, 0.0f },
	{ "swordhead", "data/Enemy/Part/Swordman/Head.mv1", false, false, 0.0f, 0.0f },
};
constexpr float kCutScale = 0.001f;//部位破壊した骨の大きさ(ゲームと同じ)

//一番長い向きを横(X)、次を縦(Y)、一番薄い向きを奥(Z)にそろえて、真横から見えるようにする
static void AlignWeapon(int model, const WeaponModel& w)
{
	const MV1_REF_POLYGONLIST poly = MV1GetReferenceMesh(model, -1, TRUE);
	float lo[3] = { 1e9f, 1e9f, 1e9f }, hi[3] = { -1e9f, -1e9f, -1e9f };
	for (int i = 0; i < poly.VertexNum; ++i)
	{
		const float p[3] = { poly.Vertexs[i].Position.x, poly.Vertexs[i].Position.y, poly.Vertexs[i].Position.z };
		for (int k = 0; k < 3; ++k)
		{
			lo[k] = (std::min)(lo[k], p[k]);
			hi[k] = (std::max)(hi[k], p[k]);
		}
	}
	int order[3] = { 0, 1, 2 };
	std::sort(order, order + 3, [&](int a, int b) { return hi[a] - lo[a] > hi[b] - lo[b]; });
	float sx = 1.0f, sy = 1.0f;
	if (w.flipX) sx = -1.0f;
	if (w.flipY) sy = -1.0f;
	//軸の入れ替えで鏡に映した形にならないように、奥の向きで合わせる
	const bool isEven = (order[1] - order[0] + 3) % 3 == 1;
	float sz = sx * sy;
	if (!isEven) sz = -sz;
	const float scale = 100.0f / (hi[order[0]] - lo[order[0]]);//大きさもそろえる
	MATRIX m = {};
	m.m[order[0]][0] = sx * scale;
	m.m[order[1]][1] = sy * scale;
	m.m[order[2]][2] = sz * scale;
	m.m[3][3] = 1.0f;
	m = MMult(m, MGetRotX(w.turn * kDeg));
	m = MMult(m, MGetRotZ(w.tilt * kDeg));
	MV1SetMatrix(model, m);
}

//長い刀の刀身のメッシュ(PlayerWeapon::SetupUltBlade と同じで、刀の先の半分より遠くまで届くもの)
static std::vector<bool> FindUltBladeMesh(int model)
{
	const MV1_REF_POLYGONLIST poly = MV1GetReferenceMesh(model, -1, TRUE);
	VECTOR tip = VGet(0, 0, 0);
	for (int i = 0; i < poly.VertexNum; ++i)
	{
		if (VSize(poly.Vertexs[i].Position) > VSize(tip)) tip = poly.Vertexs[i].Position;
	}
	const VECTOR dir = VNorm(tip);
	std::vector<bool> isBlade(MV1GetMeshNum(model), false);
	for (int frame = 0; frame < MV1GetFrameNum(model); ++frame)
	{
		const MATRIX frameMat = MV1GetFrameLocalWorldMatrix(model, frame);
		for (int i = 0; i < MV1GetFrameMeshNum(model, frame); ++i)
		{
			const int mesh = MV1GetFrameMesh(model, frame, i);
			const VECTOR p[2] = { MV1GetMeshMinPosition(model, mesh), MV1GetMeshMaxPosition(model, mesh) };
			for (int c = 0; c < 8; ++c)
			{
				const VECTOR local = VGet(p[c & 1].x, p[(c >> 1) & 1].y, p[(c >> 2) & 1].z);
				if (VDot(VTransform(local, frameMat), dir) > VSize(tip) * 0.5f) isBlade[mesh] = true;
			}
		}
	}
	return isBlade;
}

static bool LoadActor(Actor& a, const std::string& typeName)
{
	//「swordman:arm」「swordman:arm+head」で部位破壊した姿
	std::string type = typeName;
	const size_t colon = typeName.find(':');
	if (colon != std::string::npos)
	{
		type = typeName.substr(0, colon);
		a.isCutArm = typeName.find("arm", colon) != std::string::npos;
		a.isCutHead = typeName.find("head", colon) != std::string::npos;
	}
	for (const WeaponModel& w : kWeaponModels)
	{
		if (type != w.type) continue;
		a.type = type;
		a.model = MV1LoadModel(w.path);
		if (a.model < 0) return false;
		if (type == "katana") a.swordLook.Load(a.model);
		if (type == "ultkatana") a.swordLook.LoadUlt(a.model, FindUltBladeMesh(a.model));
		AlignWeapon(a.model, w);
		return true;
	}
	a.type = type;
	std::string model, weapon;
	if (type == "player") { model = "data/Player03.mv1"; weapon = "data/Player_Weapon/katana_blend.mv1"; }
	else if (type == "swordman") { model = "data/Enemy/Enemy.mv1"; }
	else if (type == "gunner") { model = "data/Enemy/EnemyGun.mv1"; weapon = "data/Enemy/EnemyGun/AK74.mv1"; }
	else if (type == "bazooka") { model = "data/Enemy/EnemyGun.mv1"; weapon = "data/Enemy/EnemyBazooka/RPG7.mv1"; }
	else if (type == "kingmech") { model = "data/Enemy/ToiletMech/ToiletMech.mv1"; }
	else { model = type; }//mv1 のパスをそのまま書いてもよい
	a.model = MV1LoadModel(model.c_str());
	if (a.model < 0) return false;
	if (!weapon.empty()) a.weapon = MV1LoadModel(weapon.c_str());
	a.hand = MV1SearchFrame(a.model, type == "player" ? "hand_r" : "mixamorig:RightHand");
	if (type == "swordman") { a.armFrame = 21; a.headFrame = 46; }
	if (type == "gunner" || type == "bazooka") { a.armFrame = 16; a.headFrame = 40; }
	if (type == "player")
	{
		a.look.Load(a.model, kLookCsv);
		a.swordLook.Load(a.weapon);
	}
	return true;
}

//部位破壊した姿: ゲームと同じく骨を縮めて消す
static void ApplyCut(Actor& a)
{
	const int frames[2] = { a.armFrame, a.headFrame };
	const bool isCut[2] = { a.isCutArm, a.isCutHead };
	for (int i = 0; i < 2; ++i)
	{
		if (frames[i] < 0) continue;
		if (!isCut[i])
		{
			MV1ResetFrameUserLocalMatrix(a.model, frames[i]);
			continue;
		}
		const MATRIX m = MMult(MGetScale(VGet(kCutScale, kCutScale, kCutScale)), MV1GetFrameBaseLocalMatrix(a.model, frames[i]));
		MV1SetFrameUserLocalMatrix(a.model, frames[i], m);
	}
}

static bool SetPose(Actor& a, const std::string& anim, float time)
{
	if (a.attach >= 0) MV1DetachAnim(a.model, a.attach);
	a.attach = -1;
	if (anim.empty() || anim == "-") return true;
	const int index = MV1GetAnimIndex(a.model, anim.c_str());
	if (index < 0) return false;
	a.attach = MV1AttachAnim(a.model, index, -1, FALSE);
	MV1SetAttachAnimTime(a.model, a.attach, (std::min)(time, MV1GetAnimTotalTime(a.model, index)));
	return true;
}

//手に持たせる(値はゲームの PlayerWeapon / EnemyGunnerWeapon と同じ)
static void UpdateWeapon(Actor& a)
{
	if (a.weapon < 0 || a.hand < 0) return;
	const bool isPlayer = a.type == "player";
	MATRIX m = MGetIdent();
	if (isPlayer)
	{
		m = MMult(MGetScale(VGet(0.6f, 0.6f, 0.6f)), MGetRotX(90.0f * kDeg));
		m = MMult(m, MGetRotY(180.0f * kDeg));
		m = MMult(m, MGetRotZ(-90.0f * kDeg));
	}
	else
	{
		m = MMult(MGetRotX(-146.4f * kDeg), MGetRotY(-65.7f * kDeg));
		m = MMult(m, MGetRotZ(42.1f * kDeg));
		m = MMult(m, MGetTranslate(VGet(7.15f, 8.54f, -2.64f)));
	}
	MV1SetMatrix(a.weapon, MMult(m, MV1GetFrameLocalWorldMatrix(a.model, a.hand)));
}

static VECTOR ViewDir(const View& v)
{
	//向き 0 = 正面(モデルの正面は -Z)。＋で右手の側へ回り込む
	return VGet(-sinf(v.yaw) * cosf(v.pitch), sinf(v.pitch), -cosf(v.yaw) * cosf(v.pitch));
}

//傾き 0 のときの右と上から、傾けた後の右と上を作る
static VECTOR ViewUp(const View& v)
{
	const VECTOR front = VScale(ViewDir(v), -1.0f);
	const VECTOR right = VNorm(VCross(VGet(0, 1, 0), front));
	const VECTOR up = VCross(front, right);
	return VAdd(VScale(up, cosf(v.roll)), VScale(right, sinf(v.roll)));
}

static VECTOR ViewRight(const View& v)
{
	return VCross(ViewUp(v), VScale(ViewDir(v), -1.0f));
}

//光はカメラから見て左上の手前。どの向きから撮っても顔が暗くならない
static void SetLights(const View& v, float bright)
{
	const VECTOR toCamera = ViewDir(v);
	const VECTOR from = VNorm(VAdd(VAdd(toCamera, VScale(ViewRight(v), -0.6f)), VScale(ViewUp(v), 0.8f)));
	auto& s = CharacterLook::Settings();
	s.keyDir = from;
	s.keyColor = GetColorF(0.92f * bright, 0.91f * bright, 0.9f * bright, 1.0f);
	s.skyColor = GetColorF(0.6f * bright, 0.61f * bright, 0.64f * bright, 1.0f);
	s.groundColor = GetColorF(0.4f * bright, 0.39f * bright, 0.38f * bright, 1.0f);
	s.rimColor = GetColorF(0.3f * bright, 0.33f * bright, 0.4f * bright, 1.0f);
	//刀身が黒くつぶれないように、暗い所の映り込みを足す
	SwordLook::Settings().envGround = GetColorF(0.3f, 0.32f, 0.36f, 1.0f);
	SetLightDirection(VScale(from, -1.0f));
	SetLightDifColor(GetColorF(0.85f * bright, 0.84f * bright, 0.82f * bright, 1.0f));
	SetLightSpcColor(GetColorF(0.4f, 0.4f, 0.4f, 1.0f));
	SetLightAmbColor(GetColorF(0.6f * bright, 0.6f * bright, 0.62f * bright, 1.0f));
	SetGlobalAmbientLight(GetColorF(0.3f * bright, 0.3f * bright, 0.32f * bright, 1.0f));
}

//髪だけ光を弱くして黒く描く(体を先に、髪を後に分けて描く)
static void DrawPlayerBody(Actor& a)
{
	std::vector<int> hair, body;
	for (int i = 0; i < MV1GetMeshNum(a.model); ++i)
	{
		if (!MV1GetMeshVisible(a.model, i)) continue;
		const std::string name = MV1GetMaterialName(a.model, MV1GetMeshMaterial(a.model, i));
		if (name.rfind("MAT_HAIR", 0) == 0) hair.push_back(i);
		else body.push_back(i);
	}
	for (int i : hair) MV1SetMeshVisible(a.model, i, FALSE);
	a.look.Draw(a.model);
	for (int i : hair) MV1SetMeshVisible(a.model, i, TRUE);

	for (int i : body) MV1SetMeshVisible(a.model, i, FALSE);
	auto& s = CharacterLook::Settings();
	const auto saved = s;
	const float light = 1.0f - a.hairBlack;
	for (COLOR_F* c : { &s.keyColor, &s.skyColor, &s.groundColor, &s.rimColor })
	{
		c->r *= light;
		c->g *= light;
		c->b *= light;
	}
	//毛先は半透明で後ろが透けるので、重ねて描いて濃くする
	const int count = 1 + static_cast<int>(a.hairBlack * 4.0f + 0.5f);
	for (int i = 0; i < count; ++i) a.look.Draw(a.model);
	s = saved;
	for (int i : body) MV1SetMeshVisible(a.model, i, TRUE);
}

//RPG7.mv1 は法線が全部裏返っているので、光を逆から当てる
static void DrawRpg7(int model)
{
	const VECTOR dir = GetLightDirection();
	SetLightDirection(VScale(dir, -1.0f));
	ModelShaderManager::GetInstance().DrawModel(model);
	SetLightDirection(dir);
}

static void DrawActor(Actor& a, bool hasWeapon)
{
	ApplyCut(a);
	if (a.type == "player") DrawPlayerBody(a);
	else if (a.type == "katana" || a.type == "ultkatana") a.swordLook.Draw(a.model);
	else if (a.type == "rpg7") DrawRpg7(a.model);
	else ModelShaderManager::GetInstance().DrawModel(a.model);
	if (a.weapon < 0 || !hasWeapon) return;
	UpdateWeapon(a);
	if (a.type == "player") a.swordLook.Draw(a.weapon);
	else if (a.type == "bazooka") DrawRpg7(a.weapon);
	else ModelShaderManager::GetInstance().DrawModel(a.weapon);
}

static void SetView(const View& v, float x, float y, float w, float h)
{
	SetCameraScreenCenter(x + w * v.cx, y + h * v.cy);
	SetupCamera_Perspective(v.fov);
	SetCameraNearFar(v.dist * 0.05f, v.dist * 4.0f);
	SetCameraPositionAndTargetAndUpVec(VAdd(v.target, VScale(ViewDir(v), v.dist)), v.target, ViewUp(v));
}

struct Image
{
	int w = 0, h = 0;
	std::vector<float> px;//r g b a(色は透明度を掛けたもの。0〜1)
};

static Image Render(Actor& a, const View& v, bool hasWeapon, int screen)
{
	int soft[2];
	for (int k = 0; k < 2; ++k)
	{
		SetDrawScreen(screen);
		ClearDrawScreen();
		DrawBox(0, 0, kRender, kRender, GetColor(k * 255, k * 255, k * 255), TRUE);
		SetUseZBuffer3D(TRUE);
		SetWriteZBuffer3D(TRUE);
		SetView(v, 0, 0, kRender, kRender);
		DrawActor(a, hasWeapon);
		soft[k] = MakeXRGB8ColorSoftImage(kRender, kRender);
		GetDrawScreenSoftImage(0, 0, kRender, kRender, soft[k]);
	}
	const auto* black = static_cast<const unsigned char*>(GetImageAddressSoftImage(soft[0]));
	const auto* white = static_cast<const unsigned char*>(GetImageAddressSoftImage(soft[1]));
	const int pitch = GetPitchSoftImage(soft[0]);
	Image out;
	out.w = out.h = kHalf;
	out.px.assign(static_cast<size_t>(kHalf) * kHalf * 4, 0.0f);
	for (int y = 0; y < kRender; ++y)
	{
		for (int x = 0; x < kRender; ++x)
		{
			const unsigned char* b = black + y * pitch + x * 4;//並びは B G R X
			const unsigned char* w = white + y * pitch + x * 4;
			const int diff = (w[0] - b[0]) + (w[1] - b[1]) + (w[2] - b[2]);
			const float alpha = 1.0f - std::clamp(diff / 765.0f, 0.0f, 1.0f);
			if (alpha <= 0.0f) continue;
			float* d = &out.px[(static_cast<size_t>(y / 2) * kHalf + x / 2) * 4];
			for (int c = 0; c < 3; ++c) d[c] += b[2 - c] / 255.0f * 0.25f;
			d[3] += alpha * 0.25f;
		}
	}
	DeleteSoftImage(soft[0]);
	DeleteSoftImage(soft[1]);
	return out;
}

static bool Bounds(const Image& img, int& x0, int& y0, int& x1, int& y1)
{
	x0 = img.w; y0 = img.h; x1 = -1; y1 = -1;
	for (int y = 0; y < img.h; ++y)
	{
		for (int x = 0; x < img.w; ++x)
		{
			if (img.px[(static_cast<size_t>(y) * img.w + x) * 4 + 3] < 0.03f) continue;
			x0 = (std::min)(x0, x); x1 = (std::max)(x1, x);
			y0 = (std::min)(y0, y); y1 = (std::max)(y1, y);
		}
	}
	return x1 >= x0;
}

static bool SavePng(const Image& img, int x0, int y0, int x1, int y1, const std::string& path)
{
	const int w = x1 - x0 + 1, h = y1 - y0 + 1;
	const int soft = MakeARGB8ColorSoftImage(w, h);
	for (int y = 0; y < h; ++y)
	{
		for (int x = 0; x < w; ++x)
		{
			const float* p = &img.px[(static_cast<size_t>(y + y0) * img.w + x + x0) * 4];
			int c[4] = {};
			if (p[3] > 0.0f)
			{
				for (int i = 0; i < 3; ++i) c[i] = std::clamp(static_cast<int>(p[i] / p[3] * 255.0f + 0.5f), 0, 255);
				c[3] = std::clamp(static_cast<int>(p[3] * 255.0f + 0.5f), 0, 255);
			}
			DrawPixelSoftImage(soft, x, y, c[0], c[1], c[2], c[3]);
		}
	}
	const bool ok = SaveSoftImageToPng(path.c_str(), soft, 6) == 0;
	DeleteSoftImage(soft);
	return ok;
}

//モデル全体が入る箱から、見る所と距離を決める
static View FitModel(Actor& a, float yawDeg, float pitchDeg, float fovDeg)
{
	ApplyCut(a);
	MV1RefreshReferenceMesh(a.model, -1, TRUE);//アニメで動いた後の位置にする
	VECTOR lo = VGet(1e9f, 1e9f, 1e9f), hi = VGet(-1e9f, -1e9f, -1e9f);
	const MV1_REF_POLYGONLIST poly = MV1GetReferenceMesh(a.model, -1, TRUE);
	for (int i = 0; i < poly.VertexNum; ++i)
	{
		const VECTOR p = poly.Vertexs[i].Position;
		lo = VGet((std::min)(lo.x, p.x), (std::min)(lo.y, p.y), (std::min)(lo.z, p.z));
		hi = VGet((std::max)(hi.x, p.x), (std::max)(hi.y, p.y), (std::max)(hi.z, p.z));
	}
	View v;
	v.target = VScale(VAdd(lo, hi), 0.5f);
	v.yaw = yawDeg * kDeg;
	v.pitch = pitchDeg * kDeg;
	v.fov = fovDeg * kDeg;
	const float radius = VSize(VSub(hi, lo)) * 0.5f * 1.6f;//武器がはみ出さないように広め
	v.dist = radius / sinf(v.fov * 0.5f);
	return v;
}

struct Shot
{
	std::string name, type, anim, zoom;
	float time = 0, yaw = 0, pitch = 0, fov = 25, bright = 1;
};

static std::vector<Shot> ReadShots(const std::string& path)
{
	std::vector<Shot> shots;
	std::ifstream file(path);
	std::string line;
	while (std::getline(file, line))
	{
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.rfind("\xEF\xBB\xBF", 0) == 0) line = line.substr(3);
		if (line.empty() || line[0] == '#') continue;
		std::vector<std::string> t;
		std::istringstream ss(line);
		std::string token;
		while (std::getline(ss, token, ',')) t.push_back(token);
		if (t.size() < 9) continue;
		Shot s;
		s.name = t[0]; s.type = t[1]; s.anim = t[2];
		s.time = strtof(t[3].c_str(), nullptr);
		s.yaw = strtof(t[4].c_str(), nullptr);
		s.pitch = strtof(t[5].c_str(), nullptr);
		s.zoom = t[6];
		s.fov = strtof(t[7].c_str(), nullptr);
		s.bright = strtof(t[8].c_str(), nullptr);
		shots.push_back(s);
	}
	return shots;
}

//頭から胸までが入る位置。頭の骨が無ければ false
static bool BustTarget(Actor& a, float fov, VECTOR& target, float& dist)
{
	int head = MV1SearchFrame(a.model, "head");
	if (head < 0) head = MV1SearchFrame(a.model, "mixamorig:Head");
	if (head < 0) return false;
	float height = 52.0f;
	if (a.type == "kingmech") height = 125.0f;
	target = VAdd(MV1GetFramePosition(a.model, head), VGet(0, -height * 0.12f, 0));
	dist = height * 0.5f / tanf(fov * 0.5f);
	return true;
}

//今の見え方で保存する。全部写っているときは、画像いっぱいに寄って撮り直す(見え方は変わらない)
static bool SaveView(Actor& a, View v, bool hasWeapon, int screen, const std::string& path, int& w, int& h)
{
	int x0, y0, x1, y1;
	Image img = Render(a, v, hasWeapon, screen);
	if (!Bounds(img, x0, y0, x1, y1)) return false;
	if (x0 > 0 && y0 > 0 && x1 < kHalf - 1 && y1 < kHalf - 1)
	{
		const float zoom = kFill * kHalf / (std::max)((std::max)(x1 - x0, y1 - y0), 1);
		v.cx = 0.5f + (0.5f - (x0 + x1) * 0.5f / kHalf) * zoom;
		v.cy = 0.5f + (0.5f - (y0 + y1) * 0.5f / kHalf) * zoom;
		v.fov = 2.0f * atanf(tanf(v.fov * 0.5f) / zoom);
		img = Render(a, v, hasWeapon, screen);
		if (!Bounds(img, x0, y0, x1, y1)) return false;
	}
	w = x1 - x0 + 1;
	h = y1 - y0 + 1;
	return SavePng(img, x0, y0, x1, y1, path);
}

static bool TakeShot(const Shot& s, const std::string& outDir, int screen, FILE* log)
{
	Actor a;
	if (!LoadActor(a, s.type)) { fprintf(log, "%s: model not found (%s)\n", s.name.c_str(), s.type.c_str()); return false; }
	if (!SetPose(a, s.anim, s.time)) { fprintf(log, "%s: anim not found (%s)\n", s.name.c_str(), s.anim.c_str()); return false; }
	View v = FitModel(a, s.yaw, s.pitch, s.fov);
	if (s.zoom == "bust" && !BustTarget(a, v.fov, v.target, v.dist)) { fprintf(log, "%s: no head\n", s.name.c_str()); return false; }
	SetLights(v, s.bright);
	int w = 0, h = 0;
	const bool ok = SaveView(a, v, true, screen, outDir + "/" + s.name + ".png", w, h);
	fprintf(log, "%s: %s %dx%d\n", s.name.c_str(), ok ? "ok" : "FAILED", w, h);
	MV1DeleteModel(a.model);
	if (a.weapon >= 0) MV1DeleteModel(a.weapon);
	return ok;
}

static bool Strip(const std::string& type, const std::string& anim, const std::string& path, float yaw)
{
	const int W = 360, H = 400, C = 5, R = (kStrip + C - 1) / C;
	Actor a;
	if (!LoadActor(a, type) || !SetPose(a, anim, 0.0f)) return false;
	const float len = MV1GetAnimTotalTime(a.model, MV1GetAnimIndex(a.model, anim.c_str()));
	const int screen = MakeScreen(W * C, H * R, FALSE);
	SetDrawScreen(screen);
	ClearDrawScreen();
	DrawBox(0, 0, W * C, H * R, GetColor(150, 150, 155), TRUE);
	for (int i = 0; i < kStrip; ++i)
	{
		const float t = len * i / (kStrip - 1);
		SetPose(a, anim, t);
		const View v = FitModel(a, yaw, 5.0f, 25.0f);
		SetLights(v, 1.0f);
		const int x = W * (i % C), y = H * (i / C);
		SetDrawArea(x, y, x + W, y + H);
		SetUseZBuffer3D(TRUE);
		SetWriteZBuffer3D(TRUE);
		View cell = v;
		cell.fov = 2.0f * atanf(tanf(v.fov * 0.5f) * R * 0.85f);//1マスの縦に入るように
		SetView(cell, static_cast<float>(x), static_cast<float>(y), static_cast<float>(W), static_cast<float>(H));
		DrawActor(a, true);
		DrawFormatString(x + 8, y + 8, GetColor(0, 0, 0), "%.1f", t);
	}
	SetDrawArea(0, 0, W * C, H * R);
	return SaveDrawScreenToPNG(0, 0, W * C, H * R, path.c_str()) == 0;
}

#include "viewer.h"

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	//引数なし(ダブルクリック): 画面を見ながら撮る。test 画像.png は操作の確認用
	if (__argc < 2 || std::string(__argv[1]) == "test")
	{
		char path[MAX_PATH] = {};
		GetModuleFileNameA(nullptr, path, MAX_PATH);
		const std::string exe = path;
		const std::string dir = exe.substr(0, exe.find_last_of('\\'));
		SetCurrentDirectoryA((dir + "\\..\\..\\2026_winter").c_str());
		const bool isTest = __argc > 2;
		SetDoubleStartValidFlag(TRUE);//ツールを開いたままでも動くように
		ChangeWindowMode(TRUE);
		SetGraphMode(Viewer::kWindowW, Viewer::kWindowH, 32);
		SetWindowVisibleFlag(!isTest);
		SetAlwaysRunFlag(TRUE);
		SetOutApplicationLogValidFlag(FALSE);
		SetUseDirect3DVersion(DX_DIRECT3D_11);
		if (DxLib_Init() == -1) return 1;
		SetWindowTextW(GetMainWindowHandle(), L"モデル撮影");
		ModelShaderManager::GetInstance().Init();
		{
			Viewer viewer;
			const char* snap = nullptr;
			if (isTest) snap = __argv[2];
			viewer.Run(dir + "\\out", snap);
		}
		DxLib_End();
		return 0;
	}
	if (__argc < 4) return 1;
	const std::string mode = __argv[1];
	SetDoubleStartValidFlag(TRUE);//ツールを開いたままでも動くように
	ChangeWindowMode(TRUE);
	SetGraphMode(640, 480, 32);
	SetWindowVisibleFlag(FALSE);
	SetAlwaysRunFlag(TRUE);
	SetOutApplicationLogValidFlag(FALSE);
	SetUseDirect3DVersion(DX_DIRECT3D_11);
	if (DxLib_Init() == -1) return 1;
	ModelShaderManager::GetInstance().Init();

	bool ok = true;
	if (mode == "list")
	{
		Actor a;
		FILE* fp = fopen(__argv[3], "w");
		ok = fp && LoadActor(a, __argv[2]);
		if (ok) for (int i = 0; i < MV1GetAnimNum(a.model); ++i) fprintf(fp, "%s %.1f\n", MV1GetAnimName(a.model, i), MV1GetAnimTotalTime(a.model, i));
		if (fp) fclose(fp);
	}
	else if (mode == "material")
	{
		//マテリアルの色と、カメラ側を向いた法線の割合(描くと黒いモデルを調べる用)
		const int m = MV1LoadModel(__argv[2]);
		FILE* fp = fopen(__argv[3], "w");
		for (int i = 0; i < MV1GetMaterialNum(m); ++i)
		{
			const COLOR_F d = MV1GetMaterialDifColor(m, i), a = MV1GetMaterialAmbColor(m, i), e = MV1GetMaterialEmiColor(m, i);
			fprintf(fp, "%s dif %.2f %.2f %.2f amb %.2f %.2f %.2f emi %.2f %.2f %.2f tex %d\n", MV1GetMaterialName(m, i), d.r, d.g, d.b, a.r, a.g, a.b, e.r, e.g, e.b, MV1GetMaterialDifMapTexture(m, i));
		}
		for (int i = 0; i < MV1GetTextureNum(m); ++i) fprintf(fp, "tex %d %s handle %d\n", i, MV1GetTextureColorFilePath(m, i), MV1GetTextureGraphHandle(m, i));
		const MV1_REF_POLYGONLIST poly = MV1GetReferenceMesh(m, -1, TRUE);
		int same = 0;
		for (int i = 0; i < poly.PolygonNum; ++i)
		{
			const auto& v0 = poly.Vertexs[poly.Polygons[i].VIndex[0]];
			const auto& v1 = poly.Vertexs[poly.Polygons[i].VIndex[1]];
			const auto& v2 = poly.Vertexs[poly.Polygons[i].VIndex[2]];
			if (VDot(VCross(VSub(v1.Position, v0.Position), VSub(v2.Position, v0.Position)), v0.Normal) > 0.0f) ++same;
		}
		fprintf(fp, "polygon %d, normal same side as face %d\n", poly.PolygonNum, same);
		fclose(fp);
	}
	else if (mode == "strip" && __argc > 5)
	{
		ok = Strip(__argv[2], __argv[3], __argv[4], strtof(__argv[5], nullptr));
	}
	else if (mode == "shots")
	{
		const std::string outDir = __argv[3];
		FILE* log = fopen((outDir + "/log.txt").c_str(), "w");
		const int screen = MakeScreen(kRender, kRender, FALSE);
		for (const Shot& s : ReadShots(__argv[2]))
		{
			if (__argc > 4 && s.name != __argv[4]) continue;
			if (!TakeShot(s, outDir, screen, log)) ok = false;
		}
		fclose(log);
	}
	else
	{
		ok = false;
	}
	DxLib_End();
	return ok ? 0 : 2;
}
