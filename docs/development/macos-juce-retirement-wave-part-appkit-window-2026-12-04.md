# Add Wave Part(s)のAppKitモーダル

Add Wave Part(s)からJUCE peerとJUCEのモーダル管理を外した。AppKitが窓、PChannel入力、上下ボタン、キーボード順序とアクセシビリティを受け持つ。Reskiaの同じ面でPChannel名、使用状態、枠とボタンを描く。連続追加時は候補のPChannelを進め、閉じると元のTimelineへフォーカスを戻す。従来の `WarningDialogWindow` は比較構成に分離した。[AppKit窓の実装](../../apps/desktop/src/appearance/AddWavePartWindow_mac.mm) · [Timelineと文書への接続](../../apps/desktop/src/Main.cpp) · [先行のPChannel入力](macos-juce-retirement-wave-add-part-2026-12-03.md)

arm64展開候補の実行ファイルは `e3e2f77ec32937f0bc7f9ea07530b4369ba8b3ff4f49b6825a13f900e9fbadcf`、ZIPは `ba7a8c81a1f54659afcbb3d1eca356a05d43038c6ecc5a7031d1cedec987b82e`。標準ReleaseのCTest 160件と比較構成159件が通過した。[署名候補とCTest](../../local/juce-retirement-dec01/appkit-wave-part-modal-signed.UDWZ78/)

- `Layer Study.pro` の `Layer Host.sgp` で、英語2×と日本語設定1×を試験した。Shift＋Option＋Returnで表示し、値を変更してEscで取り消した。空欄の無効表示、9から上スピン1回で10、TabとShift＋Tab、Returnでの追加、候補値11への更新、閉じた後のTimelineを照合した。英語2×の窓は先行と同じ位置と310×119 pt。日本語設定1×では初回描画を失敗させ、復旧後に同じ操作を完了した。[英語2×](../../local/juce-retirement-dec01/appkit-wave-part-modal-proof.HfReuZtt/final-en2/) · [日本語設定1×](../../local/juce-retirement-dec01/appkit-wave-part-modal-proof.HfReuZtt/final-ja1/)
- Undoは入力SGPと全バイト一致し、Redoで追加が戻った。RIFFを独立に解析し、既存2 Partがバイト単位で一致し、PChannel 10の空のPartが一件増えたことを確認した。保存SGPは日英の候補と先行 `59ad9ff8…` で全バイト一致した。[保存値とRIFFの比較](../../local/juce-retirement-dec01/appkit-wave-part-modal-proof.HfReuZtt/comparison/results.json)
- 別起動でPChannel 10を復元し、48 kHzのCore AudioでWave 48,000フレームを再生して自然終了した。外部コールバックの欠落と描画期限超過は0件。0〜6,144 tickの範囲WAVは日英の候補と先行で全バイト一致し、ステレオ16 bit・48 kHz・192,000フレームだった。[英語の別起動](../../local/juce-retirement-dec01/appkit-wave-part-modal-proof.HfReuZtt/reopen-en2/) · [日本語の別起動](../../local/juce-retirement-dec01/appkit-wave-part-modal-proof.HfReuZtt/reopen-ja1/) · [範囲WAVの比較](../../local/juce-retirement-dec01/appkit-wave-part-modal-proof.HfReuZtt/comparison/results.json)

監査の再リンクは署名済み展開候補と実行コードが一致した。描画専用44オブジェクトのJUCEヘッダー参照は0件。JUCE Graphicsのシンボル行は848件から846件に減り、標準の最終リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[リンク監査](../../local/juce-retirement-dec01/appkit-wave-part-modal-proof.HfReuZtt/linkage/summary.json)

候補253件と試験資料184件をCT2000X8へ保管し、全ファイルのハッシュと展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-wave-part-modal-2026-12-04.tsv)
