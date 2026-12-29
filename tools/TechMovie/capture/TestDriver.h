#pragma once
#include <map>
#include <string>
class SceneMain;
//動画の素材を撮るためのもの(ゲームのコピーにだけ入れる)
struct TestDriver
{
	static inline SceneMain* scene = nullptr;
	static inline bool f8 = false;
	static inline float stickX = 0.0f;
	static inline std::map<std::string, bool> buttons;
	//対策なしの映像用
	static inline bool noBlend = false;//カメラの補間なし
	static inline bool noAirCam = false;//空中のカメラなし
	static inline bool noBattleCam = false;//バトルカメラなし
	static inline bool noFlip = false;//壁があっても逆側へ行かない
	static inline bool noToken = false;//攻撃権の制限なし
	static bool Tick();//falseで終了
	static void AfterDraw();
	static void Se(const std::string& name);
};
