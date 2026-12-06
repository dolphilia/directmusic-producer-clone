# プラグイン割当と汎用エディターの外枠からDocumentWindowを撤去

標準macOS ReleaseではPlug-in Instrumentsと汎用パラメーター窓の外枠を `Component` とし、表示、位置、リサイズ、閉じる操作を `AppKitWindow` へ渡す。本文は埋め込みpeerを使い、汎用窓を閉じるとパラメーター部品を解放して割当窓のOpen Editorへ戻る。比較構成では `DocumentWindow` を使う。[割当と汎用窓](../../apps/desktop/src/appearance/PluginInstruments.cpp)

署名済み展開候補の実行ファイルSHA-256は `f696d73a421088339aa6d19a81ec662712e117295d8ab834d810f7918f8cde3c`、ZIPは `55e904c2ab3b11c6faeba93f4801a3975edc948e54c7440c12b7786f7b08aa61`。標準ReleaseのCTest 160件と比較構成159件が成功した。再リンクした実行コードは展開候補と一致した。`PluginInstruments.cpp.o` の `DocumentWindow` コンストラクター参照は比較構成だけにあり、標準でJUCE `DesktopWindow` を直接参照するソース単位は5から4になった。製品は音声専用の `juce_audio_processors_headless` と、`juce_graphics` 18、`juce_gui_basics` 5オブジェクトをリンクする。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-plugin-component-signed.PNG0pT/)

日英1×／2×の `Rack comparison.pro` で、割当窓からParameter Probeを開き0.65→0.50、Routing ProbeのBypassをOn→Offに変更した。割当窓のOpen Editorへフォーカスが戻り、Projectの保存・別起動で値を復元した。英語2×の割当窓600×352 ptとParameter Probe窓428×153 ptは、それぞれWindow Serverで1件ずつ表示され、先行 `f9e4a144…` と位置・寸法が一致した。検証用VST3をユーザー用フォルダへ一時配置し、試験後に今回のコピーを外部ディスクへ回収した。[日英の画面と別起動](../../local/juce-retirement-dec01/appkit-plugin-component-proof.Hg24BgHi/)

日英の4試行で48 kHzのCore Audioを確認した。Parameter Probeのデジタル出力ピークは0.50、Routing Probeは約0.200554、停止後ピークと外部callback欠落・期限超過は全て0件だった。0〜3,072 tickのステレオWAVは日英でそれぞれ全バイト一致し、Parameter Probeは先行候補の `b231dbf6…`、Routing Probeは先行記録の `b3ac4933…` と一致した。英語2×の汎用画面診断は856×250 px。日本語1×の割当・汎用画面で、初回失敗と同じ物理画面での倍率往復から復旧した。[再演奏と範囲WAV](../../local/juce-retirement-dec01/appkit-plugin-component-proof.Hg24BgHi/comparison.txt) · [初回復旧](../../local/juce-retirement-dec01/appkit-plugin-component-proof.Hg24BgHi/signed-bypass-ja1-verified/) · [倍率往復](../../local/juce-retirement-dec01/appkit-plugin-component-proof.Hg24BgHi/signed-parameter-ja1-verified/)

候補264ファイルと検証資料395ファイルをCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-plugin-window-hosts-2026-12-04.tsv)
