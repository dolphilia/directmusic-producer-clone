# Add ParameterのAppKitモーダル

TimelineのAdd ParameterからJUCE peerとモーダル管理を外した。AppKitがDMOs／ToolsとStage、Object、Parameterの候補、読み取り専用のPChannels、ボタンとフォーカスを扱い、既存のReskia部品で描く。候補の確定は既存の文書更新へ渡し、開いている間に文書が変わったときは反映しない。取消しと確定で元のTimelineへフォーカスを戻す。[AppKit窓](../../apps/desktop/src/editors/AddParameterWindow_mac.mm) · [文書との接続](../../apps/desktop/src/Main.cpp) · [先行の親フォーム](macos-juce-retirement-add-parameter-parent-2026-12-02.md)

操作と音声を照合したarm64展開候補の実行ファイルは `6739168c35838613586b354d0816990c8d462ab70bda69fd1deacdddc38c48eb`、ZIPは `14a22385c7161222c670ba81ab799ad38b81c4d5de946be457bb0a91c17f79ba`。標準ReleaseのCTest 160件と比較構成159件が通過した。[署名候補とCTest](../../local/juce-retirement-dec01/appkit-add-parameter-popup-signed.9qR8B7/)

- `Param Proof.pro` の `Velocity Arrangement.sgp` からDMOsとToolsを選んだ。Stage一覧のEsc、ラジオと候補のキー操作、PChannels 10の読み取り専用、無効時と確定を照合した。Velocity Tool (2)のVelocity Gainを追加し、Undo／Redo、保存と別起動を確認した。英語2×の初回描画失敗からも同じ操作を完了した。[Tools](../../local/juce-retirement-dec01/appkit-add-parameter-popup-proof.zaEN5LtH/tools-en2/) · [初回復旧](../../local/juce-retirement-dec01/appkit-add-parameter-popup-proof.zaEN5LtH/initial-en2/)
- `Case.pro` の `SfxAlarm.sgp` で、英語2×と日本語1×のEcho Feedbackを照合した。WetDryMixの一覧をEscで閉じ、Feedbackを取消してから再度確定した。2×→1×→2×の描画失敗からの復旧、診断、保存と別起動を確認した。[Echo](../../local/juce-retirement-dec01/appkit-add-parameter-popup-proof.zaEN5LtH/echo-en2/) · [日本語1×](../../local/juce-retirement-dec01/appkit-add-parameter-popup-proof.zaEN5LtH/echo-ja1/) · [倍率往復](../../local/juce-retirement-dec01/appkit-add-parameter-popup-proof.zaEN5LtH/resize-en2/)
- ToolsとEchoの保存SGPは先行と全バイト一致した。独立RIFF検査で空のパラメーターレーンを各件確認した。編集前後の範囲WAVは先行と候補の各4本が全バイト一致し、別プロセスで48 kHzの再演奏と2回の停止後のピーク0を確認した。[保存・RIFF・範囲WAV・Core Audio](../../local/juce-retirement-dec01/appkit-add-parameter-popup-proof.zaEN5LtH/audio/summary.json)

候補 `d0f6ee32…` で初期フォーカスの青い背景と無効なParameterの背景・矢印を先行に合わせた。StageとParameterの各21,052画素は英語2×で先行と一致した。フォーム全体は最大5階調の差だった。[表示の追試](../../local/juce-retirement-dec01/appkit-add-parameter-style-proof.0wA4Sw7K/) · [展開候補](../../local/juce-retirement-dec01/appkit-timeline-zoom-order-signed.BQVwfr/)

操作候補の再リンクで展開候補との実行コード一致を確認した。描画専用46オブジェクトのJUCEヘッダー参照は0件。Graphicsのシンボル行は839件で、最終リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[リンク監査](../../local/juce-retirement-dec01/appkit-add-parameter-popup-proof.zaEN5LtH/linkage/summary.json)

操作候補253件と試験資料465件をCT2000X8へ保管し、全ファイルのハッシュと署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-add-parameter-popup-2026-12-04.tsv)

表示の追試候補253件と試験資料208件も保管し、全ファイルのハッシュと署名を照合した。[表示の追試の保管台帳](../../local/external-storage/juce-retirement-add-parameter-style-2026-12-04.tsv)
