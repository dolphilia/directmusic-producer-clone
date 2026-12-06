# 横Timelineの内蔵Patternメニュー

2026-12-03（日本時間）。横Timelineの内蔵Patternで、ピアノロール、Variationボタン、Var Switch Point、Pattern CCの右クリックメニューを共用のReskia描画へ接続した。前面ウィンドウに項目・ショートカット・選択・無効・区切りを描く。既存の入力ホストが項目幅、AX、キーと編集コマンドを扱う。子メニューが開いているときは最初のEscで子を閉じ、次のEscで親を閉じる。[横Timelineのメニュー](../../apps/desktop/src/editors/Timeline.cpp) · [共用の直接描画](../../apps/desktop/src/appearance/ProducerLook.cpp)

先行候補はarm64 `ec816b8fe0a8097e3540815b33eecb7f1a70182b2d92e42bd8282c2796ebcc1e`。署名済み展開候補は `3ff7f89d734265d1f75282c17e57908829ac82c0a03edd4f25c7867aa166c1b3`、ZIPは `304a555200509158c53907cc7f2cf93c8cd50e6f518ee814d58df52c4386b968`。標準160件、互換159件のCTestが通過した。ZIPを別場所へ展開し、実行ファイル・Reskiaのハッシュと署名を照合した。[候補](../../local/juce-retirement-dec01/pattern-timeline-menu-signed.puqdWS/sha256) · [標準CTest](../../local/juce-retirement-dec01/pattern-timeline-menu-signed.puqdWS/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/pattern-timeline-menu-signed.puqdWS/compat-ctest.log)

## 表示と編集

`S4 Integration.pro` の `Embedded.sgp` でViewsの展開・折畳みの子メニュー、Var Switch PointのInsert Switch Point、Variation 1のEnable／Disableを比較した。日英1×／2×、子から親へ戻るEscと最後のEscを確認した。切替点のEnter and Exitを追加すると `part/mrkr` と `prth` が変わり、Variationを無効にすると `prth` と表示別の `pprc` が変わって `pptd` が追加された。両操作でUndo／Redo後のSGPは先行と全バイト一致した。[英語の編集](../../local/juce-retirement-dec01/pattern-timeline-menu-proof.H6KOjM/final-pattern-en2/) · [日本語1×](../../local/juce-retirement-dec01/pattern-timeline-menu-proof.H6KOjM/final-japanese-pattern-1x/) · [日本語2×](../../local/juce-retirement-dec01/pattern-timeline-menu-proof.H6KOjM/final-japanese-pattern-2x/) · [独立RIFF検査](../../local/juce-retirement-dec01/pattern-timeline-menu-proof.H6KOjM/saved-riff.json)

WGUI-14-02の `CC Study.pro` の `Single.sgp` では展開済みのPitch BendレーンからDraw Curveを実行した。曲線の挿入・Undo／Redoを確認し、 `part/crve` の保存差が先行と全バイト一致した。初回サーフェス障害ではAppKitの状態表示から復旧し、Escで閉じられることを確認した。[CCの編集](../../local/juce-retirement-dec01/pattern-timeline-menu-proof.H6KOjM/final-cc-en2/) · [初回障害のログ](../../local/juce-retirement-dec01/pattern-timeline-menu-proof.H6KOjM/final-pattern-fault-en2/runtime.log) · [切替点の子メニューの診断](../../local/juce-retirement-dec01/pattern-timeline-menu-proof.H6KOjM/final-pattern-en2/diagnostic.png)

切替点の子メニューは画面と診断PNGの164,288画素を比較し、RGBの最大差は1だった。変更したCC文書を別プロセスで開いて再生・即時停止し、48 kHzのCore Audio callbackで発音と停止後の無音、経路とコールバックの欠落0件を確認した。範囲書き出しは内蔵Patternの192,000フレームとCCの230,400フレームで、ともに先行と全バイト一致した。[画素照合](../../local/juce-retirement-dec01/pattern-timeline-menu-proof.H6KOjM/diagnostic-pixels.txt) · [別起動のCore Audio](../../local/juce-retirement-dec01/pattern-timeline-menu-proof.H6KOjM/final-cc-reopened-en2/cc-core-audio.json) · [範囲WAV](../../local/juce-retirement-dec01/pattern-timeline-menu-proof.H6KOjM/audio-report.json)

署名済み候補257ファイルと検証資料689ファイルをCT2000X8へ保管し、転送元とハッシュを照合した。[検証資料の保管台帳](../../local/external-storage/juce-retirement-embedded-pattern-timeline-menus-2026-12-03.tsv)
