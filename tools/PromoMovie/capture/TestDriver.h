#pragma once
#include <map>
#include <string>
class SceneMain;
//PVの素材を撮るためのもの(ゲームのコピーにだけ入れる)
struct TestDriver
{
	static inline SceneMain* scene = nullptr;
	static inline bool f8 = false;
	static inline float stickX = 0.0f;
	static inline std::map<std::string, bool> buttons;
	static inline bool noBlend = false, noAirCam = false, noBattleCam = false, noFlip = false, noToken = false;
	static inline bool hud = false;
	static bool Tick();//falseで終了
	static void AfterDraw();
	static void ApplyCam();//自由なカメラ(描く直前)
	static void Se(const std::string& name);
	static int Stage(); static bool IsTitle();
};
