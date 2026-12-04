#include "stdafx.h"
#include "Voice.h"
#include "Scene/Option/SetteiManager.h"

void Voice::Register(int no, const char* filePath)
{
	g_soundEngine->ResistWaveFileBank(no, filePath);
	
	/** 登録した波形データから、再生の長さを計算して覚えておく */
	auto waveFile = g_soundEngine->GetWaveFileBank().FindWaveFile(no);
	if (waveFile == nullptr || waveFile->GetFormat() == nullptr)
	{
		return;   // 読み込めなかったときは、仮の長さ(DEFAULT_SECONDS)が使われる
	}

	const float seconds = (float)waveFile->GetSize()
		/ (float)waveFile->GetFormat()->nAvgBytesPerSec;

	/** 確認用。素材ができたら、Audacityで見た長さと比べてください */
	char log[128];
	sprintf_s(log, "Voice %d : %.3f sec\n", no, seconds);
	OutputDebugStringA(log);

	m_durations[no] = seconds;
}

void Voice::Play(int first, int second, float volume)
{
	/** 前のコールを止める */
	Stop();

	/** 素材が未登録なら早期リターン */
	if (!IsRegistered(first))
	{
		return;
	}

	m_baseVolume = volume;
	m_queue[0] = first;
	m_queue[1] = second;

	/** 1つめを鳴らし、次に鳴らす位置を２つめにする */
	PlayOne(m_queue[0]);
	m_nextIndex = 1;
}

void Voice::Stop()
{
	if (m_source != nullptr)
	{
		DeleteGO(m_source);
		m_source = nullptr;
	}

	m_queue[0] = -1;
	m_queue[1] = -1;
	m_nextIndex = QUEUE_MAX;
	m_timer = 0.0f;
}

void Voice::Update()
{
	if (m_source == nullptr)
	{
		return;
	}

	/** 再生時間 */
	m_timer += g_gameTime->GetFrameDeltaTime();

	/** まだなっている場合は何もしない */
	if (m_timer < m_currentDuration)
	{
		return;
	}

	/** 鳴り終わったので片づける */
	DeleteGO(m_source);
	m_source = nullptr;

	/** 次があれば鳴らす */
	if (m_nextIndex < QUEUE_MAX && m_queue[m_nextIndex] >= 0 && IsRegistered(m_queue[m_nextIndex]))
	{
		PlayOne(m_queue[m_nextIndex]);
		m_nextIndex++;
	}
}

void Voice::ApplyVolume()
{
	if (m_source == nullptr)
	{
		return;
	}
	m_source->SetVolume(CalcFinalVolume());
}

void Voice::PlayOne(int no)
{
	/** 登録された長さを調べる。なければ仮の長さを使う */
	auto it = m_durations.find(no);
	m_currentDuration = (it != m_durations.end()) ? it->second : DEFAULT_SECONDS;
	m_timer = 0.0f;

	m_source = NewGO<SoundSource>(0);
	m_source->Init(no);
	m_source->SetVolume(CalcFinalVolume());
	m_source->Play(false);
}

float Voice::CalcFinalVolume() const
{
	SetteiManager* setting = SetteiManager::GetInstance();
	return m_baseVolume * setting->GetVoiceRate() * setting->GetMasterRate();
}

bool Voice::IsRegistered(int no) const
{
	if (no < 0 || no >= MAXWAVEFILENUMBER)
	{
		return false;
	}
	return g_soundEngine->GetWaveFileBank().FindWaveFile(no) != nullptr;
}