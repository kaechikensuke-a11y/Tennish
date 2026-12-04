#pragma once

class Voice
{
public:
	/** 番号とファイルを結びつける */
	void Register(int no, const char* filePath);

	/** 1つめを鳴らし、その後2つめをならす */
	void Play(int first, int second, float volume);

	/** 再生を止める */
	void Stop();

	/** 毎フレームで呼ぶ。１つめが終わったら次を鳴らす */
	void Update();

	/** 再生中のボイスに、今の設定値を反映する */
	void ApplyVolume();

private:
	/** 再生 */
	void PlayOne(int on);

	/** 最終音量を返す */
	float CalcFinalVolume() const;

	/** 再生キューの最大数 */
	static constexpr int QUEUE_MAX = 2;

	/** 秒数が未登録のときに使う長さ */
	static constexpr float DEFAULT_SECONDS = 1.0f;

	/** 番号ごとの再生の長さ */
	std::unordered_map<int, float> m_durations;

	SoundSource* m_source = nullptr;

	/** 持っている番号 */
	int m_queue[QUEUE_MAX] = { -1,-1 };

	/** 次に鳴らす位置 */
	int m_nextIndex = QUEUE_MAX;

	/** 今ならしているボイスの経過時間と長さ */
	float m_timer = 0.0f;
	float m_currentDuration = 0.0f;

	float m_baseVolume = 1.0f;

	/** 波形データが登録済みかどうか */
	bool IsRegistered(int no) const;

};

