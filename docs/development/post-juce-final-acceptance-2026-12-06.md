# JUCE描画退役後の統合受入を同一の配布候補で照合

2026年12月6日。macOS 15.8.3（24H241、arm64）。Producerの基点 `c51de81a4cf996d872fc3115bc3b7c44b9949aab` の作業ツリーから、標準の `macos-release` を新規構成した。署名してZIPから展開した配布候補の実行ファイルSHA-256は `8e640b8192630ff3ace8f52360cb390950a7f2c3b91d5e01779b31a8d05a510c`、ZIPは `1488f96c63621a1d2541759d5184f9bcfb85d8b52d8a2c8301223deb1216b2bf`。前回の単一文書保存候補と実行コード領域のSHA-256 `4170679baaccd7123e94c7bdbb4b2b05b9e1df9f0d34d21bc5633e36dd2ae434` が一致した。 [配布ZIP・検証資料](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-final-acceptance.979LKAvy/>) · [単一文書保存の比較](post-juce-document-save-2026-12-06.md)

## ビルドと静的リンク

製品CTest 160件、独立接続8件、保持型UIデモ6件が通過した。3構成が自動展開した6ライブラリの全ファイルを、受入時の確定コミットのスナップショットと照合した。署名済み展開版の233翻訳単位、リンク入力とマップ、シンボル、同梱Mach-O 2本でJUCE GUI依存は0件。製品の自作5ライブラリは静的リンクだった。 [確定コミットと取得方式](../plans/macos-post-juce-integration-plan.md#7-自作cライブラリの統合作業) · [ビルドと監査のログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-final-acceptance.979LKAvy/>)

## 設定・Properties・浮動窓

英語2×と日本語1×のSettingsで、Workspace Toolbarのクリックと取消し、Tab／Space、AXPress、別起動後の値を確認した。英語2×ではKeyboard Shortcutsの列メニュー、列幅、スクロール、先頭と末尾の行を照合した。File PropertiesのCacheを切り替え、Undo／Redo後に保存し、別プロセスで値を復元した。

既受入の候補と、日英のチェックボックス各6画像、英語のショートカット一覧4画像、Cacheのチェックボックス4画像の比較領域が全画素一致した。日本語のAXPressはクライアントに `-25205` を返した。直後のチェックと設定ファイルは更新され、別起動でも値が一致した。

浮動Propertiesでは2文書の切替と確認窓の取消しを行った。浮動Synth Statusでは親窓の最小化と復元、閉鎖後のキーフォーカス、配置の別起動復元を確認した。再生中の48 kHzコールバックに信号があり、停止とResetで対応する発音数が戻った。 [これまでの比較範囲](post-juce-integration-release-2026-12-06.md#設定一覧properties) · [最終操作の記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-final-acceptance.979LKAvy/gui/>)

日本語1×の本体では、PChannel名の未確定入力をEscで取り消し、再入力で確定した「日本語」を設定と別プロセスで照合した。独立接続のキーウィンドウ試験でも、未確定入力の取消し、再入力、絵文字を含む選択範囲と候補位置の追従を確認した。 [IMEの採用条件と確認範囲](post-juce-ime-input-inventory-2026-12-06.md)

英語2×のドックと日本語1×の浮動Project Treeで、無効なPasteと現在の並べ替えのチェックをVoiceOverの字幕で確認した。英語の初回は無効状態を確認した後、子メニューに選択が移らなかった。再試行では `VO+右矢印` で子を開き、`VO+下矢印` と `VO+Space` でファイルサイズ順を確定した。日英ともEscとmacOSのFileメニューの後にTreeへ戻り、Shift＋F10で行メニューを開き直した。外部AXクライアントで無効項目の `AXEnabled=0`、選択中の項目の `AXMenuItemMarkChar=✓`、未選択項目のマークなしも確認した。 [VoiceOverとフォーカスのログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-final-acceptance.979LKAvy/gui/>)

## 再生中のTimeline

`Vertical Integration.pro` を同じ英語2×の1280 pt窓で再生した。横と縦それぞれでスクロール24入力とズーム14入力が画面に反映された。表は退役完了時の基準と今回の候補の測定値。

| 操作 | 入力から表示までのp95（基準→候補） | 描画のp95（基準→候補） | 提示のp95（基準→候補） |
| --- | --- | --- | --- |
| 横スクロール | 37.177→55.509 ms | 4.597→4.563 ms | 0.780→0.734 ms |
| 横ズーム | 129.707→105.941 ms | 5.328→4.561 ms | 0.785→0.769 ms |
| 縦スクロール | 49.519→49.729 ms | 5.961→5.042 ms | 1.844→1.693 ms |
| 縦ズーム | 118.633→120.392 ms | 6.154→6.310 ms | 1.826→1.818 ms |

2方向とも48 kHzで1回折り返して自然終了した。非ゼロ出力1,117,907フレームとWave出力24,000フレームは基準と一致し、外部コールバック欠落、経路欠落、締切超過は各0件だった。描画と提示の更新領域・サンプル数も保存した。 [入力列と比較結果](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-final-acceptance.979LKAvy/timing/>)

横方向を同じセッションで続けて再測定した。表示p95はスクロールが45.642→52.081 ms、ズームが102.493→136.297 ms。スクロールは初回と再測定の両方で候補の表示p95が長かった。対応づけたスクロール24件の入力から描画開始までのp95は、初回が16.202→13.165 ms、再測定が17.428→17.554 ms。再測定の描画p95は5.203→5.340 ms、提示p95は0.779→0.798 msだった。表示のp95は試行間で変動し、今回の測定から追加の表示待ちを一つの処理に特定できなかった。再試行も全入力が反映され、音声フレーム数と欠落0件を確認した。 [再測定](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-final-acceptance.979LKAvy/timing/repeat-comparison.json>)

同じ2版で実行順を入れ替え、WindowServerの表示時刻で横方向を4試行追試した。スクロールの表示p95は統合候補が約1.4〜6.6 ms長く、描画開始から提示までは両版とも約5〜6 msだった。全入力の反映と再生中の欠落0件を再確認した。 [表示時刻と収録時刻を分けた追試](post-juce-horizontal-display-timestamps-2026-12-06.md)

## 検証環境と受入範囲

表示倍率の1×／2×はアクティブな外部画面1台で切り替えた。MacBookの蓋は閉じており、入力は内蔵マイク、物理MIDIの送受信先は0件だった。物理画面間の移動、音響録音と聴取、物理MIDI送受信は本計画の受入範囲外とする。 [改定後の受入範囲](../plans/macos-post-juce-integration-plan.md#6-変更単位と統合受入) · [計測時の機器条件](macos-juce-retirement-integration-hardware-2026-12-04.md)
