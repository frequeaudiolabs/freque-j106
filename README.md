# Freque-j106

JUNO-106 風のシンセ（ultramaster_kr106 がもと）を、DAW で使えるプラグイン（Mac: VST3 / AU）にしたものです。 by Freque Audio Labs

![画面](screenshot.png)

- 6音ポリ（実機と同じ「ポリI」の声の割り当て）。DCO（ノコギリ・パルス・PWM・サブ・ノイズ）→ ラダーフィルター → エンベロープ → HPF → BBD コーラス（I / II）。
- 音色は JUNO-106 の `.syx`（APR 形式、単品・まとめて）と、名前つきの `.json` バンクを **Load .syx** で読み込めます。**Save tone**（単品 .syx）、**Save bank**（まとめて .syx か名前つき .json）で書き出せます。
- 最初から kr106 のファクトリー音色128個が入っています。
- 全体の設定: PORTAMENTO、QUALITY（1x / 2x / 4x、標準は2x）、LIMITER（やわらかいリミッター、標準はON）、MASTER。
- DAW のプロジェクトに、つまみの状態・音色名・音色の一覧が保存されます。
- MIDI: ノート、サスティンペダル（CC64 = HOLD）、モジュレーション（CC1 = LFO トリガー）、All Notes Off。ピッチベンドはまだありません。
- Roland 社の音色は入っていません。

## 作り方（ビルド）
GitHub の「Actions」で Mac 用（Apple Silicon と Intel の両方）を自動で作ります（`.github/workflows/build.yml`）。Release を公開すると、zip が自動で載ります。
手元で作るなら: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --target FrequeJ106_VST3`（JUCE 8.0.8 を自動で取ってきます）。

## 元の音との答え合わせ
音を作る部分は kr106 の C++ をそのまま使っているので、元の kr106 と1サンプルずつ同じです。
HTML 版（`reference/juno-106-mini.html`）とも、ファクトリー128音で比べています（`tests/README.md`）。

## インストール（Mac）
`Freque-j106.vst3` を `/Library/Audio/Plug-Ins/VST3/` に、`Freque-j106.component` を `/Library/Audio/Plug-Ins/Components/` に**直接**入れます。
ダウンロードしたものは署名・公証をしていないので、ターミナルで `sudo xattr -cr /Library/Audio/Plug-Ins/VST3/Freque-j106.vst3 /Library/Audio/Plug-Ins/Components/Freque-j106.component` を実行してください（`~` は引用符で囲まないこと）。

ライセンスは GPL-3.0。使っているものは `NOTICE.md` を見てください。
