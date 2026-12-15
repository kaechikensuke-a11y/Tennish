#pragma once
#include "Source/Character/Shot/Shot.h"
#include "Source/Character/CharacterAnimator.h"
#include "Effect/EffectManager.h"
class Ball;
/** 誰が操作しても同じ処理をまとめる */
class Character : public IGameObject
{
public:
	Character(){}
	/** 継承 */
	virtual ~Character();

	bool Start();
	void Update();
	void Render(RenderContext& rc);

	/** モデルの生成後に初期位置を決める */
	void SetPosition(const Vector3& pos) { m_position = pos; }

	/** fromからtargetへflightTime秒で着地するための初速を計算して返す */
	Vector3 CalcHitVelocity(const Vector3& from, const Vector3& target,
		float flightTime, float gravityScale = 1.0f) const;

	/*
	 * サーブ権の設定(生成直後) 
	 * trueならサーブをする
	 * falseならサーブを待つ
	 */
	void SetServer(bool isServer)
	{
		m_serveState = isServer ? ServeState::en_Ready : ServeState::en_Waiting;
	}

	/*
	 * 打つ方向を決める 
	 * +1なら奥に打つ、-1なら手前側に打つ
	 */
	void SetServeDirZ(float dirZ) { m_serveDirZ = dirZ; }

	/** サーブ権と位置をリセットして、次のポイントを始める */
	void ResetForServe(bool isServer, const Vector3& pos)
	{
		m_position = pos; /** 立ち位置を戻す */
		m_serveState = isServer ? ServeState::en_Ready : ServeState::en_Waiting;/** サーブ権に応じた状態に */
		m_tossTimer = 0.0f;/** 前のトスが上がる時間を初期化 */
		m_animator.Reset();

		m_isModelTarget = false;
		/** 得点が決まった後体の向きを初期化する */
		Vector3 facing(0.0f, 0.0f, m_serveDirZ);
		m_rotation.SetRotationYFromDirectionXZ(facing);
	}

	/** カメラ目線用 */
	void FaceTo(const Vector3& targetPos)
	{
		m_ModelTarget = targetPos;
		m_isModelTarget = true;
	}

	/** 操作を止める/再開する */
	void SetControlEnabled(bool enabled) { m_controlEnabled = enabled; }

	void SetRotation(const Quaternion& rot) { m_rotation = rot; }

	const Vector3& GetPosition() const { return m_position; }

	/** トスした後に打てずにボールが落ちたかどうか */
	bool IsTossMissed() const;

	/** サーブがバウンドしたかどうか */
	bool IsServeInFlight() const;

	/** プレイヤーがショットを打ったときのみ振動させるようにするs */
	virtual bool IsVibrateOnHit() const { return false; }

/** 自分と子クラスのみ使える */
protected:

	/** サーブの状態 */
	enum class ServeState
	{
		en_Waiting,/** サーブが打たれるのを待つ */
		en_Ready,  /** 構え、ボールを手に持っている */
		en_Tossed, /** トス中、もう一度ボタンで打つ */
		en_Done    /** サーブ完了(ここからラリーを開始する) */
	};

	struct Intent
	{
		float    moveX   = 0.0f;                /** 左、右 */
		float    moveZ   = 0.0f;				/** 奥、手前 */
		bool    isSwing  = false;				/** 打つ(チャージショットの場合離した瞬間) */
		float    aimX    = 0.0f;				/** 打つ左右の狙い */
		ShotType  shot   = ShotType::en_Normal;	/** どのショットか */
		int  chargeLevel = 0;					/** チャージ段階(0～2) */
		bool isCharging  = false;				/** チャージ中かどうか */
	};

	/** サーブの状態を1フレーム進める */
	void UpdateServe(const Intent& intent);

	/** ラリー中の打ち返し処理 */
	void UpdateRally(const Intent& intent);

	/** 状態に合わせてアニメーションを選ぶ */
	void UpdateAnimation(const Intent& intent, bool isMove);

	CharacterAnimator m_animator;

	ServeState m_serveState = ServeState::en_Ready; /** 今のサーブ状態 */
	Ball* m_ball = nullptr; /** ボールへのポインタ */
	float m_serveDirZ = 1.0f; /** コートの方向(1なら奥に、-1なら手前) */

	/** 返したIntentをもとにCharacterが動く */
	virtual Intent DecideIntent() = 0;

	/** キャラクターの移動量(１秒あたり) */
	float m_speed = 1500.0f; 

	/** トスしてからの経過時間 */
	float m_tossTimer = 0.0f;

	/** 最後に倒した左右 */
	float m_lastSide = 0.0f;

	/** チャージ中の左右 */
	bool m_chargeSideLeft = false;
	bool m_wasCharging = false;

	/** トスの最高点に達するまでの時間 */
	float GetTossApexTime() const;

	/** ボールが自分のコートに向かって飛んできているか */
	bool IsBallComing() const;

	bool m_controlEnabled = true;

	/** カメラ目線かどうか(試合終了後) */
	bool m_isModelTarget = false;
	Vector3 m_ModelTarget;

	/** モデルのファイルパス(子クラスで差し替える) */
	const char* m_modelPath = nullptr;

	ModelRender m_modelRender;
	/** キャラクターの位置 */
	Vector3 m_position;
	/** キャラクターの向き */
	Quaternion m_rotation;
private:
	/** チャージ中のエフェクトと振動を更新する */
	void UpdateChargeEffect(const Intent& intent);

	/** サーバーの目印エフェクトを出し消しする */
	void UpdateServerEffect();

	/** 出しているサーバー目印のハンドル */
	int m_serverEffectHandle = -1;

	/** 出しているチャージエフェクトのハンドル */
	int m_chargeEffectHandle = -1;

	/** 今出しているエフェクトの段階 */
	int m_chargeEffectLevel = -1;
};

