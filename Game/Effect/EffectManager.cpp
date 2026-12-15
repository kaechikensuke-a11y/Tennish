#include "stdafx.h"
#include "EffectManager.h"

EffectManager* EffectManager::m_instance = nullptr;

bool EffectManager::Start()
{
	m_instance = this;

	/** エフェクトを登録する */
	EffectEngine::GetInstance()->ResistEffect
	(
		(int)EffectType::en_ChargeFirst,
		u"Assets/Effect/ChargeFarst/ChargeFirst.efk"
	);
	EffectEngine::GetInstance()->ResistEffect
	(
		(int)EffectType::en_ChargeSecond,
		u"Assets/Effect/ChargeFarst/ChargeSecond.efk"
	);
	EffectEngine::GetInstance()->ResistEffect
	(
		(int)EffectType::en_ChargeThird,
		u"Assets/Effect/ChargeFarst/ChargeThird.efk"
	);
	EffectEngine::GetInstance()->ResistEffect
	(
		(int)EffectType::en_BallEffect,
		u"Assets/Effect/BallEffect/BallEffect.efk"
	);
	EffectEngine::GetInstance()->ResistEffect
	(
		(int)EffectType::en_ServeEffect,
		u"Assets/Effect/ServerEffect/ServeEffect.efk"
	);

	return true;
}

int EffectManager::Play(EffectType type, const Vector3& pos, float scale)
{
	EffectEngine* engine = EffectEngine::GetInstance();

	/** 登録したエフェクトを取り出して再生する */
	Effekseer::EffectRef effect = engine->LoadEffect((int)type);
	const int handle = engine->Play(effect);
	if (handle < 0)
	{
		/** 呼び出しに失敗した時用に-1を返す */
		return -1;
	}

	/** 場所と大きさを決める */
	Move(handle, pos, scale);
	return handle;
}

void EffectManager::Move(int handle, const Vector3& pos, float scale)
{
	if (handle < 0)
	{
		return;
	}

	EffectEngine::GetInstance()->UpdateEffectWorldMatrix
	(
		handle, pos, g_quatIdentity, Vector3(scale, scale, scale)
	);
}

void EffectManager::Stop(int handle)
{
	if (handle < 0)
	{
		return;
	}

	EffectEngine::GetInstance()->Stop(handle);
}

void EffectManager::SetColor(int handle, const Vector4& color)
{
	if (handle < 0) return;

	EffectEngine::GetInstance()->SetEffectColor
	(
		handle,
		(int)(color.x * 255.0f),
		(int)(color.y * 255.0f),
		(int)(color.z * 255.0f),
		(int)(color.w * 255.0f)
	);
}

void EffectManager::StopRoot(int handle)
{
	if (handle < 0) return;
	EffectEngine::GetInstance()->StopRootEffect(handle);
}

void EffectManager::SetPaused(int handle, bool paused)
{
	if (handle < 0) return;
	EffectEngine::GetInstance()->SetEffectPaused(handle, paused);
}