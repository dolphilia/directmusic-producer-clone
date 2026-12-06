# JUCE描画退役後の統合Release

2026年12月6日。macOS 15.8.3（24H241、arm64）。標準の `macos-release` を新しいNinjaディレクトリに構成し、署名したアプリをZIPから新規展開して使用した。実行ファイルSHA-256は `72d73c4e0aedbbf302a9754ca5780957a8f097ec18b20046edd753255b364373`、ZIPは `c76f211eb2fb5e4ed14589e7d7a8852179ebb08a6201e02025ea9d6d6f986a8e`。比較基準は退役完了版 `7c2586f8…`。 [配布ZIP、署名、操作と保存の証拠](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-integration-release.RxJNnPko/>)

## 設定・一覧・Properties

- 英語2×・日本語1×のSettingsで `Enable Workspace Toolbar` をクリック、Tab／Space、AXPressで操作した。枠外でのマウス解放は設定を維持し、確定した値は設定ファイルと別起動で一致した。実験的な機能ページにTab順を設けた。基準版でTabを送ったときはカテゴリ一覧にフォーカスが残った。日本語のAXPressは `-25205` を返したが、呼び出し直後のチェック状態は切り替わり、別起動でも値が残った。初期、取消し、クリック、Spaceの比較領域は両倍率で全画素一致。英語の別起動時も全画素一致した。
- SettingsのKeyboard Shortcutsで列のコンテキストメニュー、Esc、列幅の確定、横スクロール、コマンド一覧のクリック・矢印・Page Down・Home／Endを照合した。行とセルのAXを採取した。メニュー閉鎖時および最初・最後の行を選んだとき、一覧の798×302 pxの比較領域は基準版と一致した。
- 同じ候補でContainerの参照からFile PropertiesのCacheページを開き、 `Keep cached after release of container` を切り替えた。Undo／Redoで値が戻り、変更を取り消した試行では入力の5ファイルが一致した。別の作業コピーでは `Showcase.cop` を保存し、別プロセスでチェックを復元した。初期、切替、Undoのチェックボックス領域は基準版と全画素一致した。Redo後は同じ表示値で、ラベルの領域に最大11階調の差があった。
- Project Treeの通常入口を英語ドックと日本語浮動で再試験した。日本語IMEはPChannel名の未確定入力を取り消し、再入力を確定して別起動で復元した。 [Treeの比較](post-juce-retained-project-menu-2026-12-06.md)

## 再生と画面更新

署名済み候補の横と縦のTimelineを再生し、再生しながら拡大・スクロールして即時停止した。Core Audioは48 kHzで、横122,366、縦121,342フレームの非ゼロ出力を観測した。停止後のピーク、外部コールバック欠落、経路欠落、締切超過は各0。

`Vertical Integration.pro` の作業コピーを使い、英語2×の1280 pt窓に退役時と同じ24スクロール入力と14ズーム入力を送った。横の起点は現行AXの `Clock ruler` チェックボックスの中心高を使った。表示更新は全ケースで入力数と一致した。下表は基準版→候補のp95。 [測定手順の基準](macos-juce-retirement-horizontal-native-position-2026-12-03.md#横縦の入力から画面まで)

| 操作 | 入力から表示まで | 描画 | 提示 |
| --- | --- | --- | --- |
| 横スクロール | 37.177→51.839 ms | 4.597→5.270 ms | 0.780→0.773 ms |
| 横ズーム | 129.707→97.251 ms | 5.328→5.191 ms | 0.785→0.785 ms |
| 縦スクロール | 49.519→54.298 ms | 5.961→6.294 ms | 1.844→1.925 ms |
| 縦ズーム | 118.633→112.715 ms | 6.154→6.105 ms | 1.826→1.839 ms |

4回とも48 kHzで1回折り返して自然終了した。非ゼロ1,117,907フレームとWave 24,000フレームが一致し、コールバック・経路の欠落と締切超過は0件だった。物理画面間の移動、音響録音と聴取、物理MIDI機器は機器を使う追試に引き継ぐ。 [実機条件](macos-juce-retirement-integration-hardware-2026-12-04.md)

## バイナリ監査とソース

Release CTestは160件。JUCE GUIのヘッダー参照、リンク入力、リンクマップ、シンボル、同梱物、動的依存はいずれも0件。コンパイラーの依存記録は233翻訳単位、同梱Mach-Oは実行ファイルとReskiaの2本。`fileclipboard`、`filedialogbridge`、`atomicwrite`、`windowhost`、`uicomponents` のリンク入力は静的アーカイブだった。 [監査とリンク入力](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-integration-release.RxJNnPko/audit/>)

受入ソースに差分のあった `libwindowhost` と `libuicomponents` を元リポジトリの専用ブランチへ反映した。単体Releaseは各3件と10件、インストール済み `libuicomponents` のC／C++利用は3件が通過した。元リポジトリの確定コミットはそれぞれ `4d41607ed419547026135a2b1047758188fa792c` と `5f1483228c6c85236558a02d70ed90eb87dcb0e4`。6ライブラリを確定コミットから展開し、統合受入時の全ソースと比較して一致した。 [固定取得手順](../plans/macos-post-juce-integration-plan.md#7-自作cライブラリの統合作業)

## 確定コミットからの再構成

6ライブラリの復元先を `PRODUCER_LOCAL_LIBRARIES_DIR` へ指定し、別の外部ディスク上のビルドディレクトリにクリーン構成した。署名済み展開実行ファイルは `f828624002d9790799886aa213ece75fd2d8b3e846055cf16b0e00e81931ef1a`、ZIPは `588e7f1a28c9805d60701f6c7672a61dbc23740b03ed0e3d9a6f9e750a2534ec`。統合Releaseと再構成版の実行コード領域のSHA-256はどちらも `58256c0c37b70b0f28574ccc7c243f93b66e368a51751b9cb44c31a3e9cb3148`。静的リンク入力とJUCE GUI監査の件数も一致した。 [確定コミット版ZIP](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-integration-release.RxJNnPko/confirmed-commits/DirectMusic Producer macOS arm64.zip>)

再構成版で製品CTest全160件、独立接続8件、保持型UI試作6件が通過した。署名済み展開候補で英語2×のTree、日本語1×のSettingsと別起動復元、縦Timelineのズーム・スクロール・48 kHz再生を再実行した。日英のメニューで、無効項目と現在の並べ替え項目の矩形中央をmacOSのAXヒット判定に渡し、同じ要素と状態を取得した。 [再構成の監査、試験、確認画像](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-integration-release.RxJNnPko/confirmed-commits/>)

## 実機で追試する項目

当初の配布候補でVoiceOverの字幕から日英の項目名を確認し、子メニューの展開、ファイルサイズ順の確定、Esc後の復帰を実行した。無効とチェックの状態はAXの値で確認した。その後の候補で両状態をVoiceOver字幕でも確認し、macOSメニューからTreeへキーフォーカスが戻ることを照合した。 [VoiceOverの追試](post-juce-voiceover-pinned-release-2026-12-06.md)

検証時はMacBook Proの蓋が閉じており、アクティブな画面は外部1台だった。音声入力は内蔵のみで、CoreMIDIの入出力先は0件だった。異なる物理画面間の移動、音響録音と聴取、物理MIDIは機器を用意した状態で追試する。 [当日の接続状態](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-integration-release.RxJNnPko/confirmed-commits/physical-inventory.log>)
