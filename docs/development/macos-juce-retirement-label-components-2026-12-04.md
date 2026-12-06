# 標準ReleaseでLabelの直接生成を終了

Bandのパネル、StyleとChordMapの表示、Inversion Constraintsの説明、TimelineのPattern見出しを共用のラベル状態とAXに移した。描画は各画面のReskia面が行う。日本語を含むキャプションは先行と同じ高さを選ぶ。標準の製品オブジェクトでJUCE `Label` を直接生成する翻訳単位が5から0になった。[共用ラベル](../../apps/desktop/src/appearance/NativePropertyControls.h)

署名済みarm64展開候補のSHA-256は `5cb570e4daa207b5cdbbc4c7f7deaf27c62f67c2d6de0a0668e83bfcd2198178`、ZIPは `50abd0be726951320d1d6ba896479d21d33b8dcf3757768e08319b43f273a515`。標準Release160件と比較構成159件のCTestが通過した。描画専用63オブジェクトのJUCEヘッダー参照は0件。標準リンクの `juce_graphics` 18入力と `juce_gui_basics` 5入力を引き継ぐ。[署名・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-label-components-signed.GWQYHd/)

- Bandは英語2×の独立Bandと日本語1×の埋め込みBandを編集し、キー範囲とPan 75、Volume 107／71、Undo／Redoと別起動を照合した。埋め込みBandでは2×で親Segmentの再演奏と停止・自然終了も確認した。[Bandの実行・RIFF](../../local/juce-retirement-dec01/appkit-band-labels-proof.hMuWIC/)
- Styleは英語2×でTempoを118.25、名前をHeartland Proofに保存した。STPは先行と同じ `a901f5010f1f3703051617bed55bb00c9b6e258be9854faa71d4deda0481743b`。日本語1×で初回描画失敗から復旧し、英語の別起動で両保存値を復元した。設定欄を閉じてAccordionを開き、48 kHzで非ゼロ63,729フレーム、自然終了と最終ブロックのピーク0を確認した。外部callback欠落と期限超過は0件だった。[Styleの編集と再演奏](../../local/juce-retirement-dec01/appkit-style-labels-proof.pnX2wo/)
- ChordMapは英語2×の2DM End SignpostとPathの保存・別起動、日本語1×のSignpost行の初回失敗と復旧を確認した。保存CDPのSHA-256は `f081a6f906331ee0619e527068ca5d5d736c6d94690b8fa5d13b72c5d393f2fa`。[Signpostの操作と保存](../../local/juce-retirement-dec01/appkit-chordmap-labels-proof.V2Snm1/)
- Inversion Constraintsでは日英でF2、G♯2、C♯3とLegalの1→0、Undo／Redoと別起動を照合した。保存SGPは先行と同じ `c436248a1560d434f11d6e8fe8c1c0cb5d8e8e6415a9712630e4210f0362e141`。横Timelineの内蔵Patternでは英語でVariation、Pattern切替、保存と履歴を確認し、日本語1×で親面の初回描画失敗と復旧を照合した。[InversionとTimeline](../../local/juce-retirement-dec01/appkit-timeline-inversion-labels-proof.atVWX3/)

署名候補と画面、保存バイトとcallbackの証拠をCT2000X8へ保管した。各ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-label-components-2026-12-04.tsv)
