#pragma once
class EffectEmitter;

/** エフェクトの種類 */
enum class EffectType
{
	en_ChargeFirst,
	en_ChargeSecond,
	en_ChargeThird,
	en_BallEffect,
	en_ServeEffect,
	en_Num
};
class EffectManager : public IGameObject
{
public:
	static EffectManager* GetInstance() { return m_instance; }

	bool Start();

	/** エフェクトを出す */
	int Play(EffectType type, const Vector3& pos, float scale = 1.0f);

	/** 出しているエフェクトの位置と大きさを変える */
	void Move(int handle, const Vector3& pos, float scale = 1.0f);

	/** 色を変える */
	void SetColor(int handle, const Vector4& color);

	/** 新しい粒を出すのをやめる。出ている粒は寿命まで残る */
	void StopRoot(int handle);

	/** 進行を止めるのと再開する */
	void SetPaused(int handle, bool paused);

	/** エフェクトを止める */
	void Stop(int handle);
private:
	static EffectManager* m_instance;
};

