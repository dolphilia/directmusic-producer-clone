# Echo曲線の数値入力

Echo曲線の開始・終了・長さの12時刻欄と開始値・終了値を、既存のAppKit数値入力に直接つないだ。標準のフォームの生成経路から旧 `PropertyNumberEditor` を外した。Segment Loopと枠の位置、保存値、スピンの設定を共用する。Tabは無効な欄を飛ばして時刻・Type・値・操作項目を巡回する。[Echoフォーム](../../apps/desktop/src/editors/ProducerProperties.cpp) · [リンク監査](../../local/juce-retirement-dec01/appkit-echo-number-input-signed.zADhBs/linkage/echo-number-symbols.json)

署名済みarm64展開候補の実行ファイルは `7cffbc82dff21bba6fde7f73c03110a17181c3854b7c25d7895f62856310cee5`、ZIPは `de8e928f59ecabd88526b5481df95526a366ae8b038372f4cab09763ea6d5155`。標準Releaseの160件と比較構成159件のCTestが通過した。静的リンクは `juce_graphics` 18、`juce_gui_basics` 5入力だった。[候補とCTest](../../local/juce-retirement-dec01/appkit-echo-number-input-signed.zADhBs/)

`Case.pro` の `SfxAlarm.sgp` で時計時刻のGrid、無効なFlipのキー送り、Typeと値の間の逆送り、Esc、終了値55.000→57.125、上スピンで57.126、Undo／Redoと別起動を確認した。英語2×の同条件の画面246,492画素は先行と一致した。日本語1×で初回障害から復旧し、同じ保存値を復元した。音楽時刻用の作業コピーでは開始1:1:4:24と、小節・拍のTab往復を確認した。最初の比較では保存前後の前面窓の順序と日本語のTypeラベルで自動操作が停止した。Propertiesの開閉と前面化を明示し、日本語の「種類」で検査して完了した。[英語](../../local/juce-retirement-dec01/appkit-echo-number-input-proof.U9V8XF/candidate-confirmed-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-echo-number-input-proof.U9V8XF/candidate-confirmed-ja1/) · [音楽時刻](../../local/juce-retirement-dec01/appkit-echo-number-input-proof.U9V8XF/candidate-music-en2/) · [画素差](../../local/juce-retirement-dec01/appkit-echo-number-input-proof.U9V8XF/field-pixels.txt)

日英の保存SGPは先行と全バイト一致し、SHA-256は `95bec0376d8017a4add847ef54d9e3d8e4a1eb7ab8c30ef64b6aae44538156a1`。独立RIFF読取りで2本目の `prcc` レコードの終値のみ55から57.125999450683594へ変わり、時刻範囲704〜1720、開始値、形状、開始条件、1本目のレコードを保持した。0〜2,248 tickの48 kHzステレオWAVは先行と全バイト一致し、70,237フレームだった。別起動のCore Audioは双方とも非無音96,474フレームで自然終了し、終了時ピークと3種の欠落は0だった。[RIFFの値](../../local/juce-retirement-dec01/appkit-echo-number-input-proof.U9V8XF/candidate-confirmed-en2/curves.json) · [音声結果](../../local/juce-retirement-dec01/appkit-echo-number-input-proof.U9V8XF/echo-audio/report.json)

候補266件と検証資料274件をCT2000X8へ保管し、全件のハッシュと展開後の署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-echo-number-input-2026-12-04.tsv)
