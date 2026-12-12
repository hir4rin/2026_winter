#pragma once
#include <array>

//ジャスト回避の残像(青白い姿勢をその場に置いて、薄れて消える)
class PlayerAfterImage
{
public:
	~PlayerAfterImage();

	//次の Draw で今の姿勢を1つ置く
	void RequestSpawn() { m_isRequested = true; }
	//残像の時間を進める(実フレーム)
	void Update();
	//置く頼みがあれば置いてから、全部描く
	void Draw(int playerModel, int weaponModel, bool canSpawn);
	void Clear();

private:
	static constexpr int kGhostMax = 12;
	struct Ghost
	{
		int body = -1;
		int sword = -1;
		int swordSrc = -1;//swordの複製元
		float age = 0.0f;
		bool isActive = false;
	};

	void Spawn(int playerModel, int weaponModel);
	void SetupGhostModel(int handle);
	void CopyPose(int src, int dst);

	std::array<Ghost, kGhostMax> m_ghosts;
	bool m_isRequested = false;
};
