#pragma once
#include <unordered_map>
#include <deque>

class Voice
{
public:
	/** 番号とファイルを結びつける */
	void Register(int no, const char* filePath);

	/** 1つめを鳴らし、その後2つめをならす */
	void Play(int first, int second, float volume);

	/** キューの最後に追加する。何も鳴っていなければすぐ鳴らす(割り込まない) */
	void Add(int no);

	/** 再生を止める */
	void Stop();

	/** 毎フレームで呼ぶ。１つめが終わったら次を鳴らす */
	void Update();

	/** 再生中のボイスに、今の設定値を反映する */
	void ApplyVolume();

	/** 基本音量を設定する */
	void SetBaseVolume(float volume) { m_baseVolume = volume; }

private:
	/** 再生 */
	void PlayOne(int on);

	/** キューの先頭から、鳴らせるものを1つ鳴らす */
	void PlayNext();

	/** 波形データが登録済みか */
	bool IsRegistered(int no) const;

	/** 最終音量を返す */
	float CalcFinalVolume() const;

	/** キューに積める最大数 */
	static constexpr size_t QUEUE_MAX = 8;

	/** 秒数が未登録のときに使う長さ */
	static constexpr float DEFAULT_SECONDS = 1.0f;

	/** 計算した長さから引く時間 */
	static constexpr float TAIL_TRIM = 0.4f;

	/** 番号ごとの再生の長さ */
	std::unordered_map<int, float> m_durations;

	SoundSource* m_source = nullptr;

	/** 鳴らす順番を待っている番号 */
	std::deque<int> m_queue;

	/** 今ならしているボイスの経過時間と長さ */
	float m_timer = 0.0f;
	float m_currentDuration = 0.0f;

	float m_baseVolume = 1.0f;
};

