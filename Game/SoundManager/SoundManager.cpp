#include "stdafx.h"
#include "SoundManager.h"
#include "SE/SE.h"
#include "BGM/BGM.h"
#include "Voice/Voice.h"

SoundManager* SoundManager::m_instance = nullptr;

bool SoundManager::Start()
{
	m_instance = this;

	m_se = new SE;
	m_bgm = new BGM;
	m_voice = new Voice;
	
	/** SEを登録する */
	m_se->Register((int)SEType::en_ShotSE, "Assets/Sound/SE/ShotSE.wav");
	m_se->Register((int)SEType::en_DecideSE, "Assets/Sound/SE/DecideSE.wav");
	m_se->Register((int)SEType::en_SelectSE, "Assets/Sound/SE/SelectSE.wav");

	/* BGMを登録する
	 * SEtypeの一番後ろから番号を登録する
	 */
	m_bgm->Register((int)SEType::en_NumSE + (int)BGMType::en_TitleBGM,
		"Assets/Sound/BGM/TitleBGM.wav");

	/** Voiceを登録する */
	m_voice->Register(ToVoiceNo(VoiceType::en_Love),      "Assets/Sound/Voice/love.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_Fiftenn),   "Assets/Sound/Voice/fiftenn.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_Thity),     "Assets/Sound/Voice/thity.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_Forty),     "Assets/Sound/Voice/forty.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_All),       "Assets/Sound/Voice/all.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_Deuce),     "Assets/Sound/Voice/deuce.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_Adv),       "Assets/Sound/Voice/adv.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_Time),      "Assets/Sound/Voice/time.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_Play),      "Assets/Sound/Voice/play.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_Out),       "Assets/Sound/Voice/out.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_Server),    "Assets/Sound/Voice/server.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_Receiver),  "Assets/Sound/Voice/receiver.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_GamePoint), "Assets/Sound/Voice/gamePoint.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_MatchPoint),"Assets/Sound/Voice/matchPoint.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_Finish),    "Assets/Sound/Voice/finish.wav");

	return true;
}

void SoundManager::Update()
{
	/** ボイスの再生キューを進める */
	m_voice->Update();
}

void SoundManager::PlaySE(SEType type, float volume)
{
	/** SEの番号で、登録した音を一回鳴らす */
	m_se->Play((int)type, volume);
}

void SoundManager::PlayBGM(BGMType type, float volume)
{
	/** BGMの番号はSEと番号が被らないようにする */
	m_bgm->Play((int)SEType::en_NumSE + (int)type, volume);
}

void SoundManager::StopBGM()
{
	m_bgm->Stop();
}

void SoundManager::UpdateBGMVolume()
{
	m_bgm->ApplyVolume();
}

int SoundManager::ToVoiceNo(VoiceType type)
{
	/** SE・BGMの番号にかぶらせないように調整する */
	return (int)SEType::en_NumSE + (int)BGMType::en_NumBGM + (int)type;
}

void SoundManager::PlayVoice(VoiceType first, VoiceType second, float volume)
{
	/** ２つめがなければ-1を渡す */
	const int secondNo = (second == VoiceType::en_None) ? -1 : ToVoiceNo(second);
	m_voice->Play(ToVoiceNo(first), secondNo, volume);
}

void SoundManager::StopVoice()
{
	m_voice->Stop();
}

void SoundManager::UpdateVoiceVolume()
{
	m_voice->ApplyVolume();
}