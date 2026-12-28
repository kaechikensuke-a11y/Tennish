# Tennish（テニッシュ）

<div align="center">
  <img width="700" alt="Tennish" src="https://github.com/user-attachments/assets/14dd0cc5-b0d2-46e6-9afa-0a86f43dbf0d">
</div>

**4種類のショットとチャージを使い分けて戦う、1人用の3Dテニスゲームです。**

▶ [プレイ動画（YouTube）](https://youtu.be/clhZWWu6GNA)　／　[ソースコード（GitHub）](https://github.com/kaechikensuke-a11y/Tennish)

河原電子ビジネス専門学校　ゲームクリエイター科<br>
替地 謙介（かえち けんすけ）

## 目次

- [作品概要](#overview)
- [遊び方](#operation)
- [こだわり① 4種類のショット](#shots)
- [こだわり② チャージショット](#charge)
- [こだわり③ 着地点を予測するCPU](#ball)

<a id="overview"></a>
## 作品概要

**タイトル**<br>
&emsp;Tennish（テニッシュ）

**制作人数**<br>
&emsp;1人

**制作期間**<br>
&emsp;2026年10月～2026年12月

**ゲームジャンル**<br>
&emsp;3D対戦型スポーツゲーム

**プレイ人数**<br>
&emsp;1人

**使用言語**<br>
&emsp;C++

**使用ツール**<br>
&emsp;Visual Studio 2026 / Visual Studio Code / 3ds Max 2026 / Effekseer / GitHub / Fork / ペイント

**開発環境**<br>
&emsp;K2Engine（学内エンジン） / Windows 11（64bit）

<a id="operation"></a>
## 遊び方

相手が返せない場所へボールを打ち込んでポイントを取ります。**2セット先取で勝利**です。

<div align="center">
  <img width="1245" height="916" alt="PlayMovie" src="https://github.com/user-attachments/assets/0fef22de-9c18-4421-9153-05e9f04c2376" />
</div>

<div align="center">
  <img width="1536" height="1024" alt="Controller" src="https://github.com/user-attachments/assets/2843249f-8a72-4ce5-b880-7dbbcd569e54" />
</div>

| 操作 | ボタン |
|:--|:--|
| 移動・左右の打ち分け | 左スティック |
| 通常／ドロップ／カーブ／ドライブ | B／A／X／Y |
| チャージ | A・B・X・Yを長押し |
| ポーズメニュー | ビュー |

- **サーブ**：A・B・X・Yでトスを上げ、もう一度押して打つ。頂点で打つと強烈なサーブになる
- **打ち返し**：ボールに近づき、タイミングよくA・B・X・Yを押す（チャージ中は離す）

<a id="shots"></a>
## こだわり① 4種類のショット

<table align="center">
  <tr>
    <td align="center">通常（B）</td>
    <td align="center">ドロップ（A）</td>
  </tr>
  <tr>
    <td align="center">
<div align="center">
<img width="360" height="299" alt="Shot" src="https://github.com/user-attachments/assets/33678ed4-3780-4089-bf86-c51af14de894" />
</div>
    </td>
    <td align="center">
<div align="center">
  <img width="360" height="300" alt="Drop" src="https://github.com/user-attachments/assets/3e3f17a5-0701-4e0e-b927-a7fc9d086a26" />

</div>
    </td>
  </tr>
  <tr>
    <td align="center">基準となるショット。倒した側へわずかに曲がる</td>
    <td align="center">遅いが手前に落ち、あまり跳ねない</td>
  </tr>
  <tr>
    <td align="center"><b>カーブ（X）</b></td>
    <td align="center"><b>ドライブ（Y）</b></td>
  </tr>
  <tr>
    <td align="center">
<div align="center">
<img width="360" height="300" alt="Curve" src="https://github.com/user-attachments/assets/d64c3215-95c0-4629-81f0-3a80cdae79ec" />

</div>
    </td>
    <td align="center">
<div align="center">
  <img width="360" height="299" alt="Drive" src="https://github.com/user-attachments/assets/6ff25f7f-1af4-4b76-9ed5-e34a95ad7620" />

</div>
    </td>
  </tr>
  <tr>
    <td align="center">大きく曲がる（Lv.1で通常の2倍の曲がり幅）</td>
    <td align="center">速いが、左右に狙える幅は通常の約6割</td>
  </tr>
</table>

### なぜ実装したか
- ショットが1種類だと、打ち合いが単調になると考えた
- 相手の位置を見て打ち方を選ぶ駆け引きを作りたかった

### どう実装したか
<div align="center">
 <img width="1200" height="676" alt="ShotFlow" src="https://github.com/user-attachments/assets/3fa5cbf8-51e9-4b6e-bff6-bed448d629b2" />
</div>

- 押されたボタンでショットの種類を決定する
- 飛行時間・着地の深さ・跳ね返り・重力・左右の幅を「表」にまとめ、種類とチャージ段階で値を選ぶ
- 表にすることで、処理を書き換えずに数値だけで調整できる
- カーブの曲がり幅から、ボールに加える横の加速度を逆算する

### 生まれた効果
- 相手が後ろならドロップ、端に寄っていれば逆側へカーブ、と状況で打ち分けられる

<a id="charge"></a>
## こだわり② チャージショット

長押しで3段階まで溜め（0.5秒でLv.2、1.0秒でLv.3）、**離した瞬間に打ちます**。段階が上がるほど、各ショットの特徴が強くなります。

| ショット | Lv.1 → Lv.3 の変化 |
|:--|:--|
| 通常 | 飛行時間が15%短くなる |
| ドロップ | 着地の深さが0.5倍→0.3倍、跳ね返りが0.6倍→0.3倍 |
| カーブ | 曲がり幅が1.5倍になる |
| ドライブ | 飛行時間が20%短くなり、跳ね返りが強くなる |

<div align="center">
  <img width="480" alt="レベル1から3まで溜まる様子" src="sprite/Charge.gif">
</div>

<table align="center">
  <tr>
    <td align="center">Lv.1（白）</td>
    <td align="center">Lv.2（青）</td>
    <td align="center">Lv.3（オレンジ）</td>
  </tr>
  <tr>
    <td align="center">
<div align="center">
 <img width="230" height="250" alt="FirstLevel" src="https://github.com/user-attachments/assets/9a07a67c-609e-49fe-89c0-4b66aef4ff02" />

</div>
    </td>
    <td align="center">
<div align="center">
  <img width="230" height="250" alt="SecondLevel" src="https://github.com/user-attachments/assets/3422907b-913b-439d-bcc4-f7f08fa65ef9" />

</div>
    </td>
    <td align="center">
<div align="center">
<img width="230" height="250" alt="ThirdLevel" src="https://github.com/user-attachments/assets/c88b1335-069b-4b5b-8a70-8367fb03c269" />

</div>
    </td>
  </tr>
  <tr>
    <td align="center">
<div align="center">
  <img width="260" alt="レベル1のショット" src="sprite/Charge1.gif">
</div>
    </td>
    <td align="center">
<div align="center">
  <img width="260" alt="レベル2のショット" src="sprite/Charge2.gif">
</div>
    </td>
    <td align="center">
<div align="center">
  <img width="260" alt="レベル3のショット" src="sprite/Charge3.gif">
</div>
    </td>
  </tr>
</table>

### なぜ実装したか
- タイミングよく打つだけでは、攻めに出る場面を作りにくいと感じた
- 「早く打ち返す」か「溜めて強く打つ」かを選ぶ駆け引きを作りたかった

### どう実装したか
<div align="center">
<img width="1507" height="844" alt="ChargeFlow" src="https://github.com/user-attachments/assets/c7d0fc6e-8936-4d6d-a8dc-d8e494c194c9" />

</div>

- 長押しした時間に応じて段階を上げ、色で知らせる
- ボタンを離した瞬間に打ち返し、段階に応じた値を表から選ぶ

### 生まれた効果
- 余裕がある時は溜めて攻め、ない時はすぐ返す、という判断が生まれる

<a id="ball"></a>
## こだわり③ 着地点を予測するCPU

### なぜ実装したか
- ボールが落ちる前に、CPUが落下地点へ動き出せるようにするため

### どう実装したか
<div align="center">
  <img width="1508" height="847" alt="Predict" src="https://github.com/user-attachments/assets/196aa5e3-f6a9-4f3f-ae20-b438de9812f9" />

</div>

- ボールの高さ・縦の速度・重力から、着地までの時間を計算する
- その時間と横方向の速度・カーブの加速度から、落下地点を求める
- CPUは、バウンド前は予測地点へ、バウンド後はボールの現在位置へ移動する

### 生まれた効果
- カーブの曲がりも考慮して、CPUが先回りできる

<!--
【追加する内容があれば、この囲みの外へ出して使う】

## 改善したこと
| 改善前 | 改善後 |
|:--:|:--:|
| <img src="sprite/Before1.gif" width="360" alt="改善前"> | <img src="sprite/After1.gif" width="360" alt="改善後"> |
- きっかけ：
- やったこと：
- 効果：

## 開発でぶつかった壁
- 問題：
- 原因と調べ方：
- 解決方法：
- 結果：
-->
