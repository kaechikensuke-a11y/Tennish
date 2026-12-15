#include "stdafx.h"
#include "SoundManager.h"
#include "SE/SE.h"
#include "BGM/BGM.h"
#include "Voice/Voice.h"

namespace
{
	/** ポイントに対するボイス */
	const VoiceType POINT_VOICE[4] =
	{
		VoiceType::en_Love,
		VoiceType::en_Fifteen,
		VoiceType::en_Thity,
		VoiceType::en_Forty
	};
}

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
	m_se->Register((int)SEType::en_FinishSE, "Assets/Sound/SE/FinishSE.wav");
	m_se->Register((int)SEType::en_ApplauseSE, "Assets/Sound/SE/ApplauseSE.wav");
	m_se->Register((int)SEType::en_BallBoundSE, "Assets/Sound/SE/BoundBallSE.wav");
	m_se->Register((int)SEType::en_ServeAceSE, "Assets/Sound/SE/ServeAceSE.wav");

	/* BGMを登録する
	 * SEtypeの一番後ろから番号を登録する
	 */
	m_bgm->Register((int)SEType::en_NumSE + (int)BGMType::en_TitleBGM,"Assets/Sound/BGM/TitleBGM.wav");
	m_bgm->Register((int)SEType::en_NumSE + (int)BGMType::en_ResultBGM,"Assets/Sound/BGM/ResultBGM.wav");

	/** Voiceを登録する */
	m_voice->Register(ToVoiceNo(VoiceType::en_Love),      "Assets/Sound/Voice/love.wav");
	m_voice->Register(ToVoiceNo(VoiceType::en_Fifteen),   "Assets/Sound/Voice/fifteen.wav");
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
	m_voice->Register(ToVoiceNo(VoiceType::en_Cheers),    "Assets/Sound/Voice/Cheers.wav");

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

void SoundManager::PlayVoiceList(std::initializer_list<VoiceType> list,VoiceMode mode, float volume)
{
	if (mode == VoiceMode::en_Interrupt)
	{
		/** 鳴っているコールとキューを止めて、新しい音量で始める */
		m_voice->Stop();
		m_voice->SetBaseVolume(volume);
	}

	for (VoiceType type : list)
	{
		/** en_Noneは飛ばす */
		if (type == VoiceType::en_None)
		{
			continue;
		}
		m_voice->Add(ToVoiceNo(type));
	}
}

void SoundManager::StopVoice()
{
	m_voice->Stop();
}

void SoundManager::UpdateVoiceVolume()
{
	m_voice->ApplyVolume();
}

VoiceType SoundManager::PointToVoice(PointView view)
{
	const int index = (int)view;

	if (index < 0 || index >(int)PointView::en_40)
	{
		return VoiceType::en_None;
	}
	return POINT_VOICE[index];
}

void SoundManager::PlayScoreCall(PointView server, PointView receiver)
{
	/** DeuceやAdvなど */
	if (server == PointView::en_Deuce)
	{
		PlayVoiceList({ VoiceType::en_Deuce }, VoiceMode::en_Queue);
		return;
	}

	/** Adv */
	if (server == PointView::en_Adv)
	{
		PlayVoiceList({ VoiceType::en_Adv, VoiceType::en_Server }, VoiceMode::en_Queue);
		return;
	}

	if (receiver == PointView::en_Adv)
	{
		PlayVoiceList({ VoiceType::en_Adv, VoiceType::en_Receiver }, VoiceMode::en_Queue);
		return;
	}

	/** 同点の場合(Deuce)は省く */
	if (server == receiver)
	{
		PlayVoiceList({ PointToVoice(server), VoiceType::en_All }, VoiceMode::en_Queue);
		return;
	}

	/** それ以外はサーバー側、レシーバー側の順 */
	PlayVoiceList({ PointToVoice(server),PointToVoice(receiver) }, VoiceMode::en_Queue);

}

void SoundManager::PlayOut()
{
	PlayVoiceList({ VoiceType::en_Out }, VoiceMode::en_Queue);
}

void SoundManager::PlayFinish()
{
	PlayVoiceList({ VoiceType::en_Finish }, VoiceMode::en_Queue);
}

void SoundManager::PlayTime()
{
	PlayVoiceList({ VoiceType::en_Time }, VoiceMode::en_Interrupt);
}

void SoundManager::PlayPlay()
{
	PlayVoiceList({ VoiceType::en_Play }, VoiceMode::en_Interrupt);
}

void SoundManager::PlayGamePoint()
{
	PlayVoiceList({ VoiceType::en_GamePoint }, VoiceMode::en_Queue);
}

void SoundManager::PlayMatchPoint()
{
	PlayVoiceList({ VoiceType::en_MatchPoint }, VoiceMode::en_Queue);
}

void SoundManager::PlayAdvPoint(bool isServer, bool isMatchPoint)
{
	const VoiceType point = isMatchPoint ? VoiceType::en_MatchPoint : VoiceType::en_GamePoint;
	const VoiceType who = isServer ? VoiceType::en_Server : VoiceType::en_Receiver;
	PlayVoiceList({ point, who }, VoiceMode::en_Queue);
}