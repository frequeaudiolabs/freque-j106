# Freque-j106 — 使っているもの（著作権とライセンス）

Freque-j106 は Freque Audio Labs が作った、JUNO-106 風のシンセ・プラグインです。
下のソフトウェアをもとにしているため、**ソースコードを公開**し、GPL-3.0（`LICENSE`）と AGPL-3.0（JUCE）の条件に従って配ります。

- **Ultramaster KR-106**（https://github.com/kayrockscreenprinting/ultramaster_kr106）— JUNO-106 のエミュレーター。**GPL-3.0**。
  音を作る部分（`third_party/kr106/` の中身。オシレーター、エンベロープ、LFO、フィルター、コーラス、HPF、声の割り当てなど）は、ここの `Source/DSP/` をそのまま使っています（版: `third_party/kr106/COMMIT.txt`）。
  - 著作者: Karl LaRocca、David Mansfield（Original Ultramaster Group）、2026 JUCE Port & Rewrite: Karl LaRocca（`third_party/kr106/AUTHORS`）
  - ROM の逆アセンブル: Gordon Pearce ／ アンチエイリアス・オシレーターの試験: u/qpoxnap
  - フィルターの帯域のモデルは L. Köper, M. Holters, F. Esqueda, J.D. Parker, "A Virtual Analog Model of the EDP Wasp VCF," DAFx 2022 に基づく（kr106 の AUTHORS による）
  - ファクトリー音色128個（名前つき）も kr106 のものです（`Source/Factory.h`）。Roland 社の音色データではありません。
- **juno-106-mini.html**（`reference/`）— kr106 の音作りを JavaScript に移した、単一HTML版（GPL-3.0）。画面の構成、つまみの一覧、syx（APR形式）の読み書き、ポルタメントの扱いは、ここから移しました。答え合わせにも使っています（`tests/README.md`）。
- **JUCE 8** — プラグインの枠組み。AGPL-3.0 と商用ライセンスの二本立て。ここでは AGPL-3.0 で使っています。https://juce.com
- 「Juno」「JUNO-106」は Roland 社の名称・商標です。このプラグインは Roland 社とは関係がありません（互換の syx 形式を読み書きするだけです）。

（法律の専門家による確認はしていません。商用で配るときは、ご自身で確認してください。）
