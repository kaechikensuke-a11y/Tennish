#include "stdafx.h"
#include "Ball.h"
#include "Source/Court/CourtConst.h"
#include "Scene/Pause/PauseState.h"
#include "Effect/EffectManager.h"
#include "SoundManager/SoundManager.h"

namespace
{
	/** ボールのファイルパス */
	const char* BALL_MODEL_PATH = "Assets/model/Ball/Ball.tkm";

	/** バウンドの強さ */
	constexpr float BOUNCE = 0.7f;

	/** 玉の大きさ(見ながら調整する) */
	constexpr float TRAIL_SCALE = 100.0f;

	/** 玉を置く間隔(ボールが進んだ距離) */
	constexpr float TRAIL_SPACING = 60.0f;

	/** 玉が消えるまでの時間(秒)。尻尾の長さになる */
	constexpr float TRAIL_LIFE = 0.4f;

	/** 1フレームに出す玉の上限 */
	constexpr int TRAIL_MAX_EMIT = 20;

	/** 尻尾の色(TrailTypeの順) */
	const Vector4 TRAIL_COLORS[5] =
	{
		Vector4(1.0f, 1.0f, 1.0f, 1.0f),	/** 白 */
		Vector4(0.2f, 1.0f, 0.2f, 1.0f),	/** 緑 */
		Vector4(1.0f, 0.5f, 0.0f, 1.0f),	/** オレンジ */
		Vector4(1.0f, 0.1f, 0.1f, 1.0f),	/** 赤 */
		Vector4(0.0f, 0.0f, 1.0f, 1.0f),	/** 青 */
	};

	/** これより遅いバウンドは、跳ねずに止まったとみなす */
	constexpr float BOUNCE_STOP_SPEED = 100.0f;

}

Ball::~Ball()
{
	StopTrail();
}

void Ball::StartTrail(TrailType type)
{
	/** 前の玉は消さずに、寿命まで残して自然に消えさせる */
	m_isTrailActive = true;
	m_trailLastPos = m_ballPosition;

	/** これから出す玉の色を決める */
	m_trailColor = TRAIL_COLORS[(int)type];
}

void Ball::StopTrail()
{
	EffectManager* effectManager = EffectManager::GetInstance();
	if (effectManager != nullptr)
	{
		for (const TrailPuff& puff : m_trailPuffs)
		{
			effectManager->Stop(puff.handle);
		}
	}
	m_trailPuffs.clear();
	m_isTrailActive = false;
}

void Ball::EmitTrailPuff(const Vector3& pos)
{
	EffectManager* effectManager = EffectManager::GetInstance();
	if (effectManager == nullptr) return;

	const int handle = effectManager->Play(EffectType::en_BallEffect, pos, TRAIL_SCALE);
	if (handle < 0) return;

	effectManager->SetColor(handle, m_trailColor);

	TrailPuff puff;
	puff.handle = handle;
	puff.pos = pos;
	puff.color = m_trailColor;
	puff.age = 0.0f;
	m_trailPuffs.push_back(puff);
}

void Ball::UpdateTrail(float dt)
{
	EffectManager* effectManager = EffectManager::GetInstance();
	if (effectManager == nullptr) return;

	/** ボールが飛んでいる間、進んだ距離に応じて玉を置く */
	if (m_isTrailActive && !m_isHeld)
	{
		const Vector3 start = m_trailLastPos;
		const Vector3 diff = m_ballPosition - start;
		const float dist = diff.Length();

		if (dist >= TRAIL_SPACING)
		{
			int count = (int)(dist / TRAIL_SPACING);
			const bool capped = (count > TRAIL_MAX_EMIT);
			if (capped) count = TRAIL_MAX_EMIT;

			for (int i = 1; i <= count; i++)
			{
				EmitTrailPuff(start + diff * (TRAIL_SPACING * i / dist));
			}

			/** 上限を超えたときは、遅れを引きずらずに今の位置から数え直す */
			m_trailLastPos = capped ? m_ballPosition : start + diff * (TRAIL_SPACING * count / dist);
		}
	}

	/** 出ている玉を、秒数に応じて小さく薄くする */
	for (size_t i = 0; i < m_trailPuffs.size(); )
	{
		TrailPuff& puff = m_trailPuffs[i];
		puff.age += dt;

		const float t = puff.age / TRAIL_LIFE;
		if (t >= 1.0f)
		{
			/** 寿命が来たら消す */
			effectManager->Stop(puff.handle);
			m_trailPuffs[i] = m_trailPuffs.back();
			m_trailPuffs.pop_back();
			continue;
		}

		const float rate = 1.0f - t;
		effectManager->Move(puff.handle, puff.pos, TRAIL_SCALE * rate);
		effectManager->SetColor(puff.handle,
			Vector4(puff.color.x, puff.color.y, puff.color.z, puff.color.w * rate));
		i++;
	}
}

bool Ball::Start()
{
	m_ballRender.Init(BALL_MODEL_PATH);
	m_ballRender.SetPosition(m_ballPosition);
	m_ballRender.Update();
	return true;
}

void Ball::Update()
{
	if (PauseState::IsPaused()) return;

	/** ボールをプレイヤーが持っている間は物理計算を行わない */
	if (!m_isHeld)
	{
		float dt = g_gameTime->GetFrameDeltaTime();

		/** 重力とカーブの */
		m_ballSpeed.y += CourtConst::GRAVITY * m_gravityScale * dt;
		m_ballSpeed.x += m_curveAccelX * dt;

		/** 位置更新の前のZ座標を覚えておく */
		float prevZ = m_ballPosition.z;

		/** 位置更新を行う */
		m_ballPosition += m_ballSpeed * dt;

		/** ネットをまたいだか調べる(ネットにかかった後は調べない) */
		if (!m_isHitNet)
		{
			bool crossed = (prevZ - CourtConst::NET_Z) * (m_ballPosition.z - CourtConst::NET_Z) < 0.0f;
			if (crossed)
			{
				if (m_ballPosition.y < CourtConst::GROUND_Y + CourtConst::NET_HEIGHT)
				{
					/** ネットより低かったらその場で落とす */
					m_isHitNet = true;
					m_ballPosition.z = prevZ;
					m_ballSpeed.z = 0.0f;
					m_ballSpeed.x = 0.0f;
				}
				else
				{
					m_isCrossedNet = true;
				}
			}
		}

		/** 地面でバウンドさせる */
		if (m_ballPosition.y < CourtConst::GROUND_Y)
		{
			m_ballPosition.y = CourtConst::GROUND_Y;

			const float newSpeedY = -m_ballSpeed.y * BOUNCE * m_bounceScale;

			if (newSpeedY < BOUNCE_STOP_SPEED)
			{
				m_ballSpeed.y  = 0.0f;
				m_ballSpeed.x *= 0.98f;
				m_ballSpeed.z *= 0.98f;
			}
			else
			{
				SoundManager::GetInstance()->PlaySE(SEType::en_BallBoundSE);
				m_ballSpeed.y = newSpeedY;
				m_ballSpeed.x *= m_bounceScale;
				m_ballSpeed.z *= m_bounceScale;
			}
			/** 着地したらショットの効果は終わり */
			m_curveAccelX = 0.0f;
			m_gravityScale = 1.0f;
			m_bounceScale = 1.0f;

			/** 1バウンド目だけ座標を記録する */
			if (m_bounceCount == 0)
			{
				m_firstBouncePos = m_ballPosition;
				m_isHasBounced = true;
			}
			m_bounceCount++;
		}
	}
	UpdateTrail(g_gameTime->GetFrameDeltaTime());

	m_ballRender.SetPosition(m_ballPosition);
	m_ballRender.Update();
}

Vector3 Ball::PredictLanding() const
{
	float g = CourtConst::GRAVITY * m_gravityScale;
	float h = m_ballPosition.y - CourtConst::GROUND_Y;
	if (h < 0.0f) h = 0.0f;

	float disc = m_ballSpeed.y * m_ballSpeed.y - 2.0f * g * h;
	float t = (-m_ballSpeed.y - sqrtf(disc)) / g;

	/** 水平は等速 + カーブの加速度分 */
	return Vector3(m_ballPosition.x + m_ballSpeed.x * t + 0.5f * m_curveAccelX * t * t,
		CourtConst::GROUND_Y,
		m_ballPosition.z + m_ballSpeed.z * t);

}

void Ball::Render(RenderContext& rc)
{
	if (!m_isVisible) return;
	m_ballRender.Draw(rc);
}
