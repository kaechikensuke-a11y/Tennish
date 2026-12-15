#pragma once
#include "Source/Score/ScoreManager.h"

class SE;
class BGM;
class Voice;

/** SEの種類 */
enum class SEType
{
	en_ShotSE,
	en_DecideSE,
	en_SelectSE,
	en_FinishSE,
	en_ApplauseSE,
	en_BallBoundSE,
	en_ServeAceSE,
	en_NumSE
};

/** BGMの種類 */
enum class BGMType
{
	en_TitleBGM,
	en_ResultBGM,
	en_NumBGM
};

enum class VoiceType
{
	en_None = -1,
	en_Love,
	en_Fifteen,
	en_Thity,
	en_Forty,
	en_All,
	en_Deuce,
	en_Adv,
	en_Time,
	en_Play,
	en_Out,
	en_Server,
	en_Receiver,
	en_GamePoint,
	en_MatchPoint,
	en_Finish,
	en_Cheers,
	en_Num
};

enum class VoiceMode
{
	en_Interrupt,//鳴っているコールを止めて、すぐ鳴らす
	en_Queue     //鳴っているコールが終わってから鳴らす
};

class SoundManager : public IGameObject
{
public:
	static SoundManager* GetInstance() { return m_instance; }

	bool Start();
	void Update();

	// SE を1回鳴らす
	void PlaySE(SEType type, float volume = 1.0f);

	// BGM を再生 / 停止
	void PlayBGM(BGMType type, float volume = 0.5f);
	void StopBGM();

	/** 再生中のBGMの音量を、今の設定値で更新する(設定画面から呼ぶ) */
	void UpdateBGMVolume();

	/** ボイスを鳴らす */
	void PlayVoice(VoiceType first, VoiceType second = VoiceType::en_None, float volume = 1.0f);

	/** ボイスをリスト順に鳴らす */
	void PlayVoiceList(std::initializer_list<VoiceType> list, VoiceMode mode = VoiceMode::en_Queue, float volume = 1.0f);
	
	/** 得点のコール */
	void PlayScoreCall(PointView server, PointView receiver);

	/** 各場面のコール */
	void PlayOut();      /** ライン外に打ち返したとき */
	void PlayFinish();   /**         試合終了         */
	void PlayTime();     /**    ポーズを開いたとき    */
	void PlayPlay();     /**   ポーズから戻ったとき   */
	void PlayGamePoint();
	void PlayMatchPoint();
	void PlayAdvPoint(bool isServer, bool isMatchPoint);

	void StopVoice();

	/** 再生中のボイスの音量を、い目の設定値で更新する(設定画面から) */
	void UpdateVoiceVolume();
private:
	/** VoiceTypeを、エンジンに登録すr番号に変換する */
	static int ToVoiceNo(VoiceType type);

	static SoundManager* m_instance;

	static VoiceType PointToVoice(PointView view);

	SE* m_se = nullptr;
	BGM* m_bgm = nullptr;
	Voice* m_voice = nullptr;
};

