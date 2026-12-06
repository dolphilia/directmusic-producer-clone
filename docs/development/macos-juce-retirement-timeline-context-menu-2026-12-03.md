# 横・縦Timelineの共用メニュー

2026-12-03（日本時間）。Timelineの音符・ルーラー・見出し、Sequence終端外から開く共用メニューを前面のReskia描画に接続した。横と縦の同じコマンドを既存の入力ホストから呼び、サブメニューを閉じる最初のEscと親を閉じる次のEscを分けた。[共用メニューの実装](../../apps/desktop/src/editors/Timeline.cpp) · [表示と入力の橋渡し](../../apps/desktop/src/appearance/NativePopupMenuLook.h)

先行は `00457409bba298bf831f226853b5e4134789eacec0ceba817dce89822a5b872d`。署名済みarm64の展開候補は `302ee8212ecde3864dccb474ebeff7da0fd07cbbe04d339b51b6002ba997cc6d`、ZIPは `26c6554003a9ec5e04b176cce60b3396503a7e38296d33611aec0eefe047445a`。空の場所への展開とコード署名を照合し、標準160件、互換159件のCTestが通過した。[候補のハッシュ](../../local/juce-retirement-dec01/timeline-context-menu-signed.fic5Ql/sha256) · [標準CTest](../../local/juce-retirement-dec01/timeline-context-menu-signed.fic5Ql/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/timeline-context-menu-signed.fic5Ql/compat-ctest.log)

`Vertical Integration.pro` の `00 Integrated Segment.sgp` で横・縦のPiano Rollを右クリックし、Snap ToのNoneを選んでInsert Noteを実行した。子・親を順に閉じるEsc、確定、Undo／Redoと保存を確認し、横と縦の保存SGPは各ケースで先行と全バイト一致した。Sequence終端外の別メニューではInsertで追加し、同じ履歴と保存を先行と照合した。[横の操作](../../local/juce-retirement-dec01/timeline-context-menu-proof.Vq6N6f/signed-horizontal-en2/) · [縦の操作](../../local/juce-retirement-dec01/timeline-context-menu-proof.Vq6N6f/signed-vertical-en2/) · [Sequence終端外](../../local/juce-retirement-dec01/timeline-context-menu-proof.Vq6N6f/signed-after-end-en2/)

英語の2×で親メニューを診断PNGへ採取し、日本語900 ptの1×／2×でSnap Toの表示とEscを確認した。英語1×では初回サーフェス障害から復旧した後も親子をEscで閉じられた。[日本語1×](../../local/juce-retirement-dec01/timeline-context-menu-proof.Vq6N6f/signed-vertical-ja1/) · [日本語2×](../../local/juce-retirement-dec01/timeline-context-menu-proof.Vq6N6f/signed-vertical-ja2/) · [初回失敗のログ](../../local/juce-retirement-dec01/timeline-context-menu-proof.Vq6N6f/signed-vertical-fault-en1/runtime.log)

横・縦の実画面と診断PNGは、それぞれ456,288画素でRGBの最大差が1だった。3ケースの範囲WAVはそれぞれ48 kHz・192,000フレームで、先行と全バイト一致した。変更した縦のSegmentを別起動し、48 kHzでコールバックの発音とStop後の無音、経路・コールバック欠落0件を確認した。[画素照合](../../local/juce-retirement-dec01/timeline-context-menu-proof.Vq6N6f/diagnostic-pixels.txt) · [範囲WAV](../../local/juce-retirement-dec01/timeline-context-menu-proof.Vq6N6f/audio-report.json) · [別起動のCore Audio](../../local/juce-retirement-dec01/timeline-context-menu-proof.Vq6N6f/signed-edited-audio/edited-core-audio.json)

縦のChordmap列では `External-before.pro` の作業コピーに既存の2枚目のChordmapを登録し、F11の参照一覧からChordmap1をUnused Mapへ変更した。Undo／Redo・保存と別起動を両候補で照合した。保存SGPは全バイト一致し、独立RIFF検査で変更は参照の `file`、`guid`、`name` に限られた。[別起動の参照値](../../local/juce-retirement-dec01/timeline-context-menu-proof.Vq6N6f/final-chordmap-confirm/reopened-reference.ax) · [独立RIFF比較](../../local/juce-retirement-dec01/timeline-context-menu-proof.Vq6N6f/chordmap-riff-diff.json)

署名済み候補257ファイルと検証資料558ファイルをCT2000X8へ保管し、転送元とハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-timeline-context-menu-2026-12-03.tsv)
