#include "stdafx.h"
#include "SetteiManager.h"

namespace
{
	/** 範囲に収める */
	int ClampLevel(int level)
	{
		if (level < 0) return 0;
		if (level > SetteiManager::VOLUME_MAX) return SetteiManager::VOLUME_MAX;
		return level;
	}
}

SetteiManager* SetteiManager::m_instance = nullptr;

bool SetteiManager::Start()
{
	m_instance = this;
	return true;
}

void SetteiManager::SetMasterLevel(int level)
{
	m_masterLevel = ClampLevel(level);
}

void SetteiManager::SetBGMLevel(int level)
{
	/** クラス外から値が変更されても保存するようにする */
	m_bgmLevel = ClampLevel(level);
}

void SetteiManager::SetSELevel(int level)
{
	m_seLevel = ClampLevel(level);
}

void SetteiManager::SetVoiceLevel(int level)
{
	m_voiceLevel = ClampLevel(level);
}

void SetteiManager::Vibrate(float duration, float power) const
{
	/** 設定がOFFなら振動させない */
	if (!m_vibration)
	{
		return;
	}
	g_pad[0]->SetVibration(duration, power);
}