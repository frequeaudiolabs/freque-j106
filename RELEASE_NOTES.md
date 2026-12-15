## Freque-j106 v0.1.0

JUNO-106 風のシンセ（ultramaster_kr106 がもと）の Mac 用プラグイン（VST3 / AU）。Apple Silicon と Intel の両方に対応。

- 6音ポリ（ポリI）、ラダーフィルター、エンベロープ、PWM、サブ、ノイズ、HPF、BBD コーラス（I / II）、ポルタメント
- JUNO-106 の `.syx`（APR 形式）と名前つき `.json` を読み込み、単品・まとめて書き出し。ファクトリー音色128個つき
- 品質（1x / 2x / 4x）とリミッターの切り替え

### 入れかた
zip の中の `Freque-j106.vst3` を `/Library/Audio/Plug-Ins/VST3/` に、`Freque-j106.component` を `/Library/Audio/Plug-Ins/Components/` に入れ、
ターミナルで `sudo xattr -cr /Library/Audio/Plug-Ins/VST3/Freque-j106.vst3 /Library/Audio/Plug-Ins/Components/Freque-j106.component` を実行します（署名・公証なし）。

ライセンス: GPL-3.0（`LICENSE`、`NOTICE.md`）。
