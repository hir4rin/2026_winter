#pragma once
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
	//マスター音量の初期値(255が最大)
	constexpr int kDebugBgmMasterVolumeDefault = 80;
	constexpr int kDebugSEMasterVolumeDefault = 100;
	constexpr int kBgmMasterVolumeDefault = 90;
	constexpr int kSEMasterVolumeDefault = 100;
}

//敵(雑魚)のボイスを鳴らす場面//割合・優先は SoundManager.cpp の kEnemyVoiceInfos
enum class EnemyVoice
{
	Die,//倒れた
	Blow,//大きく吹き飛ぶ・腕を斬られる
	Find,//見つけた
	Attack,//攻撃
	Damage,//軽く斬られた
	Num
};

struct SeFade
{
	int handle = -1;//フェード対象の再生ハンドル
	int startVolume = 0;//フェード開始時点の音量
	int elapsedFrame = 0;//フェード開始からの経過フレーム
	int totalFrame = 1;//フェードにかけるフレーム数
};

class SoundManager
{
public:

	void Init();
	void Update();

	void PlaySE(const std::string& name);
	//暗殺・確殺のボイス(半分の確率で、5つからランダム)
	void PlayExecuteVoice();
	//攻撃のボイス(前のボイスから間隔をあけて、確率で)
	void PlayAttackVoice();
	//被弾のボイス
	void PlayDamageVoice();
	//敵のボイス(敵全体で間隔をあけて、場面ごとの確率で)
	void PlayEnemyVoice(EnemyVoice voice);
	bool HasSE(const std::string& name)const;//読めている音か
	void PlayBgm(const std::string& name);//同じ曲が鳴っていれば何もしない
	void ChangeBgm(const std::string& name, int fadeFrames);//今の曲をフェードアウトしながら切り替える
	void PlaySELoop(const std::string& name);

	void StopBgm();
	void StopSE(const std::string& name);
	void FadeOutSE(const std::string& name, int frames);//指定フレームかけて音量を0にしながら止める
	void FadeOutBgm(int frames);//再生中のBGMを指定フレームかけて音量を0にしながら止める(呼んだ直後からPlayBgmで別のBGMを重ねて再生できる)
	//音量の段階(0～kVolumeLevelMax。kVolumeLevelDefault が初期の音量)
	static constexpr int kVolumeLevelMax = 10;
	static constexpr int kVolumeLevelDefault = 7;
	void SetBgmLevel(int level);
	void SetSELevel(int level);
	void SetVoiceLevel(int level);
	int GetBgmLevel()const { return m_bgmLevel; }
	int GetSELevel()const { return m_seLevel; }
	int GetVoiceLevel()const { return m_voiceLevel; }

	//ミュート(全音量を0にする)の切り替え。F3キーに割り当てる想定
	void ToggleMute();
	bool IsMuted()const { return m_isMuted; }

private:
	//敵(雑魚)のボイス//値は SoundManager.cpp
	struct EnemyVoiceInfo
	{
		const char* name;//音の名前(Voiceの後ろ)//EnemyDie0.wav のように番号が付く
		int num;//本数
		int rate;//流す確率(%)
		int priority;//小さいほど優先//間隔中でも、前の声より上なら鳴らす
	};
	static const EnemyVoiceInfo kEnemyVoiceInfos[static_cast<int>(EnemyVoice::Num)];//EnemyVoiceの順

	//ミュート中なら0を、そうでなければvolumeそのものを返す。ChangeVolumeSoundMemに渡す直前に必ずこれを通す
	int ApplyMute(int volume)const { return m_isMuted ? 0 : volume; }
	int CalcBgmVolume(const std::string& name)const;//マスター音量×曲ごとの倍率
	int CalcSeVolume(const std::string& name)const;//マスター音量×SEごとの倍率
	static int CalcMasterVolume(int defaultVolume, int level);//段階からマスター音量


	std::unordered_map<std::string, int> m_sounds;
	std::unordered_map<std::string, int>m_soundVolumes;//名前と音量を紐づける
	std::unordered_map<std::string, float>m_seRates;//SEの音量倍率
	std::unordered_map<std::string, float>m_bgmRates;//BGMの音量倍率
	std::unordered_map<std::string, bool>m_bgmLoops;//BGMをループするか
	std::unordered_map<std::string, int>m_bgmStartMs;//BGMを流し始める位置(ミリ秒)
	//内部的なもの
#ifdef _DEBUG
	static constexpr int kDefaultBgmVolume = kDebugBgmMasterVolumeDefault;
	static constexpr int kDefaultSEVolume = kDebugSEMasterVolumeDefault;
#else
	static constexpr int kDefaultBgmVolume = kBgmMasterVolumeDefault;
	static constexpr int kDefaultSEVolume = kSEMasterVolumeDefault;
#endif
	int m_masterVolume = kDefaultBgmVolume;//255が最大
	int m_masterVolume2 = kDefaultSEVolume;//255が最大
	int m_bgmLevel = kVolumeLevelDefault;//BGMの段階
	int m_seLevel = kVolumeLevelDefault;//SEの段階
	int m_voiceVolume = kDefaultSEVolume;//ボイスのマスター音量(名前が Voice で始まる音)
	int m_voiceLevel = kVolumeLevelDefault;//ボイスの段階
	void ApplyPlayingSeVolume();//鳴っているSEに今の音量を反映
	//見た目用
	int m_currentBgm = -1;
	std::string m_currentBgmName;

	bool m_isMuted = false;//ミュート中かどうか(F3キーでトグル)
	
	//フェードアウト中のSEの一覧
	std::vector<SeFade> m_seFades;

	int m_voiceCoolFrame = 0;//0になるまで攻撃ボイスを鳴らさない
	int m_enemyVoiceCoolFrame = 0;//0になるまで、前より優先が上の敵のボイスだけ鳴らす
	int m_enemyVoicePriority = 0;//最後に鳴らした敵のボイスの優先
};


