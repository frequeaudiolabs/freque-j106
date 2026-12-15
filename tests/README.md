# 試験のやり方

## 1. プラグイン本体の試験（ProcTest）
画面なしで J106Processor を動かします。`cmake -S . -B build && cmake --build build --target ProcTest` のあと、
`build/ProcTest_artefacts/ProcTest j106-factory.syx JUN6_SOUND.syx`（syx は無くても動きます）。

## 2. 元のHTML版との答え合わせ（音の数字比べ）
`reference/juno-106-mini.html` に入っている音のエンジン（`<script type="text/plain" id="engsrc">` の中身）を Node で動かして、
`tests/EngineRender.cpp`（C++ のエンジン）の出力と比べます。同じ演奏の波形の相関と音量の比を見ます。
- ファクトリー128音（3〜4音の和音）で、相関は平均 0.9996。音量の比は 0.9998〜1.0031 でした。
- いちばん差が出るのは、レゾナンスが限界近くで自己発振する音（例: Tomita、相関 0.95）。float の丸めの違いで、波形が少しずれていきます。
- 注意: HTML 版は音量(master)の変化をゆっくりつなぎます。比べるときは、最初から同じ音量にそろえてください（C++ 側は `setMaster(x, true)`）。

### 比べる道具
`tests/ref/js_render.js`（HTML版のエンジンを Node で動かす）と `tests/ref/batch128.py`（128音を順に比べる）です。
`reference/juno-106-mini.html` の `engsrc` の中身を `/home/claude/j106_engine.js` のように取り出して、パスを書き換えて使います。
