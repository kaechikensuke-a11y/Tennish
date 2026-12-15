#include "stdafx.h"
#include "Character.h"
#include "Ball/Ball.h"
#include "SoundManager/SoundManager.h"
#include "SoundManager/SE/SE.h"
#include "Source/Court/CourtConst.h"
#include "Scene/Pause/PauseState.h" 
#include "Scene/Option/SetteiManager.h"
#include "Effect/EffectManager.h"

namespace
{
	const char* BLUE_PLAYER_MODEL_PATH = "Assets/model/Player/TennisPlayerBlue.tkm";
	constexpr float PLAYER_POSITION_Y = -900.0f;

	constexpr float TOSS_SPEED        =  1100.0f; /** トスで上に投げる速さ */
	constexpr float HAND_HEIGHT       =  350.0f;  /** 足元から手までの高さ */
	constexpr float SWING_ENABLE_TIME =    0.3f;  /** トス後、打てるようになるまでの時間 */

	constexpr float SERVE_FLIGHT_TIME =    2.0f;/** 打ってから着地までの時間 */
	constexpr float SERVICE_BOX_X     =  550.0f;/** サービスボックス中央のX */
	
	constexpr float NET_Z = 4000.0f; /** ネットのZ座標 */
	constexpr float SERVICE_LINE_DIST = 2000.0f; /** ネットからサービスラインまでの距離 */

	constexpr float HIT_RANGE         =  600.0f; /** ボールを打てる水平距離 */
	constexpr float HIT_MAX_HEIGHT	  = 1500.0f; /** 足元からこの高さまでなら打てる */
	constexpr float RALLY_DIST_NEAR	  = 1500.0f; /** ネット寄りに落ちる */
	constexpr float RALLY_DIST_FAR	  = 3500.0f; /** ベースラインに落ちる */

	constexpr float RALLY_TIME_LOW  =    1.2f; /** 打点が低いときの飛行時間 */
	constexpr float RALLY_TIME_HIGH =    1.0f; /** 打点が高いときの飛行時間 */
	constexpr float HIT_HEIGHT_LOW  =  220.0f; /** 足元からこの高さ以下なら */
	constexpr float HIT_HEIGHT_HIGH = 1100.0f; /** 足元からこの高さ以上なら */

	constexpr float SERVE_FLIGHT_TIME_JUST = 1.0f; /** サーブの飛行時間 */
	constexpr float JUST_SERVE_WINDOW       = 0.2f;	/** ジャストサーブになる時間 */

	constexpr float NET_MARGIN = 0.0; /** ネットからこれ以上は近づけない距離 */

	/** チャージ中の移動速度の倍率 */
	constexpr float CHARGE_SPEED_RATE[3] = { 2.0f / 3.0f,1.0f / 2.0f,1.0f / 3.0f };

	/** チャージ段階ごとのエフェクトの種類と大きさ */
	const EffectType CHARGE_EFFECT[3] =
	{
		EffectType::en_ChargeFirst,
		EffectType::en_ChargeSecond,
		EffectType::en_ChargeThird
	};
	constexpr float CHARGE_EFFECT_SCALE[3] = { 100.0f,130.0f,170.0f };

	/** 段階に入った瞬間の振動と強さ */
	constexpr float CHARGE_VIBRATION_POWER[3] = {0.1f,0.3f,0.6f};
	constexpr float CHARGE_VIBRATION_TIME = 0.15f;

	/** ショットを打った瞬間の振動の強さ(チャージごとに強さを大きくする) */
	constexpr float HIT_VIBRATION_POWER[3] = { 0.5f,0.7f,1.0f };

	/** サーバーの目印の大きさと、足元からの高さ */
	constexpr float SERVER_EFFECT_SCALE  = 50.0f;
	constexpr float SERVER_EFFECT_HEIGHT =   800.0f;
	constexpr float SERVER_EFFECT_FAR_RATE = 3.0f;

	/** ショットの種類から尻尾の色を決める */
	TrailType ToTrailType(ShotType shot)
	{
		switch (shot)
		{
		case ShotType::en_BackSpin: return TrailType::en_Blue;   /** ドロップ */
		case ShotType::en_TopSpin:  return TrailType::en_Orange; /** ドライブ */
		case ShotType::en_Curve:    return TrailType::en_Green;  /** カーブ */
		default:                    return TrailType::en_White;  /** 通常 */
		}
	}

}

Character::~Character()
{
	if (m_chargeEffectHandle != -1 && EffectManager::GetInstance() != nullptr)
	{
		EffectManager::GetInstance()->Stop(m_chargeEffectHandle);
	}

	if (m_serverEffectHandle != -1 && EffectManager::GetInstance() != nullptr)
	{
		EffectManager::GetInstance()->Stop(m_serverEffectHandle);
	}
}

bool Character::Start()
{
	/** 子クラスが指定していればそれを使い、なければ既定のモデルを使う */
	const char* path = (m_modelPath != nullptr) ? m_modelPath : BLUE_PLAYER_MODEL_PATH;

	/** 立ちアニメーションの再生 */
	m_animator.Load();
	m_modelRender.Init(path, m_animator.GetAnimationClips(), m_animator.GetAnimationClipNum(), enModelUpAxisZ);
	
	/** キャラクターの向きの初期化 */
	Vector3 facing(0.0f, 0.0f, m_serveDirZ);
	m_rotation.SetRotationYFromDirectionXZ(facing);
	m_animator.Bind(&m_modelRender);

	m_modelRender.SetPosition(m_position);
	m_modelRender.Update();

	/** 立ちアニメーションをループさせる */
	m_animator.PlayLoop(CharacterAnimator::en_Idle);
	return true;
}

void Character::Update()
{
	if (PauseState::IsPaused()) return;

	if (m_ball == nullptr)
	{
		m_ball = FindGO<Ball>("ball");
	}
	/** どう動きたいかを子クラスから受け取る */
	Intent intent;
	if (m_controlEnabled)
	{
		intent = DecideIntent();
	}

	/** チャージ中のエフェクトと振動 */
	UpdateChargeEffect(intent);

	/** 経過時間 */
	float dt = g_gameTime->GetFrameDeltaTime();

	/** 移動できる状態かどうか */
	bool isMove = (m_serveState == ServeState::en_Waiting) ||
		(m_serveState == ServeState::en_Done);

	/** サーブがまだワンバウンドしていない間は動けない */
	if (IsServeInFlight())
	{
		isMove = false;
	}

	/** サーブ関連のアニメ再生中は動けない */
	if (m_animator.IsOneShotPlaying())
	{
		const auto cur = m_animator.GetCurrent();
		if (cur == CharacterAnimator::en_ServeToss || cur == CharacterAnimator::en_ServeHit ||
			cur == CharacterAnimator::en_SwingLeft || cur == CharacterAnimator::en_SwingRight)
		{
			isMove = false;
		}
	}

	/** 移動できる状態なら */
	if (isMove)
	{
		/** チャージ中は段階に応じて移動を遅くする */
		float speedRate = 1.0f;

		if (intent.isCharging)
		{
			speedRate = CHARGE_SPEED_RATE[intent.chargeLevel];
		}

		/** 座標を動かす */
		m_position.x += intent.moveX * m_speed * speedRate * dt;
		m_position.z += intent.moveZ * m_speed * speedRate * dt;

		/** 左右を倒したら、その側を記憶(走りアニメの選択用) */
		if (fabsf(intent.moveX) > 0.2f)
		{
			m_lastSide = (intent.moveX > 0.0f) ? 1.0f : -1.0f;
		}
	}

	if (!m_isModelTarget)
	{

		/** 相手のコートには入れないようにする */
		if (m_serveDirZ > 0.0f)
		{
			const float limitZ = NET_Z - NET_MARGIN;
			if (m_position.z > limitZ) m_position.z = limitZ;
		}
		else
		{
			const float limitZ = NET_Z + NET_MARGIN;
			if (m_position.z < limitZ) m_position.z = limitZ;
		}

	}
	/** 高さは常に固定 */
	m_position.y = PLAYER_POSITION_Y;

	/** 体の向きは常に相手コート側に固定 */
	Vector3 facing(0.0f, 0.0f, m_serveDirZ);
	
	/** もし試合が終了したらカメラ目線にする */
	if (m_isModelTarget)
	{
		facing = m_ModelTarget - m_position;
		facing.y = 0.0f;
		if (facing.Length() > 0.001f)
		{
			facing.Normalize();
		}
		else
		{
			facing.Set(0.0f, 0.0f, -1.0f);
		}
	}
	m_rotation.SetRotationYFromDirectionXZ(facing);

	/** サーブ */
	UpdateServe(intent);

	/** サーバーのエフェクト */
	UpdateServerEffect();

	/** ラリー(打ち返し) */
	UpdateRally(intent);

	/** アニメーション */
	UpdateAnimation(intent,isMove);

	/** 動かした座標をモデルに反映する */
	m_modelRender.SetPosition(m_position);
	m_modelRender.SetRotation(m_rotation);
	m_modelRender.Update();
}

void Character::UpdateServe(const Intent& intent)
{
	/** ボールを探す */
	if (m_ball == nullptr)
	{
		m_ball = FindGO<Ball>("ball");
		if (m_ball == nullptr) return;
	}

	switch (m_serveState)
	{
	case ServeState::en_Waiting:
		/** ボールには触らない */
		break;
	case ServeState::en_Ready:
		/** ボールを手の位置に固定する */
		m_ball->SetHeld(true);
		m_ball->SetPosition(m_position + Vector3(0.0f, HAND_HEIGHT, 0.0f));
		
		/** ボタンでトス */
		if (intent.isSwing)
		{
			m_ball->SetHeld(false); /** 物理計算を再開 */
			m_ball->SetVelocity(Vector3(0.0f, TOSS_SPEED, 0.0f)); /** 真上に投げる */

			m_tossTimer = 0.0f; /** 経過時間を0から数える */
			m_serveState = ServeState::en_Tossed;
			m_animator.PlayOneShot(CharacterAnimator::en_ServeToss);
		}
		break;

	case ServeState::en_Tossed:
		/** トスしてからの経過時間を計算 */
		m_tossTimer += g_gameTime->GetFrameDeltaTime();

		/** もう一度ボタンで打つ */
		if (intent.isSwing && m_tossTimer > SWING_ENABLE_TIME)
		{
			/** 一番高い位置にあるボールを打てたらジャストサーブ */
			bool isJust = fabsf(m_tossTimer - GetTossApexTime()) <= JUST_SERVE_WINDOW;
			float flightTime = isJust ? SERVE_FLIGHT_TIME_JUST : SERVE_FLIGHT_TIME;

			/*
			 * 自分の立ち位置と対角線を狙う
			 * 自分が左にいれば+1,右にいれば-1にして対角線を狙う
			 */
			float diagonal = (m_position.x >= 0.0f) ? -1.0f : 1.0f;

			/** 着地地点を決める */
			Vector3 target;
			target.x = diagonal * SERVICE_BOX_X; /** 対角線ボックス中央 */
			target.y = CourtConst::GROUND_Y; /** 地面に着地させる */
			target.z = NET_Z + m_serveDirZ * (SERVICE_LINE_DIST * 0.6f); /** ネットから相手側へ */
			
			/** 打点からtargetへ1秒で着地する初速を逆算 */
			Vector3 vel = CalcHitVelocity(m_ball->GetPosition(), target, flightTime);
			m_ball->SetVelocity(vel);
			m_ball->SetLastHitPlayer(this);
			m_ball->SetServe(true);
			m_ball->StartTrail(isJust ? TrailType::en_Red : TrailType::en_White);

			/** サーブを打つ音 */
			if (isJust)
			{
				SoundManager::GetInstance()->PlaySE(SEType::en_ServeAceSE);
			}
			else
			{
				SoundManager::GetInstance()->PlaySE(SEType::en_ShotSE);
			}
			/** プレイヤーのサーブなら振動させる(設定がOFFなら中で無視される) */
			if (IsVibrateOnHit())
			{
				SetteiManager::GetInstance()->Vibrate(0.2f, 1.0f);
			}

			/** トス中のバウンドを数えない */
			m_ball->ResetBounceCount();

			m_serveState = ServeState::en_Done;
			m_animator.PlayOneShot(CharacterAnimator::en_ServeHit);
		}
		break;

	case ServeState::en_Done:
		break;
	}
}

void Character::UpdateAnimation(const Intent& intent, bool isMove)
{
	/** トス・サーブ中は終わるまで待つ */
	if (m_animator.IsOneShotPlaying()) return;

	/** 体から見て左か右か(Enemyは反対を向いているので m_serveDirZ を掛ける) */
	const bool isLeft = (m_lastSide * m_serveDirZ > 0.0f);

	if (intent.isCharging && !m_wasCharging) m_chargeSideLeft = isLeft;
	m_wasCharging = intent.isCharging;
	const bool useLeft = intent.isCharging ? m_chargeSideLeft : isLeft;

	/** チャージ中は構えを優先 */
	if (intent.isCharging)
	{
		m_animator.PlayLoop(isLeft ? CharacterAnimator::en_ChargeLeft : CharacterAnimator::en_ChargeRight);
		return;
	}

	const bool isStickMoving = fabsf(intent.moveX) > 0.001f || fabsf(intent.moveZ) > 0.001f;

	/** チャージしていなかった場合 */
	if (isMove && isStickMoving)
	{
		/** 走りアニメーションを再生させる */
		m_animator.PlayLoop(isLeft ? CharacterAnimator::en_RunLeft : CharacterAnimator::en_RunRight);
	}
	else
	{
		/** 立ちアニメーションを再生させる */
		m_animator.PlayLoop(CharacterAnimator::en_Idle);
	}
}

float Character::GetTossApexTime() const
{
	/** 上向き / 重力 = 最高点に着くまでの時間 */
	return TOSS_SPEED / fabsf(CourtConst::GRAVITY);
}

bool Character::IsBallComing() const
{
	if (m_ball == nullptr) return false;

	/** 自分の打つ方向と逆向きに飛んでいれば、こちらに向かってくる */
	return m_ball->GetVelocity().z * m_serveDirZ < 0.0f;
}

bool Character::IsTossMissed() const
{
	return m_serveState == ServeState::en_Tossed && m_ball != nullptr && m_ball->GetBounceCount() >= 1;
}

bool Character::IsServeInFlight() const
{
	/** 返球前のレシーバー(サーバーではない側)だけが対象 */
	if (m_serveState != ServeState::en_Waiting) return false;

	/** ボールがまだ見つかっていない間(最初の1フレーム)も動けない */
	if (m_ball == nullptr) return true;

	/** サーブが打たれて、ワンバウンドしたら解除 */
	const bool serveBounced = m_ball->IsServe() && m_ball->IsHasBounced();
	return !serveBounced;
}

void Character::UpdateRally(const Intent& intent)
{
	/*
	 * ラリーの判定フロー
	 * 打てる条件を順番にチェックし、1つでも満たさなかった場合returnするようにする
	 * 1.状態がen_Waitingかen_Done
	 * 2.スイング入力あり
	 * 3.ボールがこちらに向かっている(IsBallComing:速度Zと打つ方向が逆)
	 * 4.バウンド二回未満
	 * 5.水平距離が600.0f(HIT_RANGE)以内
	 * 6.高さが1500.0f(HIT_MAX_HEIGHT)以下
	 */

	if (m_ball == nullptr) return;

	/** 打てるのは、レシーブ待ち(最初の返球)かラリー中 */
	if (m_serveState != ServeState::en_Waiting &&
		m_serveState != ServeState::en_Done) return;

	/** スイング再生中は振り直さない */
	if (m_animator.IsOneShotPlaying()) return;

	if (!intent.isSwing) return;                    /** ボタンを押していない */
	
	/** 空振りでも振る(ボールの条件より前に再生する) */
	const bool isLeft = m_wasCharging ? m_chargeSideLeft : (m_lastSide * m_serveDirZ > 0.0f);
	m_animator.PlayOneShot(isLeft ? CharacterAnimator::en_SwingLeft : CharacterAnimator::en_SwingRight);

	if (!IsBallComing()) return;                    /** 相手の方へ飛んでいくボールは打てない */
	if (m_ball->GetBounceCount() >= 2) return;      /** 2バウンド後は打てない(ポイント終了) */

	/** ボールが届く範囲にあるか */
	Vector3 diff = m_ball->GetPosition() - m_position;
	float height = diff.y;                 /** 足元からボールの高さ */
	diff.y = 0.0f;                         /** 水平距離だけで判定 */
	if (diff.Length() > HIT_RANGE) return; /** HIT_RANGEより遠かったら打ち返せない */
	if (height > HIT_MAX_HEIGHT) return;   /** HIT_MAX_HEIGHTより高いと届かない */

	/** 狙いの値を範囲内に収める */
	float aimX = intent.aimX;
	if (aimX > 1.0f) aimX = 1.0f;
	if (aimX < -1.0f) aimX = -1.0f;

	/** 基準の着地距離 */
	float baseDist = (RALLY_DIST_NEAR + RALLY_DIST_FAR) * 0.5f;

	/** 基本の飛行時間(打点が低いほど長く、高いほど短い) */
	float t = (height - HIT_HEIGHT_LOW) / (HIT_HEIGHT_HIGH - HIT_HEIGHT_LOW);
	if (t < 0.0f) t = 0.0f;
	if (t > 1.0f) t = 1.0f;
	float baseTime = RALLY_TIME_LOW + t * (RALLY_TIME_HIGH - RALLY_TIME_LOW);

	/** ショットの種類とチャージ段階から弾道パラメータを作る */
	ShotParam sp = MakeShotParam(intent.shot, intent.chargeLevel,baseDist, baseTime, aimX, m_position.x);

	Vector3 target;
	target.x = aimX * sp.aimWidth;
	target.y = CourtConst::GROUND_Y; /** 地面に着地させる */
	target.z = NET_Z + m_serveDirZ * sp.distFromNet; /** 相手コートに打ち返す */

	/*
	 * 戻りカーブ: 曲がる分を見越して、打ち出しを反対側へずらす。
	 * 横の曲がり量は 1/2*a*t^2 なので、それを引いた地点を狙えば
	 * 曲がった結果が target に着地する
	 */
	Vector3 aimPoint = target;
	aimPoint.x -= 0.5f * sp.curveAccel * sp.flightTime * sp.flightTime;

	Vector3 vel = CalcHitVelocity(m_ball->GetPosition(), aimPoint, sp.flightTime, sp.gravityScale);
	m_ball->SetVelocity(vel);
	m_ball->SetLastHitPlayer(this);
	m_ball->SetServe(false);
	m_ball->SetShotEffect(sp.curveAccel, sp.gravityScale, sp.bounceScale);
	m_ball->StartTrail(ToTrailType(intent.shot));

	SoundManager::GetInstance()->PlaySE(SEType::en_ShotSE);

	/** プレイヤーが打ち返したなら振動させる */
	if (IsVibrateOnHit())
	{
		int hitLevel = intent.chargeLevel;
		if (hitLevel < 0) hitLevel = 0;
		if (hitLevel > 2) hitLevel = 2;
		SetteiManager::GetInstance()->Vibrate(HIT_VIBRATION_POWER[hitLevel], 0.1f);
	}

	m_ball->ResetBounceCount();
	m_serveState = ServeState::en_Done;

}

Vector3 Character::CalcHitVelocity(const Vector3& from, const Vector3& target, float flightTime,float gravityScale) const
{
	Vector3 vel;

	/** ボールに掛かる重力に合わせる(ドライブは重力が強い) */
	float g = CourtConst::GRAVITY * gravityScale;

	vel.x = (target.x - from.x) / flightTime;
	vel.z = (target.z - from.z) / flightTime;
	vel.y = (target.y - from.y - 0.5f * g * flightTime * flightTime) / flightTime;
	return vel;
}

void Character::UpdateChargeEffect(const Intent& intent)
{
	EffectManager* effectManager = EffectManager::GetInstance();
	if (effectManager == nullptr) return;

	/** チャージをしていない場合、エフェクトを止める */
	if (!intent.isCharging)
	{
		if (m_chargeEffectHandle != -1)
		{
			effectManager->Stop(m_chargeEffectHandle);
			m_chargeEffectLevel = -1;
			return;
		}
	}

	/** チャージ段階 */
	int level = intent.chargeLevel;
	if (level < 0) level = 0;
	if (level > 2) level = 2;

	/** チャージの段階が変わったなら、エフェクトを出し直す */
	if (level != m_chargeEffectLevel)
	{
		if (m_chargeEffectHandle != -1)
		{
			effectManager->Stop(m_chargeEffectHandle);
		}
		m_chargeEffectHandle = effectManager->Play
		(
			CHARGE_EFFECT[level], m_position, CHARGE_EFFECT_SCALE[level]
		);

		m_chargeEffectLevel = level;
	
		/** プレイヤーなら、段階に入った瞬間に振動させる */
		if (IsVibrateOnHit())
		{
			SetteiManager::GetInstance()->Vibrate
			(
				CHARGE_VIBRATION_POWER[level], CHARGE_VIBRATION_TIME
			);
		}
	}

	/** キャラが動いても、足元についてくるようにする */
	effectManager->Move(m_chargeEffectHandle, m_position, CHARGE_EFFECT_SCALE[level]);
}

void Character::UpdateServerEffect()
{
	EffectManager* effectManager = EffectManager::GetInstance();
	if (effectManager == nullptr) return;

	/** 構えている間だけ出す(トスを上げたら消す) */
	const bool show = (m_serveState == ServeState::en_Ready);

	if (!show)
	{
		if (m_serverEffectHandle != -1)
		{
			effectManager->Stop(m_serverEffectHandle);
			m_serverEffectHandle = -1;
		}
		return;
	}

	/** 奥側は遠くて小さく見えるので、大きくする */
	const float scale = (m_serveDirZ < 0.0f) ? SERVER_EFFECT_SCALE * SERVER_EFFECT_FAR_RATE	: SERVER_EFFECT_SCALE;

	const Vector3 pos = m_position + Vector3(0.0f, SERVER_EFFECT_HEIGHT, 0.0f);

	if (m_serverEffectHandle == -1)
	{
		m_serverEffectHandle = effectManager->Play(EffectType::	en_ServeEffect, pos, scale);
	}
	else
	{
		effectManager->Move(m_serverEffectHandle, pos,scale);
	}
}

void Character::Render(RenderContext& rc)
{
	m_modelRender.Draw(rc);
}