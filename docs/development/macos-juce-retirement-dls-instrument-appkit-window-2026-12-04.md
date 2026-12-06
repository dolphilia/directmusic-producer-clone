# DLS楽器選択をAppKitの独立窓へ移行

Choose DLS InstrumentからJUCE peerを外した。AppKitが窓とマウス・キー・AXを扱い、ReskiaがCollection、Instruments一覧、Bank Hi／Bank Lo／Patch、OK／Cancelを描く。音色を選んだ結果は従来のPChannelとDLS参照の編集処理へ渡す。[AppKitの独立窓](../../apps/desktop/src/editors/DlsInstrumentWindow_mac.mm) · [先行のグループ枠とボタン](macos-juce-retirement-dls-chooser-frames-buttons-2026-12-01.md)

署名済みarm64展開実行ファイルは `d9c55119109c896948bb283b943efd4a77bf674fd124594a558343ba28060627`、ZIPは `c27d3036194d6e00550fe9f179fdd63a3220443f9b469927839e54ba00072ef0`。標準ReleaseのCTest 160件、比較構成159件が通過した。[候補とCTest](../../local/juce-retirement-dec01/appkit-dls-instrument-select-signed.DTXJNw/)

- 英語2×で363×281 ptの窓、一覧のHome／End、先頭Patch 41と末尾Bank Hi 2／Bank Lo 3／Patch 52、クリックとEsc後のBand復帰を確認した。空のCollectionはキーと、押してから候補へドラッグするマウス操作の両方で選べた。空の一覧でOKは無効になり、前後で入力一式が一致した。日本語設定では、日本語名と幅の異なる長い英語名を実際に表示した。[長い一覧](../../local/juce-retirement-dec01/appkit-dls-instrument-select-proof.NxZchVB8/dls-candidate-long/) · [空のCollection](../../local/juce-retirement-dec01/appkit-dls-instrument-select-proof.NxZchVB8/dls-candidate-empty/) · [押してドラッグ](../../local/juce-retirement-dec01/appkit-dls-instrument-select-proof.NxZchVB8/dls-candidate-mouse-drag/) · [日本語と長い名前](../../local/juce-retirement-dec01/appkit-dls-instrument-select-proof.NxZchVB8/dls-candidate-japanese-name/)
- グループ枠の初回サーフェス作成障害から復旧し、726×506 pxの診断PNGを確認した。共用の候補を使うSequence Controllerも英語2×で選択・履歴・保存と別起動まで再試験した。[DLSの復旧と診断](../../local/juce-retirement-dec01/appkit-dls-instrument-select-proof.NxZchVB8/dls-candidate-fault-diagnostic/) · [Sequence Controllerの再試験](../../local/juce-retirement-dec01/appkit-dls-instrument-select-proof.NxZchVB8/cc-after-popup/)
- BandのPChannel PropertiesからOther DLSを選び、候補を選んでからの取消し、再表示と確定、Undo／Redo、保存と別起動を確認した。保存BNPは2つの先行候補と全バイト一致し、SHA-256は `4fb0af0a1a920893541f25b7bb88553c2f567b8faafc8831b681962987d57b21`。3候補を別起動して書き出した48 kHzの範囲WAVも全バイト一致した。[Other DLSと保存](../../local/juce-retirement-dec01/appkit-dls-instrument-select-proof.NxZchVB8/band-branches/verified-dls-select-en2/)

展開候補と再リンクの `__TEXT,__text` は `9b77428113137684b70e3984151f091a35ae475fba30af65334153c28e98ae26` で一致した。描画専用38オブジェクトにJUCEヘッダーは0件。JUCE Graphicsのシンボル行は時刻欄の候補から892→887に減り、標準には `juce_graphics` 18と `juce_gui_basics` 5のリンク入力がある。[リンク監査](../../local/juce-retirement-dec01/appkit-dls-instrument-select-proof.NxZchVB8/linkage/summary.json)

CT2000X8へ候補253件とBandの追試を含む証拠581件を転送し、全ファイルの照合と保管側バンドルの署名確認を行った。[保管台帳](../../local/external-storage/juce-retirement-dls-instrument-window-2026-12-04.tsv)

## Band音色メニューの追試

英語2×で先行 `21e1eaa…` とAppKit候補 `83f39b37…` を操作し、[音色メニュー移行](macos-juce-retirement-band-instrument-appkit-menu-2026-12-03.md)から引き継いだ3経路を照合した。各経路で取消しとUndo、確定とRedoの保存データがそれぞれ一致し、別起動して同じ選択を確認した。

| 入口 | 保存結果 | 固定範囲WAVのSHA-256 |
| --- | --- | --- |
| 縦TimelineのBand | 既存のPChannel 1のOrganを保持し、Organ 2を指定したBandイベントを追加した。生成時の埋め込みBand GUID 16バイトを除く全バイトが、両候補で一致した。 | `3059cb1b5631334c3f378f95f140c6bbcfc47a912e2602f9b603e373b31978cc` |
| Bandのドラムセット | RoomのPChannel 10をJazzに変更した。パッチ値は `0x80000020`。保存SGPが全バイト一致した。 | `4b89cd0f35bc7614ea3c73e06bbd774142200e25b022004a6e368a21202cd3ae` |
| PChannel PropertiesのOther DLS | 保存BNPが独立窓の `d9c55119…` を含む3候補で全バイト一致した。 | `c5e7eaac2ae55b81d7aece240840a638b8c3160f48a1385f40192b651a72b100` |

各WAVは別起動で書き出した48 kHz、16 bit、ステレオの192,000フレーム。各ファイルに有音データがあることを確認した。[操作、RIFF判定とWAVの照合](../../local/juce-retirement-dec01/appkit-dls-instrument-select-proof.NxZchVB8/band-branches/) · [保存と音声のハッシュ](../../local/juce-retirement-dec01/appkit-dls-instrument-select-proof.NxZchVB8/band-branches/band-branch-audio.json)
