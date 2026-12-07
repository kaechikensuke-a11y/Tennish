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

	m_durations[no] = seconds;
}

void Voice::Play(int first, int second, float volume)
{
	/** 前のコールを止める */
	Stop();

	m_baseVolume = volume;
	Add(first);
	if (second >= 0)
	{
		Add(second);
	}
}

void Voice::Add(int no)
{
	/** 素材が未登録なら何もしない */
	if (!IsRegistered(no))
	{
		return;
	}
	if (m_queue.size() >= QUEUE_MAX)
	{
		return;
	}

	m_queue.push_back(no);

	/** 何もなっていない場合はすぐに鳴らす */
	if (m_source == nullptr)
	{
		PlayNext();
	}
}

void Voice::Stop()
{
	if (m_source != nullptr)
	{
		DeleteGO(m_source);
		m_source = nullptr;
	}

	m_queue.clear();
	m_timer = 0.0f;
	m_currentDuration = 0.0f;
}

void Voice::Update()
{
	if (m_source != nullptr)
	{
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
	}

	/** 次があれば鳴らす */
	PlayNext();
}

void Voice::PlayNext()
{
	while (!m_queue.empty())
	{
		const int no = m_queue.front();
		m_queue.pop_front();

		if (IsRegistered(no))
		{
			PlayOne(no);
			return;
		}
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
	
	/** 余白の分だけ早めに次へ進む。短くしすぎないよう下限を持たせる */
	m_currentDuration = (std::max)(m_currentDuration - TAIL_TRIM, 0.1f);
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